"""Build pinned freestanding crypto archives with the project's compiler flags."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import subprocess
import sys
import tarfile

root = Path("build/crypto")
root.mkdir(exist_ok=True, parents=True)
for archive in sorted(Path("vendor/crypto").glob("*.tar.gz")):
    with tarfile.open(archive) as src:
        src.extractall(root, filter="data")

bear = root / "bearssl-0.6"
mono = root / "monocypher-4.0.2"
sources = sorted((bear / "src").rglob("*.c")) + [mono / "src/monocypher.c"]


def compile_one(path):
    obj = path.with_suffix(".o")
    subprocess.run([*sys.argv[1:], "-I"+str(bear/"inc"), "-I"+str(bear/"src"),
                    "-ffunction-sections", "-fdata-sections", "-DBR_amd64=0",
                    "-DBR_RDRAND=0", "-DBR_USE_URANDOM=0", "-DBR_USE_UNIX_TIME=0",
                    "-c", path, "-o", obj], check=True)
    return obj


with ThreadPoolExecutor(max_workers=8) as pool:
    objects = list(pool.map(compile_one, sources))
subprocess.run(["llvm-ar", "rcsD", root / "libcrypto.a", *objects], check=True)
