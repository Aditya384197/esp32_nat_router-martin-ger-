# ESP32 Fast Router (minimal, speed-only)

Features: NAT routing, uplink signal strength (RSSI), OTA, WiFi settings. Nothing else.
Target: standard ESP32, ESP-IDF 5.5.x. File names match the original project, so this replaces it.

## IMPORTANT before building
- Extract into a FRESH folder (old `components/`, `include/`, `sdkconfig`, `build/` must not be present).
- If you reuse a folder: delete `sdkconfig`, `sdkconfig.*` (not *.defaults) and `build*/` first.

## Build
    . $IDF_PATH/export.sh
    idf.py set-target esp32
    idf.py build
    idf.py -p COMx flash          # first time: full flash (same partition table as original)
Result: build/esp32_nat_router.bin (use this for later OTA uploads)

## Use
1. Connect to WiFi "ESP32_Fast_Router", password "12345678".
2. Open http://192.168.4.1
3. Enter uplink WiFi name + password (hidden SSID works), set router name/password, Save & reboot.
4. Top of the page shows live uplink signal (dBm). OTA: choose .bin -> Upload.

## Tuning order (test each with iperf, keep what helps)
1. main/main.c: USE_HT40_BANDWIDTH 1 vs 0
2. sdkconfig.defaults: CONFIG_LWIP_L2_TO_L3_COPY=n (saves a copy per packet; may drop packets if RX buffers run out)
3. sdkconfig.defaults: DYNAMIC_RX/TX_BUFFER_NUM 48 -> 64 (if free heap allows), RX_BA_WIN 16 -> 32 (with STATIC_RX 32)
After changing sdkconfig.defaults: delete `sdkconfig` and run `idf.py build` again.

If link fails with "iram0_0_seg overflowed": set CONFIG_ESP_WIFI_EXTRA_IRAM_OPT=n and CONFIG_LWIP_EXTRA_IRAM_OPTIMIZATION=n.

## Security
OTA has no login. Keep the router WiFi password set (default is set).
