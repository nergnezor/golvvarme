"""Generate two fixed ESP-IDF partition records. No addresses from the network."""
import csv
import hashlib
from pathlib import Path
import struct

types = {"data": 1, "app": 0}
subtypes = {"nvs":2, "ota":0, "ota_0":16,"ota_1":17,"spiffs":130,"coredump":3}

def table(path):
    raw = bytearray()
    for row in csv.reader(Path(path).read_text().splitlines()):
        if not row or row[0].startswith("#"):
            continue
        name, kind, sub, start, size = map(str.strip,row)
        raw.extend(struct.pack("<HBBII16sI",0x50AA,types[kind],subtypes[sub],
                               int(start,0),int(size,0),name.encode(),0))
    return bytes(raw)+b"\xeb\xeb"+b"\xff"*14+hashlib.md5(raw).digest()

if __name__=="__main__":
    with Path("src/fixed_tables.h").open("w") as out:
        print("#pragma once",file=out)
        for name,path in [("oldTable","partitions.csv"),("newTable","partitions-oled-matter.csv")]:
            print("alignas(4) static const uint8_t "+name+"[] = {",file=out)
            b=table(path)
            for i in range(0,len(b),16):
                print("  "+", ".join(hex(x) for x in b[i:i+16])+",",file=out)
            print("};",file=out)
