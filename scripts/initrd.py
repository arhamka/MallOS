"""Deterministic USTAR subset. Store an FNV-1a payload check in uname."""
from io import BytesIO
from pathlib import Path
import tarfile
import subprocess


def build(output):
    with tarfile.open(output, "w", format=tarfile.USTAR_FORMAT) as archive:
        for prefix, root, pattern in (("bin", "build/user", "*.elf"), ("assets", "assets", "*")):
            directory = tarfile.TarInfo(prefix)
            directory.type = tarfile.DIRTYPE
            directory.mode = 0o555
            archive.addfile(directory)
            for path in sorted(Path(root).glob(pattern)):
                # Keep host ELFs intact for GDB. DWARF in the boot archive can
                # exhaust contiguous firmware memory before Limine enters MallOS.
                content = (subprocess.check_output(["llvm-objcopy", "--strip-debug", path, "-"])
                           if prefix == "bin" else path.read_bytes())
                check = 2166136261
                for byte in content:
                    check = ((check ^ byte) * 16777619) & 0xffffffff
                entry = tarfile.TarInfo(f"{prefix}/{path.name}")
                entry.mode = 0o555 if prefix == "bin" else 0o444
                entry.uname = f"{check:08x}"
                entry.size = len(content)
                archive.addfile(entry, BytesIO(content))


if __name__ == "__main__":
    build("build/initrd.tar")
