#!/bin/bash
# Run as root after "add system image" and before reboot. Read only.
set -euo pipefail
test "$#" = 2 || { echo "Usage: $0 PREVIOUS_IMAGE_DIRECTORY NEW_IMAGE_DIRECTORY" >&2;exit 2; }
old=$(realpath -e "$1")
new=$(realpath -e "$2")
test "$old" != "$new"
for f in . rw rw/etc rw/etc/ssh rw/opt rw/opt/vyatta rw/opt/vyatta/etc; do
  for tree in "$old" "$new"; do
    test -d "$tree/$f" && test ! -L "$tree/$f" || { echo "Bad directory $f" >&2;exit 1; }
    test "$(stat -c '%u:%g:%a' "$tree/$f")" = '0:0:755' || { echo "Unexpected directory metadata for $f" >&2; exit 1; }
  done
done
cfg=rw/opt/vyatta/etc/config
test "$(stat -c '%u:%g:%a' "$old/$cfg")" = "$(stat -c '%u:%g:%a' "$new/$cfg")"
cmp -s "$old/$cfg/config.boot" "$new/$cfg/config.boot"
test -s "$new/vmlinuz" && test -s "$new/initrd.img" && test -s "$new/${new##*/}.squashfs" || exit 1
echo 'Staged overlay directories, saved configuration and boot files passed'
