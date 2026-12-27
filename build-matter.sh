set -eu
index=https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core update-index --additional-urls "$index"
arduino-cli core install esp32:esp32@3.3.13 --additional-urls "$index"
arduino-cli lib install OneWire@2.3.8 ArduinoJson@7.4.2
tmp=$(mktemp -d)
mkdir "$tmp/floorheat"
cp src/*.h src/main.cpp "$tmp/floorheat/"
python3 tools/qr_asset.py "$tmp/floorheat/qr_asset.h"
touch "$tmp/floorheat/floorheat.ino"
flags=-DWITH_MATTER
if [ "${1:-}" = oled ]; then
  arduino-cli lib install SSD1306Ascii@1.3.5
  cp partitions-oled-matter.csv "$tmp/floorheat/partitions.csv"
  flags="$flags -DWITH_OLED"
fi
arduino-cli compile --fqbn esp32:esp32:esp32:PartitionScheme=huge_app --build-property "build.extra_flags=$flags" --output-dir "$tmp/out" "$tmp/floorheat"
cp "$tmp/out/floorheat.ino.bin" firmware.bin
cp "$tmp/out/floorheat.ino.merged.bin" factory.bin
