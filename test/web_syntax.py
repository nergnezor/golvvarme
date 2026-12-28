"""Parse the actual embedded browser scripts before creating images."""
from pathlib import Path
import subprocess

for path in ("src/page.h", "src/matter_page.h"):
    script = Path(path).read_text().split("<script>")[1].split("</script>")[0]
    subprocess.run(["node", "--check"], input=script, text=True, check=True)

page = Path("src/page.h").read_text()
assert "showOLED" not in page and "chart" not in page
helpers = page[page.index("const fmt="):page.index("function drawLive")]
subprocess.run(["node"], input=helpers + """
if(fmt(null)!=='–'||fmt(21.22)!=='21,2'||fmt(21)!=='21')throw Error('format')
const [x,y]=zoneBox([33,50],[[31,48,62,86]])
if(x!==44||y!==64)throw Error('corridor')
""", text=True, check=True)
