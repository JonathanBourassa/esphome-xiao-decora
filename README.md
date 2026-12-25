# XIAO Decora

An experimental Home Assistant and Music Assistant remote for the Seeed XIAO ESP32-S3 Plus with the 1.47-inch touch display. English and French, with native LVGL animation.

## Choose one first install

- **USB and phone** — Flash the [factory image](https://raw.githubusercontent.com/JonathanBourassa/esphome-xiao-decora/main/xiao-decora-0.2.0.factory.bin) with [ESPHome Web](https://web.esphome.io/). Scan the QR on the display, join Decora-Setup and enter your Wi-Fi details. If the portal stays closed, open [192.168.4.1](http://192.168.4.1/) while connected. Press USR2 to reopen the QR.
- **ESPHome Device Builder** — Create a new device named `xiao-decora`, replace its YAML with [the full configuration](decora.yaml) and install over USB. It reads the standard `wifi_ssid` and `wifi_password` secrets. Change `name` for additional panels. Use ESPHome 2026.12.2 or later.

## Pair

On a trusted network, add the discovered ESPHome device in Home Assistant under **Settings → Devices & services** within 15 minutes of power-up. Restart an unpaired panel to reopen setup.

For the factory image, then choose **Take control** in Device Builder to import the [full editable YAML](factory.yaml). Keep the discovered device name for the first update. Accept the pairing request in Builder if prompted and confirm the API key is saved before updating wirelessly.

Use the [room blueprint](blueprints/decora.yaml) to link the panel to your assistant and music player.

[Decora files (MIT)](LICENSE) · [Third-party notices](THIRD_PARTY_NOTICES.md) · [Firmware source and licenses (includes GPLv3 ESPHome runtime)](xiao-decora-0.2.0-source.zip)

Factory SHA-256 `8393ada46f07ea88cc7e48fc235dfe32843ee43300e99c57f8f5fa5396c1ea82`
