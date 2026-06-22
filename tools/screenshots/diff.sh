#!/bin/sh

set -e

dir1=testdata/screenshots/golden
dir2=testdata/screenshots/current
output_dir=testdata/screenshots/diff

find "${dir2}" -type f | while read filename; do
  rel="${filename#${dir2}/}"
  if [ ! -r "${dir1}/${rel}" ]; then continue; fi

  mkdir -p "$(dirname "${output_dir}/${rel}")" || true
  compare "${dir1}/${rel}" "${dir2}/${rel}" "${output_dir}/${rel}" || true
done
