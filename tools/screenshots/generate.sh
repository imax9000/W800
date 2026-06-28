#!/bin/sh

set -e

repo="$(realpath "$(dirname "$0")/../..")"

dir="${repo}/testdata/screenshots/current"

if [ ! -d "${dir}" ]; then mkdir -p "${dir}"; fi

tmp="$(mktemp --directory)"

cd "${repo}"
cp -rv src resources node_modules waftools package.json package-lock.json resources.json wscript "${tmp}"

export PEBBLE_EMULATOR=

cd "${tmp}"

"${repo}/tools/screenshots/gen_configurations.py" "$@"

cp package.json package.json.tmp
jq '.pebble.targetPlatforms |= [.[] | select(. == "basalt" or . == "chalk" or . == "diorite")]' package.json.tmp > package.json
rm package.json.tmp

rm -rf screenshots
jq --raw-output '.pebble.targetPlatforms[]' package.json | while read platform; do
  rm -rf "${dir}/${platform}"
  rm -rf "${dir}/../diff/${platform}"
done


total="$(ls -1 configurations/*.inc | wc -l)"
i=0

# pebble-tool uses /tmp/pb-emulator.json file to keep track of qemu instances.
# Override TMPDIR here would instruct it to store that file in a different
# location, thus not interfering with any other qemu instances running
# concurrently.
export TMPDIR="${tmp}"

for conf in configurations/*.inc; do
  i=$(( i + 1))
  echo '====================================='
  echo
  echo "[${i}/${total}] ${conf}"
  echo
  echo '====================================='

  cp "${conf}" src/c/settings.debug.inc
  pebble clean
  pebble build -- --debug --fake-timestamp="$(date -d '2022/02/24 15:23' +%s)"
  pebble kill
  pebble wipe
  pebble screenshot --all-platforms --vnc

  conf_name="$(basename "${conf}" .inc)"
  for img in screenshots/*; do
    platform="$(basename "${img}")"
    platform="${platform%%_*}"

    output_dir="${dir}/${platform}"
    if [ ! -d "${output_dir}" ]; then mkdir -p "${output_dir}"; fi
    mv "${img}" "${output_dir}/${conf_name}.${img##*.}"
  done
done

rm -rf "${tmp}"
