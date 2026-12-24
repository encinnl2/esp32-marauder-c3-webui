# ESP32 Marauder C3 SuperMini WebUI

ESP32 Marauder v1.19.2 for the bare **ESP32-C3 SuperMini** (4 MB flash, no PSRAM,
no display, no SD, no buttons), based on the FCsab C3 SuperMini port, with a
device-hosted WebUI control panel added.

The firmware is still ESP32 Marauder (serial CLI included). The WebUI runs on
the ESP32-C3 itself and serves a Marauder-style dashboard over its own softAP.

## WebUI

1. Power the board.
2. Join Wi-Fi: **Marauder-C3** / password: **marauder123**
3. Open **http://192.168.4.1/**

Features:

- Wi-Fi scan, AP/STA lists, selection, channel control
- SSID list tools and single/multi-target actions (deauth, beacon, probe,
  rickroll, funny, badmsg, sleep, SAE, CSA, quiet, etc.)
- Presets for scans, attacks, BLE scans/sniffs and BLE spam
- BLE device list and clear
- Marauder console (raw CLI commands, settings toggles)
- Status, LED status, radio stop, reboot
- Timed auto-stop for radio operations with automatic softAP restore

The USB serial CLI remains available at **115200 baud** with `CDCOnBoot=cdc`
(USB Serial/JTAG). Boot waits at most 1.5 s for a serial monitor so the AP and
WebUI still start when powered without a host.

Wi-Fi radio operations take the radio away from the softAP while running; the
WebUI times them out automatically and restores `Marauder-C3`. BLE operations
keep the AP online.

The WebUI initializes the Wi-Fi driver once through Arduino's WiFi library
(no raw init/deinit handoff) and caps softAP TX power at 8.5 dBm, which avoids
the invisible-softAP problem seen on some ESP32-C3 SuperMini boards at
default/max TX power. The serial CLI logs `[WebUI]` startup diagnostics for
Wi-Fi init, softAP result, channel/config status, AP IP/mode and free heap.

## Firmware images

Builds are produced by GitHub Actions (`.github/workflows/build.yml`) using
Arduino ESP32 core 3.3.4 with FQBN:

```
esp32:esp32:esp32c3:FlashSize=4M,PartitionScheme=min_spiffs,CDCOnBoot=cdc
```

Each successful build is attached to the rolling release
[`webui-latest`](../../releases/tag/webui-latest) and the workflow artifacts:

- `esp32_marauder_v1.19.2_c3_supermini_webui_merged.bin` - full 4 MB image, flash at `0x0`
- `esp32_marauder_v1.19.2_c3_supermini_webui.bin` - app only, flash at `0x10000`
- `SHA256SUMS`

## Flash

```bash
python3 -m pip install --user esptool
esptool.py --chip esp32c3 -p /dev/ttyACM0 -b 921600 \
  write_flash --flash_mode dio --flash_freq 80m --flash_size 4MB \
  0x0 esp32_marauder_v1.19.2_c3_supermini_webui_merged.bin
```

Hold BOOT and plug USB if the board does not enter the bootloader.

## Notes and limits

- Headless: no TFT, SD, GPS or buttons; WebUI + serial CLI only.
- 2.4 GHz Wi-Fi + BLE 5.0 only (no 5 GHz, no Bluetooth Classic).
- 4 MB flash, `min_spiffs` partition table; OTA/web upload disabled.
- Wi-Fi and BLE share the radio and cannot run simultaneously.
- The `disableCore0WDT(): Failed to remove Core 0 IDLE task from WDT` message
  from Arduino's C3 core init is harmless and does not stop boot.
- Hardware verification of AP restore after every scan/attack mode is still
  recommended on a real C3 SuperMini.

Not affiliated with justcallmekoko or the ESP32 Marauder project. Use only on
networks and devices you own or have explicit permission to assess.
