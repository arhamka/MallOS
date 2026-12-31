"""Build a local source and image release from one committed tree."""
import argparse
import gzip
import hashlib
from pathlib import Path
import shutil
import subprocess
import tarfile
import tempfile


def git(*args):
    return subprocess.check_output(["git", *args])


def public(path):
    # Include reviewed editor and CI files. Reject other dot paths and launch data.
    if path.as_posix() in {"LICENSE","README.md","ENVIRONMENT.md","AGENTS.md","Makefile",".gitignore",
                           ".github/workflows/boot.yml",".vscode/tasks.json",".vscode/launch.json",
                           "windows/MallOS.cs",
                           "windows/Smoke.cs","windows/MallOS.ini",
                           "docs/evidence/m5/synchronization.txt",
                           "assets/atlas","assets/font-license","assets/station"}:
        return True
    if any(p.startswith(".") or p.startswith("private") for p in path.parts):
        return False
    suffixes = {"kernel":{".asm",".h",".c",".ld"}, "user":{".c",".h",".ld"},
                "scripts":{".py",".sh"}, "tests":{".c"}, "boot":{".conf"},
                "docs":{".md",".png",".json",".svg",".jsonl"},
                "vendor":{".h",".md",".gz",".EFI"}}
    if path.parts[0]=="vendor" and path.name in {"SHA256SUMS","COPYING","LICENSE",
                                                  "BearSSL-LICENSE","Monocypher-LICENSE"}:
        return True
    return path.suffix in suffixes.get(path.parts[0],set())


def source(commit, archive):
    listing = git("ls-tree","-rz",commit).split(b"\0")
    files = []
    for entry in listing:
        if not entry:
            continue
        meta,name = entry.decode().split("\t",1)
        if not meta.startswith(("100644 blob ","100755 blob ")) or not public(Path(name)):
            raise ValueError(f"Review unrecognized release input {name}")
        files.append(name)
    with archive.open("xb") as out, gzip.GzipFile(filename="",mode="wb",fileobj=out,mtime=0) as zipped:
        zipped.write(git("archive","--format=tar","--prefix=MallOS/",commit,"--",*files))
    with tarfile.open(archive) as tar:
        included=[p.name for p in tar if p.isfile()]
        if sorted(included)!=sorted("MallOS/"+name for name in files):
            raise ValueError("Archive differs from the approved paths")
        tar.extractall(archive.parent,filter="data")
    return archive.parent/"MallOS"


def digest(file):
    with file.open("rb") as f:
        return hashlib.file_digest(f,"sha256").hexdigest()


def notices(output):
    files=("vendor/limine/LICENSE","vendor/lwip/COPYING","vendor/crypto/BearSSL-LICENSE",
           "vendor/crypto/Monocypher-LICENSE","assets/font-license")
    output.write_bytes(b"".join(name.encode()+b"\n\n"+Path(name).read_bytes()+b"\n\n" for name in files))


def release(submission,destination=None):
    commit=git("rev-parse","HEAD").decode().strip()
    if git("status","--porcelain","--untracked-files=no"):
        raise RuntimeError("Commit or resolve tracked changes before packaging")
    build=Path("build")
    target=destination or build/("submission" if submission else "release")
    build.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=build) as tmp:
        stage=Path(tmp)
        clean=source(commit,stage/"MallOS-source.tar.gz")
        subprocess.run(["make","-sj8","images"],cwd=clean,check=True,timeout=300)
        for name in ("server.img","workstation.img","initrd.tar","mallos.elf"):
            artifact=clean/"build"/name
            if digest(artifact)!=digest(build/name):
                raise RuntimeError(f"Different local and clean {name}")
            if name.endswith(".img"):
                shutil.copyfile(artifact,stage/name)
        (stage/"REVISION").write_text(commit+"\n")
        shutil.copyfile(clean/"docs/RELEASE.md",stage/"RELEASE.md")
        notices(stage/"THIRD-PARTY-NOTICES.txt")
        if submission:
            for name in ("MallOS-report.docx","MallOS-presentation.pptx"):
                shutil.copyfile(build/"academic"/name,stage/name)
            for name in ("MallOS.mp4","recording.json"):
                shutil.copyfile(build/"recording"/name,stage/name)
            for name in ("DEMO.md","VIVA.md","M7_REPORT.md"):
                shutil.copyfile(clean/"docs"/name,stage/name)
        files=sorted(f for f in stage.iterdir() if f.is_file())
        sums=stage/"SHA256SUMS"
        sums.write_text("".join(f"{digest(f)}  {f.name}\n" for f in files))
        target.mkdir(exist_ok=True)
        for f in files+[sums]:
            f.replace(target/f.name)
        subprocess.run(["sha256sum","-c","SHA256SUMS"],cwd=target,check=True)
        print("Verified",commit,target)


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--submission",action="store_true",help="Include local academic outputs and footage")
    release(parser.parse_args().submission)
