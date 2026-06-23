#!/bin/sh

set -e

$(dirname "$0")/gen_configurations.py

dir=testdata/screenshots/current

if [ ! -d "${dir}" ]; then mkdir -p "${dir}"; fi

export PEBBLE_EMULATOR=

cp package.json /tmp/package.json
jq '.pebble.targetPlatforms |= [.[] | select(. == "basalt" or . == "chalk" or . == "diorite")]' /tmp/package.json > package.json

for conf in configurations/*.inc; do
  cp "${conf}" src/c/settings.debug.inc
  pebble clean
  pebble build -- --debug --fake-timestamp="$(date -d '2022/02/24 15:23' +%s)"
  pebble kill
  pebble wipe
  pebble screenshot --all-platforms

  conf_name="$(basename "${conf}" .inc)"
  for img in screenshots/*; do
    platform="$(basename "${img}")"
    platform="${platform%%_*}"

    output_dir="${dir}/${platform}"
    if [ ! -d "${output_dir}" ]; then mkdir -p "${output_dir}"; fi
    mv "${img}" "${output_dir}/${conf_name}.${img##*.}"
  done
done

rm src/c/settings.debug.inc
