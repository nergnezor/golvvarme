"""Model power cuts for a bridge already selected at app0. No hardware writes."""
from pathlib import Path
import runpy
import struct
import sys
table=runpy.run_path("tools/table_images.py")["table"]
old=table("partitions.csv")
new=table("partitions-oled-matter.csv")
if len(sys.argv)>1:
    assert Path(sys.argv[1]).read_bytes()==old.ljust(3072,b"\xff")
    assert Path(sys.argv[2]).read_bytes()==new.ljust(3072,b"\xff")
def parts(data):
    return {n.rstrip(b"\0").decode():(start,size) for _,_,_,start,size,n,_ in
            struct.iter_unpack("<HBBII16sI",data[:-32])}
a,b=parts(old),parts(new)
assert a['nvs']==b['nvs'] and a['otadata']==b['otadata']
assert a['app0'][0]==b['app0'][0]==0x10000
assert a['app1'][0]!=b['app1'][0]
assert a['app0'][1]==0x140000 and b['app0'][1]==b['app1'][1]==0x1f0000
assert b['app1'][0]+b['app1'][1]==a['coredump'][0]
assert b['app1'][1]>=1846816 and a['app1'][1]<1846816
assert a['spiffs'][0]>=a['app1'][0]+a['app1'][1]
for image in (a,b):
    cursor=0x9000
    for start,size in sorted(image.values()):
        assert cursor==start
        cursor=start+size
    assert cursor==0x400000
# Model exact tables only. A partial write is never assumed bootable.
for i in range(len(new)+1):
    staged=new[:i].ljust(4096,b'\xff')
    safe_before_copy=old.ljust(4096,b'\xff')
    assert safe_before_copy.startswith(old)
    if i<len(new):
        assert not staged.startswith(new) and not staged.startswith(old)
    else:
        assert staged.startswith(new)
print("app0 preserved, app1 relocation required. USB recovery needed for interrupted table rewrite.")
