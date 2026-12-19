"""Compare current artifacts with independently built clean trees."""
from hashlib import sha256
from pathlib import Path
import shutil
import subprocess
import tempfile

files = ("mallos.elf","initrd.tar","server.img","workstation.img")


def hashes(root):
    return {f:sha256((root/"build"/f).read_bytes()).hexdigest() for f in files}


expected = hashes(Path("."))
for i in range(2):
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        for folder in ("boot","kernel","user","tests","vendor","assets","scripts"):
            shutil.copytree(folder,root/folder,ignore=shutil.ignore_patterns("__pycache__"))
        shutil.copy("Makefile",root)
        subprocess.run(["make","-sj8","all"],cwd=root,check=True,timeout=180)
        actual = hashes(root)
        for file in files:
            if actual[file] != expected[file]:
                a = (Path("build")/file).read_bytes()
                b = (root/"build"/file).read_bytes()
                at = next((j for j,(x,y) in enumerate(zip(a,b)) if x!=y),min(len(a),len(b)))
                raise RuntimeError(f"{file} differs at {at} {a[at:at+64]!r} {b[at:at+64]!r}")
for file, digest in expected.items():
    print(digest,file)
print("PASS current and two fresh builds agree")
