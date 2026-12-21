"""Subset the offline title face for early boot, before the VFS exists."""
from pathlib import Path

atlas = Path("assets/atlas").read_bytes()
base = 95*(401+577+577)
assert len(atlas) == 452010
print("static const unsigned char wordmark[6][1601] = {")
for char in "MallOS":
    start = base + (ord(char)-32)*1601
    print("{"+",".join(map(str,atlas[start:start+1601]))+"},")
print("};")
