"""Check release media privacy controls on disposable files."""
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZipFile
from xml.etree import ElementTree as ET

from office_privacy import scrub, verify


def fixture(path, target=None):
    rels = ET.Element("Relationships")
    ET.SubElement(rels, "Relationship", Target="docProps/core.xml")
    ET.SubElement(rels, "Relationship", Target="printerSettings/printerSettings1.bin")
    if target:
        ET.SubElement(rels, "Relationship", TargetMode="External", Target=target)
    with ZipFile(path, "w") as z:
        z.writestr("ppt/printerSettings/printerSettings1.bin", b"test-printer")
        z.writestr("docProps/core.xml", b"test-author")
        z.writestr("docProps/thumbnail.jpeg", b"test-preview")
        z.writestr("_rels/.rels", ET.tostring(rels))
        z.writestr("[Content_Types].xml", b'<Types><Override PartName="/docProps/core.xml"/></Types>')
        z.writestr("word/document.xml", b"<document/>")


def run(folder):
    path = folder / "fixture.docx"
    fixture(path)
    try:
        verify(path)
    except ValueError:
        pass
    else:
        raise AssertionError("Accepted identifying properties")
    scrub(path)
    verify(path)
    with ZipFile(path) as z:
        assert z.read("word/document.xml") == b"<document/>"
        assert all(b"printerSettings" not in z.read(n) and b"docProps" not in z.read(n) for n in z.namelist())
        assert all(i.date_time == (1980, 1, 1, 0, 0, 0) for i in z.infolist())
    for target in ("file:///private", "../unreviewed", "https://example.invalid/remote"):
        fixture(path, target)
        before = path.read_bytes()
        try:
            scrub(path)
        except ValueError:
            assert path.read_bytes() == before
        else:
            raise AssertionError("Accepted external target")
    print("PASS properties, thumbnails, relationship cleanup, timestamps and external link rejection")


if __name__ == "__main__":
    with TemporaryDirectory() as tmp:
        run(Path(tmp))
