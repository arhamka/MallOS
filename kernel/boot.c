#include "net.h"
#include "sync.h"
#include "vfs.h"
#include "device.h"
#include "task.h"
#include "memory.h"
#include "cpu.h"
#include <limine.h>
#include "console.h"

#define REQUEST(section_name) __attribute__((used, section(section_name))) static volatile
REQUEST(".limine_requests_start")
LIMINE_REQUESTS_START_MARKER REQUEST(".limine_requests") LIMINE_BASE_REVISION(3)
    REQUEST(".limine_requests_end") LIMINE_REQUESTS_END_MARKER

#define BOOT_REQUEST(type, name, request_id)                                                       \
    REQUEST(".limine_requests") struct limine_##type##_request name = {.id = request_id}

    BOOT_REQUEST(bootloader_info, loader, LIMINE_BOOTLOADER_INFO_REQUEST);
BOOT_REQUEST(firmware_type, firmware, LIMINE_FIRMWARE_TYPE_REQUEST);
BOOT_REQUEST(executable_file, executable, LIMINE_EXECUTABLE_FILE_REQUEST);
BOOT_REQUEST(framebuffer, video, LIMINE_FRAMEBUFFER_REQUEST);
BOOT_REQUEST(memmap, memory, LIMINE_MEMMAP_REQUEST);
BOOT_REQUEST(hhdm, direct_map, LIMINE_HHDM_REQUEST);
BOOT_REQUEST(rsdp, rsdp, LIMINE_RSDP_REQUEST);
BOOT_REQUEST(module, modules, LIMINE_MODULE_REQUEST);
BOOT_REQUEST(boot_time, wall, LIMINE_BOOT_TIME_REQUEST);
BOOT_REQUEST(executable_address, location, LIMINE_EXECUTABLE_ADDRESS_REQUEST);

static _Noreturn void halt(void) {
    for (;;)
        __asm__ volatile("cli; hlt");
}

_Noreturn void panic(const char *reason) {
    irq_save();
    log_start("PANIC", reason);
    serial_write("\n");
    display_panic(reason);
    log_start("PANIC", "CPU halted\n");
    halt();
}

static int equal(const char *a, const char *b) {
    while (*a && *a == *b) {
        ++a;
        ++b;
    }
    return *a == *b;
}

static bool crypto_probe, tls_probe, check;
static unsigned lab;
bool probe_mode, net_test, ip_test, socket_probe, lan_probe;
static const char *boot_role(void) {
    KASSERT(executable.response && executable.response->executable_file);
    const char *cmdline = executable.response->executable_file->cmdline;
    const char *const selectors[]={"role=bench-fcfs","role=bench-rr","role=bench-mlfq"};
    for (unsigned i=0;cmdline && i<3;i++) {
        if (equal(cmdline,selectors[i])) {
            lab=i+1;
            return "server";
        }
    }
    if (cmdline && equal(cmdline, "role=check")) {
        check = true;
        return "workstation";
    }
    if (cmdline && equal(cmdline, "role=tlstest")) {
        tls_probe = true;
        return "server";
    }
    if (cmdline && equal(cmdline, "role=cryptotest")) {
        crypto_probe = true;
        return "server";
    }
    if (cmdline && equal(cmdline, "role=lantest")) {
        lan_probe = true;
        return "server";
    }
    if (cmdline && equal(cmdline, "role=lantest-client")) {
        lan_probe = true;
        return "workstation";
    }
    if (cmdline && equal(cmdline, "role=socktest")) {
        socket_probe = true;
        return "server";
    }
    if (cmdline && equal(cmdline, "role=iptest")) {
        ip_test = true;
        return "server";
    }
    if (cmdline && equal(cmdline, "role=nettest")) {
        net_test = true;
        return "server";
    }
    if (cmdline && equal(cmdline, "role=probe")) {
        probe_mode = true;
        return "server";
    }
    if (cmdline && equal(cmdline, "role=server"))
        return "server";
    if (cmdline && equal(cmdline, "role=workstation"))
        return "workstation";
    panic("Invalid boot role");
}

static uint64_t usable_memory(void) {
    const struct limine_memmap_response *map = memory.response;
    KASSERT(map && map->entries && map->entry_count);
    uint64_t bytes = 0;
    for (uint64_t i = 0; i < map->entry_count; ++i) {
        const struct limine_memmap_entry *entry = map->entries[i];
        KASSERT(entry && entry->base <= UINT64_MAX - entry->length);
        if (entry->type == LIMINE_MEMMAP_USABLE) {
            KASSERT(entry->length <= UINT64_MAX - bytes);
            bytes += entry->length;
        }
    }
    KASSERT(bytes > 0);
    log_start("INFO", "Memory map entries=");
    serial_number(map->entry_count);
    serial_write(" usable_bytes=");
    serial_number(bytes);
    serial_write("\n");
    return bytes;
}

