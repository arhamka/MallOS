"""Build a partitioned UEFI disk without mounts or root privileges."""

import argparse
import os
from pathlib import Path
import struct
from subprocess import run
from tempfile import TemporaryDirectory

SECTOR = 512
START = 2048
SIZE = 64 * 1024 * 1024 // SECTOR


def build(role, output, resolution="1280x720"):
    os.environ.update(TZ="UTC", SOURCE_DATE_EPOCH="1704067200")
    config = Path("boot/limine.conf").read_text()
    config = config.replace("1280x720x32", resolution+"x32")
    if role == "workstation":
        config = config.replace("default_entry: 1", "default_entry: 2")
    elif role in ("bench-fcfs","bench-rr","bench-mlfq","invalid","probe","nettest","iptest","socktest","lantest","lantest-client","cryptotest","tlstest","check"):
        config = config.replace("role=server", f"role={role}")

    with TemporaryDirectory(dir=output.parent) as directory:
        disk = Path(directory) / "disk.img"
        conf = Path(directory) / "limine.conf"
        conf.write_text(config)
        with disk.open("wb") as image:
            image.truncate((START + SIZE) * SECTOR)
            # MBR partition 1, EFI system type, with LBA start and sector count.
            image.seek(446)
            image.write(struct.pack("<B3sB3sII", 0, b"\x20\x21\0", 0xef,
                                    b"\xfe\xff\xff", START, SIZE))
            image.seek(510)
            image.write(b"\x55\xaa")

        esp = f"{disk}@@{START * SECTOR}"
        run(["mformat", "-i", esp, "-F", "-N", "0x4d414c4c", "-v", "MALLOS", "-H", str(START), "::"], check=True)
        run(["mmd", "-i", esp, "::/EFI", "::/EFI/BOOT", "::/boot"], check=True)
        run(["mcopy", "-i", esp, "vendor/limine/BOOTX64.EFI", "::/EFI/BOOT/"], check=True)
        run(["mcopy", "-i", esp, "build/mallos.elf", "::/boot/"], check=True)
        run(["mcopy", "-i", esp, "build/initrd.tar", "::/boot/"], check=True)
        run(["mcopy", "-i", esp, conf, "::/"], check=True)
        disk.replace(output)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("role", choices=["bench-fcfs","bench-rr","bench-mlfq","server", "workstation", "invalid", "probe", "nettest","iptest","socktest","lantest","lantest-client","cryptotest","tlstest","check"])
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    build(args.role, args.output)
