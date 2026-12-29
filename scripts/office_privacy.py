"""Remove optional application, author, time and thumbnail parts from OOXML."""
from pathlib import Path
from xml.etree import ElementTree as ET
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo


def clean_template(data):
    # Preserve namespace prefixes referenced by Office compatibility rules.
    # lxml is supplied with the academic generator, never required at boot.
    from lxml import etree
    root = etree.fromstring(data)
    for item in root.xpath("//*[local-name()='creationId' or local-name()='rsids']"):
        parent = item.getparent()
        parent.remove(item)
        for local in ("ext", "extLst"):
            if len(parent) or etree.QName(parent).localname != local:
                break
            ancestor = parent.getparent()
            ancestor.remove(parent)
            parent = ancestor
    return etree.tostring(root, encoding="UTF-8", xml_declaration=True, standalone=True)


def optional(name):
    return name.lstrip("/").startswith("docProps/") or "printerSettings" in name.split("/")


def verify(path):
    with ZipFile(path) as archive:
        names = archive.namelist()
        if archive.testzip() or len(set(names)) != len(names):
            raise ValueError("Damaged or duplicate Office part")
        for name in names:
            if optional(name):
                raise ValueError("Document properties still present")
            if name.endswith(".xml") and any(tag in archive.read(name) for tag in (b":creationId", b":rsids")):
                raise ValueError("Template creation metadata still present")
            if name.endswith(".rels") or name == "[Content_Types].xml":
                for link in ET.fromstring(archive.read(name)):
                    dest = link.get("Target", link.get("PartName", ""))
                    if link.get("TargetMode") == "External" or optional(dest) or link.get("ContentType", "").endswith(".printerSettings"):
                        raise ValueError("External resource or property reference")


def scrub(path):
    clean = Path(str(path) + ".sanitized")
    with ZipFile(path) as original, ZipFile(clean, "w") as out:
        for name in original.namelist():
            if optional(name):
                continue
            data = original.read(name)
            if name.endswith(".xml") and (b":creationId" in data or b":rsids" in data):
                data = clean_template(data)
            if name.endswith(".rels") or name == "[Content_Types].xml":
                xml = ET.fromstring(data)
                changed = False
                for link in list(xml):
                    dest = link.get("Target", link.get("PartName", ""))
                    if optional(dest) or link.get("ContentType", "").endswith(".printerSettings"):
                        xml.remove(link)
                        changed = True
                if changed:
                    data = ET.tostring(xml, encoding="utf-8", xml_declaration=True)
            out.writestr(ZipInfo(name), data, compress_type=ZIP_DEFLATED)
    verify(clean)
    clean.replace(path)
