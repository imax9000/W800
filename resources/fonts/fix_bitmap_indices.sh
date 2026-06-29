#!/bin/sh

strike="$1"
font="$(dirname "${strike}")"

for file in "${strike}"/*.bitmap; do
  glyph="${font}/$(basename "${file}" .bitmap).glyph"
  if [ ! -r "${glyph}" ]; then
    echo "Glyph for ${file} not found!" >&2
    continue
  fi

  idx="$(awk '$1 == "Encoding:" {print $4}' "${glyph}")"
  sed -i -E -e 's/^(BDFChar: )[0-9]+( .*)/\1'"${idx}"'\2/' "${file}"
done