_Noreturn void kernel_main(void) {
    serial_init();
    log_start("INFO", "MallOS x86_64 kernel entry\n");
    KASSERT(LIMINE_BASE_REVISION_SUPPORTED);
    KASSERT(video.response && video.response->framebuffer_count && video.response->framebuffers);
    const struct limine_framebuffer *fb = video.response->framebuffers[0];
    display_init(fb);
    log_start("INFO", "Framebuffer ");
    serial_number(fb->width);
    serial_write("x");
    serial_number(fb->height);
    serial_write("x");
    serial_number(fb->bpp);
    serial_write(" pitch=");
    serial_number(fb->pitch);
    serial_write("\n");

    KASSERT(firmware.response && firmware.response->firmware_type == LIMINE_FIRMWARE_TYPE_UEFI64);
    KASSERT(loader.response && loader.response->name && loader.response->version);
    log_start("INFO", "UEFI64 via ");
    serial_write(loader.response->name);
    serial_write(" ");
    serial_write(loader.response->version);
    serial_write("\n");

    const char *role = boot_role();
    boot_epoch = wall.response ? wall.response->boot_time : 0;
    log_start("INFO", "MallOS role=");
    serial_write(role);
    serial_write("\n");
    uint64_t usable = usable_memory();
    KASSERT(direct_map.response && direct_map.response->offset);
    KASSERT(rsdp.response && rsdp.response->address);
    log_start("INFO", "HHDM=");
    serial_hex(direct_map.response->offset);
    serial_write(" RSDP=");
    serial_hex(rsdp.response->address);
    serial_write(" modules=");
    serial_number(modules.response ? modules.response->module_count : 0);
    serial_write("\n");

    display_boot(role, usable >> 20);
    log_start("INFO", "MallOS first boot complete\n");
    KASSERT(location.response);
    cpu_init(rsdp.response->address, direct_map.response->offset,
             location.response->virtual_base - location.response->physical_base);
    physical_init(memory.response);
    vm_init();
    heap_init();
    display_stage("INPUT AND DEVICES",0);
    devices_init();
    ps2_init(fb->width, fb->height);
    disk_init();
    net_init();
    display_stage("MOUNTING FILESYSTEMS",0);
    vfs_init();
    KASSERT(modules.response && modules.response->module_count == 1 && modules.response->modules &&
            modules.response->modules[0]);
    const struct limine_file *rd = modules.response->modules[0];
    initrd(rd->address, rd->size);
    mallfs_init();
    display_stage("THREAD CHECKS",0);
    thread_test();
    display_stage("SCHEDULER CHECKS",0);
    scheduler_test();
    if (lab) {
        scheduler_lab(lab);
        halt();
    }
    display_stage("ISOLATION AND IPC",0);
    sync_test();
    process_test();
    isolation_test();
    ring_test();
    syscall_test();
    program_test();
    if (probe_mode) {
        long pid = spawn(NULL, 4, 0);
        int status;
        KASSERT(pid > 0);
        while (!collect(0, pid, &status))
            sleep_ticks(1);
        KASSERT(!status);
    }
    display_stage("FOUNDATION CHECKS COMPLETE",0);
    diagnostics();
    service_stats(true);
    log_start("PASS", "Core checks complete\n");
    if (net_test)
        ethernet_test();
    if (crypto_probe || tls_probe) {
        if (tls_probe)
            sockets_start();
        long pid = spawn(NULL, tls_probe ? 8 : 7, tls_probe ? network_mac(0)[5] : 0);
        int status;
        KASSERT(pid > 0);
        while (!collect(0, pid, &status))
            sleep_ticks(1);
        log_start("CRYPTO", "probe exit=");
        serial_number(status);
        serial_write("\n");
        KASSERT(!status);
    }
    if (socket_probe || lan_probe) {
        if (lan_probe)
            KASSERT((network_mac(0)[5] == 1) == equal(role, "server"));
        socket_test(lan_probe);
        for (;;)
            sleep_ticks(HZ);
    }
    if (ip_test)
        stack_test();
    if (check || (network_card(0)->status == ONLINE && equal(role, "server") && !net_test && !ip_test &&
                  !crypto_probe && !tls_probe && !probe_mode)) {
        sockets_start();
        long pid = spawn(NULL, check ? 10 : 9, network_mac(0)[5]);
        KASSERT(pid > 0);
        int status;
        while (!collect(0, pid, &status)) {
            sleep_ticks(HZ);
            service_stats(false);
        }
        log_start("SERVICE", "exit=");
        serial_number(status);
        serial_write("\n");
        KASSERT(check && !status);
        for (;;)
            sleep_ticks(HZ);
    }
    if (equal(role, "workstation")) {
        sleep_ticks(HZ / 2);
        bool connected = network_card(0)->status == ONLINE && !tls_probe && !crypto_probe;
        if (connected)
            sockets_start();
        long pid = spawn(NULL, 5, connected ? network_mac(0)[5] : 0);
        KASSERT(pid > 0);
        int status;
        while (!collect(0, pid, &status)) {
            sleep_ticks(250);
            service_stats(false);
        }
        log_start("ERROR", "MallShell exited status=");
        serial_number(status);
        serial_write("\n");
    }
    if (equal(role, "server"))
        for (;;) {
            sleep_ticks(5 * HZ);
            service_stats(true);
        }
    current->state = BLOCKED;
    yield();
    panic("Boot thread resumed");
}
