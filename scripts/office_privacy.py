"""Remove optional application, author, time and thumbnail parts from OOXML."""
from pathlib import Path
from xml.etree import ElementTree as ET
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo


def verify(path):
    with ZipFile(path) as archive:
        names = archive.namelist()
        if archive.testzip() or len(set(names)) != len(names):
            raise ValueError("Damaged or duplicate Office part")
        for name in names:
            if name.startswith("docProps/"):
                raise ValueError("Document properties still present")
            if name.endswith(".rels") or name == "[Content_Types].xml":
                for link in ET.fromstring(archive.read(name)):
                    dest = link.get("Target", link.get("PartName", ""))
                    if link.get("TargetMode") == "External" or dest.lstrip("/").startswith("docProps/"):
                        raise ValueError("External resource or property reference")


def scrub(path):
    clean = Path(str(path) + ".sanitized")
    with ZipFile(path) as original, ZipFile(clean, "w") as out:
        for name in original.namelist():
            if name.startswith("docProps/"):
                continue
            data = original.read(name)
            if name.endswith(".rels") or name == "[Content_Types].xml":
                xml = ET.fromstring(data)
                changed = False
                for link in list(xml):
                    dest = link.get("Target", link.get("PartName", ""))
                    if dest.lstrip("/").startswith("docProps/"):
                        xml.remove(link)
                        changed = True
                if changed:
                    data = ET.tostring(xml, encoding="utf-8", xml_declaration=True)
            out.writestr(ZipInfo(name), data, compress_type=ZIP_DEFLATED)
    verify(clean)
    clean.replace(path)
