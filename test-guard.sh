#!/bin/bash
# SPDX-License-Identifier: Apache-2.0
# Run as root in a disposable builder. Takes a completed ci/build.sh work directory.
set -euo pipefail
test "$EUID" = 0
here=$(cd "$(dirname "$0")" && pwd)
build=$(realpath "$1")
w=$build/output
s=$w/fd/src
d=$w/dev/usr
lib=$w/root/usr/lib/x86_64-linux-gnu
tmp=$(mktemp -d)
cd "$tmp"
trap 'rm -f -- "$tmp"/{mock.c,mock.o,mock.so,offline.sh}; rmdir "$tmp"' EXIT
cat "$build/kit/src/qat_guard.c" "$here/guard-test.inc" >mock.c
gcc -c -o mock.o -O2 -fPIC -fno-strict-aliasing -march=x86-64-v2 -D_GNU_SOURCE -Werror=implicit-function-declaration -I"$build/kit/src" -I"$w/build" -I"$s/plugins" -I"$s" -I"$d/include" -I"$d/include/libnl3" mock.c
objects=()
for obj in "$w"/build/lcp_*.o;do
  [[ $obj == */lcp_qat_guard.o ]] || objects+=("$obj")
done
gcc -shared -o mock.so mock.o "${objects[@]}" "$lib"/libnl-xfrm-3.so.200 "$lib"/liblcp.so.25.10.0 "$lib"/libnl-3.so.200 "$lib"/libnl-route-3.so.200
# The temporary plugin exists only inside this test's mount namespace.
sed -e 's|mount --bind "$r/var/lib/native-vpp-r2/linux_nl_plugin.so"|mount --bind "$PWD/mock.so"|' \
    -e '/show edge qat guard/c\   chroot "$r" /usr/bin/vppctl test edge offline | grep "valid 4 rejected 4 delivered 4"\n   chroot "$r" /usr/bin/vppctl show edge qat guard | grep "range 4"' "$build/kit/smoke.sh" >offline.sh
unshare -mnpf --mount-proc bash offline.sh "$w/root"
