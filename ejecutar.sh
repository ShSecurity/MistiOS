#!/usr/bin/env sh
set -eu
cd "$(dirname "$0")"
disk=mistios-datos.img
if [ ! -e "$disk" ]; then
    temporary=$(mktemp ./mistios-datos.XXXXXX)
    trap 'rm -f "$temporary"' EXIT
    truncate -s 1M "$temporary"
    ln "$temporary" "$disk" 2>/dev/null || test -f "$disk"
    rm -f "$temporary"
    trap - EXIT
fi
exec "${QEMU:-qemu-system-i386}" -m 64M -kernel build/mistios.elf \
    -drive "file=$disk,format=raw,if=ide,index=0" -serial stdio -no-reboot
