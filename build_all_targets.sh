#!/usr/bin/env bash
# Build only the supported ESP32 and ESP32-S3 firmware targets.
set -euo pipefail

TARGETS=(esp32 esp32s3)
OTA_SLOT_BYTES=$((1536 * 1024))
OTA_MAX_PERCENT=95

build_target() {
  local target="$1"
  local build_dir="build_${target}"
  local sdkconfig_file="sdkconfig.${target}"
  local defaults="sdkconfig.defaults"
  [[ "${target}" == "esp32s3" ]] && defaults+=";sdkconfig.defaults.esp32s3"

  echo "===== Building ${target} ====="
  local args=(-B "${build_dir}" -D "SDKCONFIG=${sdkconfig_file}" -D "SDKCONFIG_DEFAULTS=${defaults}")
  idf.py "${args[@]}" set-target "${target}"
  idf.py "${args[@]}" clean
  idf.py "${args[@]}" build

  local app="${build_dir}/esp32_nat_router.bin"
  test -s "${app}"
  local size
  size=$(stat -c%s "${app}" 2>/dev/null || stat -f%z "${app}")
  local percent=$((size * 100 / OTA_SLOT_BYTES))
  echo "OTA slot usage: ${size}/${OTA_SLOT_BYTES} bytes (${percent}%)"
  if (( percent >= OTA_MAX_PERCENT )); then
    echo "WARNING: app uses ${percent}% of OTA slot (threshold ${OTA_MAX_PERCENT}%)"
  fi

  local out="firmware_${target}"
  mkdir -p "${out}"
  rm -f "${out}"/*.bin
  cp "${app}" "${out}/esp32_nat_router.bin"
  cp "${build_dir}/bootloader/bootloader.bin" "${out}/bootloader.bin"
  cp "${build_dir}/partition_table/partition-table.bin" "${out}/partition-table.bin"
  cp "${build_dir}/ota_data_initial.bin" "${out}/ota_data_initial.bin"
  for file in "${out}/esp32_nat_router.bin" "${out}/bootloader.bin" "${out}/partition-table.bin" "${out}/ota_data_initial.bin"; do
    test -s "${file}"
    echo "Verified: ${file} ($(stat -c%s "${file}" bytes))"
  done
}

for target in "${TARGETS[@]}"; do
  build_target "${target}"
done

echo "Both ESP32 and ESP32-S3 firmware builds completed successfully."
