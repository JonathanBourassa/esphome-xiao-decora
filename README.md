# XIAO Decora

Work in progress. An ESPHome remote for Home Assistant Assist and Music Assistant on the Seeed XIAO ESP32-S3 Plus 1.47-inch touchscreen. Includes French and English controls and a native LVGL pulse.

Use ESPHome Device Builder 2026.12.2 or later. In a device YAML that already has Wi-Fi and an API encryption key, include this package.

```yaml
packages:
  decora: github://JonathanBourassa/esphome-xiao-decora/decora.yaml@main
```

Keep the existing API key for wireless updates. Use USB for a first install. [Room blueprint](blueprints/decora.yaml) · [MIT license](LICENSE)
