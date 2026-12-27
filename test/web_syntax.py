"""Parse the actual embedded browser scripts before creating images."""
from pathlib import Path
import subprocess

for path in ("src/page.h", "src/matter_page.h"):
    script = Path(path).read_text().split("<script>")[1].split("</script>")[0]
    subprocess.run(["node", "--check"], input=script, text=True, check=True)
