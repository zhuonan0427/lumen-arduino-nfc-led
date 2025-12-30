# Lumen Archive – NFC + LED Prototype (Arduino)

## What it does
- Emulates an NFC tag (PN532) that opens a URL on tap (Android).
- Syncs an 8×8 NeoPixel matrix pattern with the current “asset type” mode:
  CODE / IMAGE / AUDIO / TEXT.

## Hardware
- Arduino (UNO or compatible)
- PN532 NFC module (SPI)
- WS2812B 8×8 NeoPixel matrix
- Wires + (recommended) external 5V power for LEDs

## Libraries
- Seeed PN532 (example: emulate_tag_ndef)
- Adafruit_NeoPixel

## Pin Notes (typical)
- PN532 SPI uses SS/CS on D10 (as in code).
- NeoPixel DATA on D6 (as in code).