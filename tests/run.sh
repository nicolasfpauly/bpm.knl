#!/bin/sh
set -eu
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cp -R "${KENNEL:?}/synth_sdk" "$tmp/sdk"
cp -R ../src/. "$tmp/sdk/"
for f in tempo listen; do
 ${CC:-clang} -O1 -g -fsanitize=address,undefined -DOP1_HOST -I . -I "$tmp/sdk" "$f.c" -o "$tmp/$f"
 UBSAN_OPTIONS=halt_on_error=1 "$tmp/$f"
done
