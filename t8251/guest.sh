set -eu
mkdir -p vm/{dev,proc,sys,bin,lib,lib64}
for exe in /usr/bin/{dash,uname,mount} /usr/sbin/{ip,insmod} "$PWD"/{before,after};do
 cp -L "$exe" vm/bin/
 for dep in $(ldd "$exe"|awk '/=> \// {print $3} $1~/^\// {print $1}');do cp -L "$dep" vm/lib/; done
done
cp -L /lib64/ld-linux-x86-64.so.2 vm/lib64/
for m in xfrm_user esp4 seqiv echainiv;do
 modprobe -d "$(realpath ../stock)" -S 6.18.68-1-vyos --show-depends $m |while read op path;do xzcat "$path" >vm/$(basename "$path" .xz);done
done
cat > vm/init <<'EOF'
#!/bin/dash
export PATH=/bin
mount -t devtmpfs devtmpfs /dev
exec </dev/console >/dev/console 2>&1
mount -t proc proc /proc
mount -t sysfs sysfs /sys
uname -r
run(){
 for n in xfrm_algo xfrm_user esp4 geniv seqiv echainiv;do insmod /$n.ko || return 1;done
 for n in before after;do
 ip xfrm state add src 192.0.2.1 dst 192.0.2.2 proto esp spi 4097 mode tunnel reqid 7 enc "ecb(cipher_null)" "" || return 1
 /bin/$n || return 1
 ip xfrm state delete src 192.0.2.1 dst 192.0.2.2 proto esp spi 4097 || return 1
 done
 echo "GUEST PASS"
}
run || echo "GUEST FAIL"
echo o > /proc/sysrq-trigger
EOF
chmod +x vm/init
(cd vm;find . -print0 | cpio --quiet --null -o -H newc) >guest.cpio
timeout 19 qemu-system-x86_64 -enable-kvm -cpu host -m 512M -nodefaults -no-reboot -nic none -nographic -serial stdio -kernel ../stock/boot/vmlinuz -initrd guest.cpio -append 'console=ttyS0 quiet panic=1 rdinit=/init' >vm.log 2>&1 || :
tail -15 vm.log
