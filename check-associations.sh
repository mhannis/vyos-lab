#!/bin/bash
# Quiescent check for dedicated profiles, after old inbound SAs retire.
set -euo pipefail
case "${1:-}" in 680) count=2;;3400) count=4;; *) exit 2;;esac
export LC_ALL=C
# Never request kernel key material or print the SPI values.
kernel=$(ip xfrm state list nokeys | awk '/proto esp spi/{print $4}')
bound=$(vppctl show ipsec protect | awk '/\] sa / && /protocol:esp/{for (i=1;i<NF;i++) if($i=="spi") print $(i+1)}')
normalize() {
  while read -r n; do
    [[ $n =~ ^(0x[[:xdigit:]]+|[0-9]+)$ ]] || exit 1
    printf '%08x\n' "$n"
  done | sort
}
a=$(normalize <<<"$kernel")
b=$(normalize <<<"$bound")
if [[ $a != "$b" || $(wc -l <<<"$a") != "$count" ]];then
  echo 'Kernel and protected ESP associations differ or have not settled' >&2
  exit 1
fi
echo "$count kernel and protected ESP associations match"
