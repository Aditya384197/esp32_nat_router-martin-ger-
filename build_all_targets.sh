#!/usr/bin/env bash
# Build only the supported classic ESP32 target.
set -euo pipefail

TARGET="esp32"
BUILD_DIR="build_esp32"
SDKCONFIG_FILE="sdkconfig.esp32"
OTA_SLOT_BYTES=$((1536 * 1024))
OTA_WARN_PERCENT=90

echo "===== Building ${TARGET} only ====="
idf.py -B "${BUILD_DIR}" -D "SDKCONFIG=${SDKCONFIG_FILE}" -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults" set-target "${TARGET}"
idf.py -B "${BUILD_DIR}" -D "SDKCONFIG=${SDKCONFIG_FILE}" -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults" fullclean
idf.py -B "${BUILD_DIR}" -D "SDKCONFIG=${SDKCONFIG_FILE}" -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults" build

APP="${BUILD_DIR}/esp32_nat_router.bin"
test -s "${APP}"
APP_SIZE=$(stat -c%s "${APP}" 2>/dev/null || stat -f%z "${APP}")
if (( APP_SIZE > OTA_SLOT_BYTES )); then
  echo "ERROR: ESP32 app (${APP_SIZE} bytes) exceeds OTA slot (${OTA_SLOT_BYTES} bytes)."
  exit 1
fi
PERCENT=$((APP_SIZE * 100 / OTA_SLOT_BYTES))
echo "ESP32 OTA slot usage: ${APP_SIZE}/${OTA_SLOT_BYTES} bytes (${PERCENT}%)"
if (( PERCENT >= OTA_WARN_PERCENT )); then
  echo "WARNING: ESP32 app is using at least ${OTA_WARN_PERCENT}% of the OTA slot."
fi

OUT="firmware_esp32"
mkdir -p "${OUT}"
rm -f "${OUT}"/*.bin
cp "${APP}" "${OUT}/esp32_nat_router.bin"
cp "${BUILD_DIR}/bootloader/bootloader.bin" "${OUT}/bootloader.bin"
cp "${BUILD_DIR}/partition_table/partition-table.bin" "${OUT}/partition-table.bin"
cp "${BUILD_DIR}/ota_data_initial.bin" "${OUT}/ota_data_initial.bin"

for FILE in "${OUT}/esp32_nat_router.bin" "${OUT}/bootloader.bin" "${OUT}/partition-table.bin" "${OUT}/ota_data_initial.bin"; do
  test -s "${FILE}"
  echo "Verified: ${FILE} ($(stat -c%s "${FILE}") bytes)"
done

echo "ESP32 firmware build completed successfully. No ESP32-S3 build was run."
