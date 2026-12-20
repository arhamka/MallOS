"""Fictional Tideway Arcade, MALL schema 1. Dimensions in plan units."""
import struct

HEADER = struct.Struct("<4sII")
PLACE = struct.Struct("<12H24s")
MALL, FLOOR, ZONE, SHOP, CAMERA, DOOR = range(1, 7)
FLOORS = (
    ("B1 Parking", "West parking", "East parking", "Service ramp", "Lift lobby", "Vehicle entrance"),
    ("Ground", "Market row", "Garden row", "Security office", "Central atrium", "Main entrance"),
    ("First", "Studio row", "Gallery row", "Facilities office", "Sky court", "East entrance"),
    ("Second", "Food court", "Terrace dining", "Service kitchen", "Dining commons", "Roof entrance"),
)
# Category numbers correspond to fashion, home, gifts, technology, dining.
SHOPS = (
    ("Linen Bay",1), ("Iris",1), ("Kite Lab",4), ("Silva",2), ("Fable",3),
    ("Grove",2), ("Poppy",1), ("Opal Box",3), ("Ember",2), ("Rivet",4),
    ("Orbit",4), ("Fig Leaf",1), ("Nine Pins",3), ("Slope",1), ("Muse",3),
    ("Cobalt",4), ("Copper",2), ("Pencil",3), ("Juniper",2), ("Drift",1),
    ("Yuzu",5), ("Saffron",5), ("Sumac",5), ("Basil",5), ("Bean Bar",5),
    ("Pebble",5), ("Soba",5), ("Tulip Tea",5), ("Olive",5), ("Mango",5),
)


def layout():
    items = []

    def add(kind, name, floor=0, zone=0, rect=(0,0,0,0), category=0, unit=0, flags=0, adapter=0):
        key = len(items)+1
        items.append((key,kind,floor,zone,*rect,category,unit,flags,adapter,name.encode()))
        return key

    add(MALL, "Tideway Arcade")
    for level, names in enumerate(FLOORS):
        floor = add(FLOOR,names[0],rect=(0,0,700,400))
        zones = [add(ZONE,name,floor,0,rect) for name,rect in zip(names[1:]+("Crosswalk",),(
            (0,0,700,114), (0,286,700,114), (0,164,156,72),
            (180,164,340,72), (544,164,156,72), (0,118,700,42)),strict=True)]
        south = add(ZONE,"South corridor",floor,0,(0,240,700,42))
        if level:
            for i in range(10):
                unit = 10*(level-1)+i+1
                name,cat = SHOPS[unit-1]
                add(SHOP,name,floor,zones[i//5],(6+138*(i%5),30+286*(i//5),134,77),
                    cat,unit,1)
        for i in range(13):
            kind = CAMERA if i%2==0 and i!=12 else DOOR
            name = ("Camera" if kind==CAMERA else "Staff door")+f" {level*13+i+1:02}"
            z,x,y = (zones[5],60+116*i,139) if i<6 else (
                (south,60+116*(i-6),261) if i<12 else (zones[2],78,214))
            add(kind,name,floor,z,(x,y,1,1),flags=int(kind==DOOR),adapter=kind-4)
    return items


def encode(items):
    return HEADER.pack(b"MALL",2 if any(r[1]>DOOR for r in items) else 1,len(items))+b"".join(PLACE.pack(*row) for row in items)


METER, LIGHT, SPEAKER = range(7,10)


def facilities(warning=8500, abnormal=12000):
    """Schema 2 extends the immutable v1 prefix with two ordinary areas per floor."""
    items = layout()
    for area in [row for row in items if row[1]==ZONE and row[12] in (b"Crosswalk",b"South corridor")]:
        zone,_,floor,_,_,y,*_ = area
        for kind,label,x in ((METER,"Meter",120),(LIGHT,"Lights",350),(SPEAKER,"PA",580)):
            key = len(items)+1
            items.append((key,kind,floor,zone,x,y+21,1,1,warning if kind==METER else 0,
                          abnormal if kind==METER else 0,int(kind!=METER),
                          kind-4,f"{label} {key}".encode()))
    return items
