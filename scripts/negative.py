"""Fault injection on temporary copies only."""
from pathlib import Path
import shutil
import subprocess
import tempfile

from qemu import OVMF, command, data_drive, format_data, smoke_test


def main():
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        variables = root / "vars.fd"
        shutil.copyfile(OVMF / "OVMF_VARS_4M.fd", variables)
        image = root / "corrupt.img"
        shutil.copyfile("build/server.img", image)
        bad = bytearray(Path("build/initrd.tar").read_bytes())
        bad[1024] ^= 1  # first byte of the first file, outside header checksums
        archive = root / "initrd.tar"
        archive.write_bytes(bad)
        subprocess.run(["mcopy", "-o", "-i", f"{image}@@1048576",
                        archive, "::/boot/initrd.tar"], check=True)
        smoke_test(command(image, variables), image)
        for ext in (".png", ".log"):
            shutil.copyfile(image.with_suffix(ext), Path("build/corrupt"+ext))

        server = root / "server.img"
        shutil.copyfile("build/server.img", server)
        disk = root / "test.raw"
        format_data(disk)
        before = disk.read_bytes()
        config = root / "error.conf"
        config.write_text('[inject-error]\nevent = "read_aio"\nsector = "1"\nerrno = "5"\n')
        smoke_test(command(server, variables) + data_drive(f"blkdebug:{config}:{disk}"), server)
        log = server.with_suffix(".log")
        shutil.copyfile(log, "build/io-error.log")
        if ("WARN MallFS rejected" not in log.read_text() or
                not any("DRIVER vda " in row and "writes=0 errors=1" in row for row in log.read_text().splitlines()) or before != disk.read_bytes()):
            raise RuntimeError("Guest missed I/O error or modified the disk")
        print("PASS rejected corrupt payload and isolated sector read failure")


if __name__ == "__main__":
    main()
