"""Create a fresh MallFS v2 volume, optionally importing a clean v1 disk."""
import argparse
import os
from pathlib import Path
import struct

HOME, DATA, TABLE_BYTES = 672, 1312, 640 * 512
BLOCKS, INODES = 32768, 1024


def checksum(data):
    h = 2166136261
    for byte in data:
        h = ((h ^ byte) * 16777619) & 0xffffffff
    return h


def size(blocks=BLOCKS):
    return (DATA + 8 * blocks + 8) * 512


def import_v1(source, tables):
    if source.is_symlink() or not source.is_file() or source.stat().st_size != 4194304:
        raise ValueError("Expected a regular 4 MiB v1 disk")
    raw = source.read_bytes()
    magic, version, bitmap = struct.unpack_from("<4sII", raw)
    if ((magic, version) != (b"MLFS", 1) or bitmap > 255 or any(raw[512:1024])
            or checksum(raw[:508]) != struct.unpack_from("<I", raw, 508)[0]):
        raise ValueError("Damaged v1 metadata or pending journal. Recover a copy first.")
    blocks, names, parents, dirs = [], set(), {}, set()
    for i in range(8):
        if not bitmap & (1 << i):
            continue
        block = raw[8192+i*4096:8192+(i+1)*4096]
        info = raw[16+i*48:16+(i+1)*48]
        name, kind, mode, uid, length = struct.unpack("<32s4I", info)
        name = name.split(b"\0")[0]
        parent = struct.unpack_from("<I", raw, 432+4*i)[0]
        if (not 0 < len(name) < 32 or name in (b".", b"..") or b"/" in name
                or min(name) <= 32 or max(name) > 127 or (parent, name) in names
                or checksum(block) != struct.unpack_from("<I", raw, 400+4*i)[0]
                or uid != 1000 or (kind, mode) not in ((1, 0o700), (2, 0o600))
                or length > 4096 or (kind == 1 and length)):
            raise ValueError("Invalid inode or block")
        names.add((parent, name))
        parents[i+1] = parent
        if kind == 1:
            dirs.add(i+1)
        if length:
            struct.pack_into("<II", tables, 65536+8*len(blocks), 0xffffffff, checksum(block))
            blocks.append(block)
        b = len(blocks) if length else 0
        struct.pack_into("<48sIII", tables, 64*i, info, parent, b, b)
    for item in parents:
        seen = set()
        while parents[item]:
            item = parents[item]
            if item not in dirs or item in seen:
                raise ValueError("Invalid directory structure")
            seen.add(item)
    return blocks


def create(path, source=None, blocks=BLOCKS, inodes=INODES):
    if not (8 <= blocks <= BLOCKS and 8 <= inodes <= INODES):
        raise ValueError("Invalid geometry")
    tables = bytearray(TABLE_BYTES)
    contents = import_v1(source, tables) if source else []
    head = bytearray(512)
    struct.pack_into("<4s5I", head, 0, b"MLFS", 2, inodes, blocks, 0, checksum(tables))
    struct.pack_into("<I", head, 508, checksum(head[:508]))
    with path.open("xb") as disk:
        os.fchmod(disk.fileno(), 0o600)
        disk.write(head)
        disk.seek(HOME*512)
        disk.write(tables)
        disk.seek(DATA*512)
        for block in contents:
            disk.write(block)
        disk.seek(size(blocks)-512)
        disk.write(bytes(range(256))*2)
        disk.flush()
        os.fsync(disk.fileno())


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("destination", type=Path)
    parser.add_argument("--import-v1", type=Path)
    args = parser.parse_args()
    create(args.destination, args.import_v1)
