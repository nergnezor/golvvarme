"""Parse the actual embedded browser scripts before creating images."""
from pathlib import Path
import subprocess

for path in ("src/page.h", "src/matter_page.h"):
    script = Path(path).read_text().split("<script>")[1].split("</script>")[0]
    subprocess.run(["node", "--check"], input=script, text=True, check=True)

# Compare the actual JS decoder with the controller's portrait page layout.
page = Path("src/page.h").read_text()
decoder = page[page.index("function paintOLED"):page.index("const mirror=")]
subprocess.run(["node"], input=decoder + """
for(let bit=0;bit<13;bit++){
 const bytes=new Uint8Array(1024),pixels=new Uint8ClampedArray(32768)
 for(let n=0;n<8192;n++){
  const x=n%64,y=Math.floor(n/64)
  if(n&(1<<bit))bytes[128*Math.floor((63-x)/8)+y]|=1<<((63-x)%8)
 }
 paintOLED(bytes,pixels)
 for(let n=0;n<8192;n++){
  const level=n&(1<<bit)?255:0
  if(pixels[4*n]!==level||pixels[4*n+3]!==255)throw Error('OLED pixel '+n)
 }
}
""", text=True, check=True)
