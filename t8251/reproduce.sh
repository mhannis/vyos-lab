#!/bin/bash
# Run in a fresh copy of this folder beside kit/ and stock/.
set -euo pipefail
cd "$(dirname "$0")"
test ! -e fd
(cd ../kit && sha256sum -c --quiet inputs.sha256)
mkdir fd queue dev testlib
tar xzf ../kit/deps/vpp.tgz -C fd --strip-components=1
tar xzf ../kit/deps/upstream.tgz -C queue --strip-components=1
for dep in ../kit/deps/libnl*.deb; do dpkg-deb -x "$dep" dev;done
cp -L ../stock/usr/lib/x86_64-linux-gnu/libnl{,-xfrm}-3.so.200 testlib/
(
 cd fd
 for patch in ../queue/patches/vpp/*.patch;do git apply --whitespace=nowarn "$patch";done
 cp src/plugins/linux-cp/lcp_ipsec.c ../before.c
 git apply ../0054*.patch
 cp src/plugins/linux-cp/lcp_ipsec.c ../after.c
)
sha256sum -c source.sha256
bash test.sh
bash guest.sh
grep -q 'GUEST PASS' vm.log
