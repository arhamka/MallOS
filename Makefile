CC := clang
LD := ld.lld
AS := nasm
BUILD := build
KERNEL := $(BUILD)/mallos.elf
ROLES := server workstation
IMAGES := $(addprefix $(BUILD)/,$(addsuffix .img,$(ROLES)))
C_SOURCES := $(wildcard kernel/*.c kernel/drivers/*.c kernel/arch/x86_64/*.c)
OBJECTS := $(C_SOURCES:%.c=$(BUILD)/%.o) $(BUILD)/kernel/arch/x86_64/entry.o
LINKER := kernel/arch/x86_64/linker.ld
CFLAGS := --target=x86_64-elf -std=c11 -O2 -g -Wall -Wextra -Werror \
          -fdebug-compilation-dir=. -ffreestanding -nostdinc -isystem $(shell $(CC) -print-resource-dir)/include \
          -Ikernel/include -Ivendor/limine -DLIMINE_API_REVISION=2 \
          -fno-stack-protector -fno-pic -fno-pie -mno-red-zone -mcmodel=kernel \
          -mgeneral-regs-only -MMD -MP

.DELETE_ON_ERROR:
.PHONY: all kernel verify clean test run run-server run-workstation
all: $(IMAGES)
LWIP := $(BUILD)/lwip
LWIP_CORE := def inet_chksum init ip mem memp netif pbuf raw tcp tcp_in tcp_out timeouts udp \
             ipv4/etharp ipv4/icmp ipv4/ip4 ipv4/ip4_addr
LWIP_OBJS := $(addprefix $(BUILD)/ip/,$(addsuffix .o,$(addprefix core/,$(LWIP_CORE)) netif/ethernet))
OBJECTS += $(LWIP_OBJS)
CFLAGS += -Ikernel/port -I$(LWIP)/src/include

$(LWIP)/.ready: vendor/lwip/2.2.1.tar.gz vendor/lwip/SHA256SUMS | verify
	@mkdir -p $(LWIP)
	tar xzf $< -C $(LWIP) --strip-components=1
	touch $@

$(LWIP_OBJS): $(BUILD)/ip/%.o: $(LWIP)/.ready Makefile
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c $(LWIP)/src/$*.c -o $@

$(BUILD)/kernel/stack.o $(BUILD)/kernel/sockets.o: $(LWIP)/.ready

kernel: $(KERNEL)
verify:
	cd vendor/crypto && sha256sum -c SHA256SUMS
	cd vendor/lwip && sha256sum -c SHA256SUMS
	cd vendor/limine && sha256sum -c SHA256SUMS

$(BUILD)/%.o: %.c Makefile | verify
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: %.asm Makefile
	@mkdir -p $(@D)
	# NASM embeds the absolute source directory in DWARF even with
	# --reproducible. Preserve it separately for local debugging.
	$(AS) --reproducible -f elf64 -g -F dwarf $< -o $@.debug
	llvm-objcopy --strip-debug $@.debug $@

$(KERNEL): $(OBJECTS) $(LINKER)
	$(LD) -m elf_x86_64 -static -z max-page-size=4096 -T $(LINKER) $(OBJECTS) -o $@

$(BUILD)/%.img: $(KERNEL) $(BUILD)/initrd.tar vendor/limine/BOOTX64.EFI boot/limine.conf scripts/image.py Makefile | verify
	python3 scripts/image.py $* $@

run: run-server
run-server run-workstation: run-%: $(BUILD)/%.img
	python3 scripts/qemu.py $<

test: all $(BUILD)/invalid.img $(BUILD)/probe.img
	python3 scripts/qemu.py --test $(IMAGES) $(BUILD)/invalid.img $(BUILD)/probe.img

clean:
	rm -rf $(BUILD)

-include $(OBJECTS:.o=.d)

PROGRAMS := init worker fault peer draw shell socketprobe cryptoprobe tlsprobe core check
USER_ELFS := $(addprefix $(BUILD)/user/,$(addsuffix .elf,$(PROGRAMS)))
$(BUILD)/user/%.elf: user/%.c $(wildcard user/*.h) $(BUILD)/user/runtime.o user/runtime.h kernel/include/abi.h user/linker.ld Makefile
	@mkdir -p $(@D)
	$(CC) $(filter-out -mcmodel=kernel -MMD -MP,$(CFLAGS)) -c $< -o $(@:.elf=.o)
	$(LD) -m elf_x86_64 -static -z max-page-size=4096 -T user/linker.ld $(@:.elf=.o) $(BUILD)/user/runtime.o $(LIBS) -o $@

$(BUILD)/initrd.tar: $(USER_ELFS) $(wildcard assets/*) scripts/initrd.py
	python3 scripts/initrd.py

# Rebuild just the scheduler when switching workload length.
STRESS_TICKS := 1200
.PHONY: stress FORCE
stress: STRESS_TICKS := 12000
stress: export BOOT_TIMEOUT := 90
stress: test

$(BUILD)/duration.h: FORCE
	@mkdir -p $(@D)
	@echo '#define STRESS_TICKS $(STRESS_TICKS)' > $@.tmp
	@cmp -s $@.tmp $@ || cp $@.tmp $@

$(BUILD)/kernel/task.o: $(BUILD)/duration.h
$(BUILD)/kernel/task.o: CFLAGS += -I$(BUILD)

.PHONY: recovery
recovery: all $(BUILD)/probe.img
	python3 scripts/qemu.py --test --recover $(BUILD)/probe.img
$(BUILD)/user/runtime.o: user/runtime.h kernel/include/abi.h
$(BUILD)/user/runtime.o: CFLAGS := $(filter-out -mcmodel=kernel,$(CFLAGS))

$(BUILD)/user/ui.o $(BUILD)/user/graphics.o: CFLAGS := $(filter-out -mcmodel=kernel,$(CFLAGS))
$(BUILD)/user/ui.o $(BUILD)/user/graphics.o: $(wildcard user/*.h) kernel/include/abi.h
$(BUILD)/user/shell.elf $(BUILD)/user/draw.elf: $(BUILD)/user/graphics.o $(BUILD)/user/ui.o
$(BUILD)/user/shell.elf $(BUILD)/user/draw.elf: LIBS = $(BUILD)/user/graphics.o $(BUILD)/user/ui.o

.PHONY: negative
negative: all
	python3 scripts/negative.py

.PHONY: storage
storage: all $(BUILD)/probe.img
	python3 scripts/storage.py

.PHONY: ethernet
ethernet: $(BUILD)/nettest.img
	python3 scripts/lan.py

.PHONY: transport
transport: $(BUILD)/iptest.img
	python3 scripts/transport.py

.PHONY: sockets
sockets: $(BUILD)/socktest.img
	python3 scripts/sockets.py

.PHONY: cluster
cluster: $(BUILD)/lantest.img $(BUILD)/lantest-client.img
	python3 scripts/cluster.py

CRYPTO := build/crypto/libcrypto.a
CRYPTO_INC := -Ibuild/crypto/bearssl-0.6/inc -Ibuild/crypto/monocypher-4.0.2/src
$(CRYPTO): $(wildcard vendor/crypto/*) scripts/crypto.py Makefile $(wildcard kernel/port/*.h) | verify
	python3 scripts/crypto.py $(CC) $(filter-out -mcmodel=kernel -MMD -MP,$(CFLAGS))
build/user/secure.o: $(CRYPTO) user/secure.h user/runtime.h
build/user/secure.o: private CFLAGS := $(filter-out -mcmodel=kernel,$(CFLAGS)) $(CRYPTO_INC)
build/user/cryptoprobe.elf: build/user/secure.o
build/user/cryptoprobe.elf: private CFLAGS += $(CRYPTO_INC)
build/user/cryptoprobe.elf: LIBS = build/user/secure.o $(CRYPTO)

.PHONY: crypto
crypto: build/cryptotest.img
	python3 scripts/cryptotest.py

build/user/tls.o: $(CRYPTO) user/tls.h user/secure.h user/runtime.h
build/user/tls.o: private CFLAGS := $(filter-out -mcmodel=kernel,$(CFLAGS)) $(CRYPTO_INC)
TLS_LIBS := build/user/proto.o build/user/wire.o build/user/tls.o build/user/secure.o $(CRYPTO)
build/user/tlsprobe.elf: $(TLS_LIBS) build/tests/proto.o
build/user/tlsprobe.elf: private CFLAGS += $(CRYPTO_INC)
build/user/tlsprobe.elf: LIBS = $(TLS_LIBS) build/tests/proto.o
.PHONY: tls provision update-accounts account-test
DEMO_ACCOUNTS ?= $(wildcard .demo-accounts)
DEMO_OPTION = $(if $(DEMO_ACCOUNTS),--credentials "$(DEMO_ACCOUNTS)")
tls: build/tlstest.img
	python3 scripts/tlstest.py
provision:
	python3 scripts/provision.py private --workstations $(WORKSTATIONS) $(DEMO_OPTION)
update-accounts: all build/check.img
	python3 scripts/update_accounts.py --credentials "$(DEMO_ACCOUNTS)" private "$(FIVE_DIR)"
account-test: all build/check.img
	python3 scripts/accounttest.py $(DEMO_OPTION)

build/user/proto.o build/user/wire.o build/tests/proto.o: private CFLAGS := $(filter-out -mcmodel=kernel,$(CFLAGS)) $(CRYPTO_INC) -Iuser -DGUEST
build/user/wire.o: $(CRYPTO)
-include $(wildcard build/user/*.d build/tests/*.d)
.PHONY: protocol
protocol: build/tlstest.img
	clang -std=c11 -Wall -Wextra -Werror -Iuser -fsanitize=address,undefined tests/proto.c user/proto.c -o build/prototest
	build/prototest
	python3 scripts/tlstest.py valid

build/user/core.elf build/user/check.elf: $(TLS_LIBS)
build/user/core.elf build/user/check.elf: private CFLAGS += $(CRYPTO_INC)
build/user/check.elf: LIBS = $(TLS_LIBS)
build/user/core.elf: build/user/ui.o build/user/graphics.o build/user/events.o build/user/auth.o build/user/mall.o build/user/energy.o build/user/schedule.o build/user/inventory.o build/user/activity.o build/user/gateway.o build/user/db.o
build/user/core.elf: LIBS = build/user/ui.o build/user/graphics.o build/user/events.o build/user/auth.o build/user/mall.o build/user/energy.o build/user/schedule.o build/user/inventory.o build/user/activity.o build/user/gateway.o build/user/db.o $(TLS_LIBS)
build/user/events.o build/user/auth.o build/user/mall.o build/user/energy.o build/user/schedule.o build/user/inventory.o build/user/activity.o build/user/gateway.o build/user/db.o: $(CRYPTO)
build/user/events.o build/user/auth.o build/user/mall.o build/user/energy.o build/user/schedule.o build/user/inventory.o build/user/activity.o build/user/gateway.o build/user/db.o: private CFLAGS := $(filter-out -mcmodel=kernel,$(CFLAGS)) $(CRYPTO_INC)
.PHONY: core
core: all build/check.img
	python3 scripts/coretest.py

.PHONY: database
database: all
	python3 scripts/database.py

.PHONY: auth
auth: all build/check.img
	python3 scripts/auth.py
.PHONY: roles
roles: all build/check.img
	python3 scripts/roles.py

.PHONY: registry
registry: all build/check.img
	python3 scripts/registry.py

.PHONY: sessions
sessions: all build/check.img
	python3 scripts/sessions.py

.PHONY: presence
presence: all build/check.img
	python3 scripts/presence.py

.PHONY: events
events: all build/check.img
	python3 scripts/events.py

.PHONY: audit
audit: all build/check.img
	python3 scripts/audit.py

build/user/center.o build/user/client.o: $(CRYPTO)
build/user/center.o build/user/client.o: private CFLAGS := $(filter-out -mcmodel=kernel,$(CFLAGS)) $(CRYPTO_INC)
build/user/shell.elf: build/user/center.o build/user/client.o $(TLS_LIBS)
build/user/shell.elf: LIBS += build/user/center.o build/user/client.o $(TLS_LIBS)
.PHONY: gui pointer-test
pointer-test: all
	python3 scripts/pointer.py
gui: all
	python3 scripts/gui.py

WORKSTATIONS ?= 3
FIVE_DIR ?= private-five
.PHONY: provision-five network-five headless-five stop-five
provision-five:
	python3 scripts/provision.py "$(FIVE_DIR)" --workstations 5 $(DEMO_OPTION)
network-five headless-five: all
	python3 scripts/network.py --directory "$(FIVE_DIR)" --workstations 5 $(if $(filter headless-five,$@),--headless)
stop-five:
	python3 scripts/network.py --directory "$(FIVE_DIR)" --stop

.PHONY: network headless stop standalone-core standalone-station launch-test
network headless: all
	python3 scripts/network.py --directory "$(MALL_DIR)" --workstations $(WORKSTATIONS) $(if $(filter headless,$@),--headless)
standalone-core standalone-station: all
	python3 scripts/network.py --$(subst standalone-,,$@)
stop:
	python3 scripts/network.py --directory "$(MALL_DIR)" --stop
launch-test: all
	python3 scripts/launchtest.py

.PHONY: networking security persistence regression reproducible images
images: all $(addprefix build/,$(addsuffix .img,probe invalid check nettest iptest socktest lantest lantest-client cryptotest tlstest))

# Bound the number of simultaneous guests, and avoid concurrent writers
# to the legacy boot logs used by test and recovery.
networking: images
	$(MAKE) -j2 ethernet transport sockets cluster
security: images
	$(MAKE) -j2 crypto protocol
	$(MAKE) tls
	$(MAKE) -j2 auth roles sessions registry audit
persistence: images
	$(MAKE) -j2 storage recovery database
regression: images
	$(MAKE) test
	$(MAKE) -j2 storage recovery negative database
	$(MAKE) networking
	$(MAKE) security
	$(MAKE) -j2 core presence events
	$(MAKE) launch-test
	$(MAKE) gui
reproducible: all
	python3 scripts/reproduce.py

# Optional isolated simulation. A profile lock guards the entire group.
MALL_DIR ?= private
INTERVAL ?= 1
.PHONY: mall mall-five mall-headless mall-headless-five
mall mall-headless: all
	python3 scripts/network.py --directory "$(MALL_DIR)" --workstations 3 --mall --interval "$(INTERVAL)" $(if $(filter mall-headless,$@),--headless)
mall-five mall-headless-five: all
	python3 scripts/network.py --directory "$(FIVE_DIR)" --workstations 5 --mall --interval "$(INTERVAL)" $(if $(filter mall-headless-five,$@),--headless)

SCENARIOS := simulators stop-simulators camera-loss camera-restore door-forced door-held door-normal device-offline device-online door-fail door-timeout
SCENARIOS += energy-normal energy-peak energy-warning meter-offline meter-online \
             light-offline light-online light-fail light-timeout light-normal \
             pa-offline pa-online pa-fail pa-timeout pa-normal
energy-normal energy-peak energy-warning meter-offline meter-online: DEVICE ?= 116
light-offline light-online light-fail light-timeout light-normal: DEVICE ?= 117
pa-offline pa-online pa-fail pa-timeout pa-normal: DEVICE ?= 118
$(filter energy-% meter-% light-% pa-%,$(SCENARIOS)): SCENE = $(lastword $(subst -, ,$@))
.PHONY: $(SCENARIOS)
simulators: SCENE=start
stop-simulators: SCENE=stop
camera-loss: SCENE=loss
camera-restore: SCENE=restore
door-forced: SCENE=forced
door-held: SCENE=held
door-normal: SCENE=normal
device-offline: SCENE=offline
device-online: SCENE=online
door-fail: SCENE=fail
door-timeout: SCENE=timeout
$(SCENARIOS):
	python3 scripts/scenario.py "$(MALL_DIR)" $(SCENE) $(if $(DEVICE),"$(DEVICE)")

.PHONY: domain-test gateway-test isolation-test operations-test m5-gui m5-sync mall-launch-test m5-integration
domain-test: all
	python3 scripts/domain_test.py
isolation-test: all build/check.img
	python3 scripts/isolation.py
gateway-test: all
	python3 scripts/gateway_test.py
operations-test: all build/check.img
	python3 scripts/operations_test.py
m5-gui: all
	python3 scripts/mall_gui.py
m5-sync: all
	python3 scripts/mall_sync.py
mall-launch-test: all
	python3 scripts/mall_launch_test.py
m5-integration: all build/check.img
	$(MAKE) -j1 domain-test isolation-test gateway-test operations-test m5-sync m5-gui mall-launch-test

.PHONY: restart-workstation restart-workstation-five lifecycle-test
restart-workstation:
	python3 scripts/network.py --directory "$(MALL_DIR)" --restart "$(WS)"
restart-workstation-five:
	python3 scripts/network.py --directory "$(FIVE_DIR)" --restart "$(WS)"
lifecycle-test: all
	ACCEL=$(ACCEL) python3 scripts/lifecycle.py

.PHONY: m6-services m6-gui m6-sync m6-mixed m6-integration report-test profile-test
report-test:
	@mkdir -p build
	$(CC) -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -Iuser -Ikernel/include tests/reports.c -o build/report-test
	build/report-test
m6-services: all build/check.img report-test
	set -e; for suite in area energy control directory inventory activity; do python3 scripts/$${suite}_test.py; done
m6-gui: all
	set -e; for scene in energy controls inventory reports layers dashboards; do python3 scripts/m6_gui.py $$scene; done
m6-sync: all
	python3 scripts/mall_sync.py --extended
m6-mixed: all
	python3 scripts/mixed_test.py
profile-test: all
	python3 scripts/mall_profiles.py
	python3 scripts/profile_isolation.py
m6-integration: all build/check.img
	$(MAKE) -j1 lifecycle-test m6-services m6-gui m6-sync m6-mixed profile-test

$(BUILD)/wordmark.h: assets/atlas scripts/wordmark.py
	@mkdir -p $(BUILD)
	python3 scripts/wordmark.py >$@

$(BUILD)/kernel/drivers/display.o: $(BUILD)/wordmark.h
$(BUILD)/kernel/drivers/display.o: CFLAGS += -I$(BUILD)

# Only the geometry unit uses baseline SSE2. Never enable AVX in guests.
build/user/raster.o: private CFLAGS := $(filter-out -mgeneral-regs-only -mcmodel=kernel,$(CFLAGS)) -msse2 -mno-avx -ffp-contract=off -Wframe-larger-than=1024
build/tests/raster.o: private CFLAGS := $(filter-out -mcmodel=kernel,$(CFLAGS)) -Iuser -DGUEST
build/user/raster.o build/tests/raster.o: user/raster.h user/graphics.h user/runtime.h kernel/include/abi.h
build/user/draw.elf: build/user/raster.o build/tests/raster.o
build/user/draw.elf: LIBS += build/user/raster.o build/tests/raster.o
.PHONY: raster-test
raster-test:
	@mkdir -p build
	$(CC) -Wall -Wextra -Werror -O2 -fsanitize=address,undefined -Iuser -Ikernel/include tests/raster.c user/raster.c -o build/raster-test
	build/raster-test
build/user/shell.elf: build/user/raster.o
build/user/shell.elf: LIBS += build/user/raster.o

.PHONY: scheduler-lab
scheduler-lab: $(BUILD)/bench-fcfs.img $(BUILD)/bench-rr.img $(BUILD)/bench-mlfq.img
	python3 scripts/scheduler_lab.py
