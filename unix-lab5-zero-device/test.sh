#!/bin/bash

set -euo pipefail

DEVICE="/dev/myzero"

if [[ $EUID -ne 0 ]]; then
    echo "Run this script with sudo."
    exit 1
fi

if [[ ! -b "$DEVICE" ]]; then
    echo "FAIL: Block device not found"
    exit 1
fi

echo "PASS: Block device exists"

[[ $(blockdev --getsize64 "$DEVICE") -eq 67108864 ]]
echo "PASS: Device capacity is 64 MiB"

[[ $(blockdev --getro "$DEVICE") -eq 1 ]]
echo "PASS: Device is read-only"

cmp -n 512 "$DEVICE" /dev/zero
echo "PASS: Reading 512 bytes"

cmp -n 4096 "$DEVICE" /dev/zero
echo "PASS: Reading 4096 bytes"

cmp -n 4096 -i 8192:0 "$DEVICE" /dev/zero
echo "PASS: Reading from a different offset"

cmp -n 67108864 "$DEVICE" /dev/zero
echo "PASS: Reading the entire device"

if dd if=/dev/zero of="$DEVICE" bs=512 count=1 status=none 2>/dev/null; then
    echo "FAIL: Write operation was accepted"
    exit 1
else
    echo "PASS: Write operation rejected"
fi

echo
echo "All tests passed successfully!"
