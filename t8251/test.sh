set -eu
python3 run-test.py
lib=$PWD/testlib
for name in before after; do
  gcc -O2 -Idev/usr/include/libnl3 -DFIXED=$([ "$name" = before ] && echo 0 || echo 1) -DCODE="\"$name.inc\"" exercise.c -Wl,-rpath,"$lib" "$lib"/libnl-xfrm-3.so.200 "$lib"/libnl-3.so.200 -o "$name"
done
