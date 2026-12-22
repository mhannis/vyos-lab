# T8251 counter synchronization regression

[VyOS PR 74](https://github.com/vyos/vyos-vpp-patches/pull/74) targets rolling at a55bba33. This is an isolated test harness for the submitted lifetime patch. No router connection or credentials are needed. It excludes policy, affinity and QAT changes.

Use a fresh Linux build directory with KVM access. Extract the R4 build kit as kit/ and extract the matching official base's live/filesystem.squashfs with unsquashfs into stock/. Place the t8251 directory alongside those folders and run `bash t8251/reproduce.sh` from the build directory. Use the Ubuntu 24.04 lab environment with gcc, git, python3, iproute2, kmod, cpio, xz-utils and qemu-system-x86. The script expects the same target release and kernel modules as the R4 build.

The harness extracts the relevant SA import and NEWAE sync statements from both source versions. It substitutes minimal VPP types and a test socket sender, uses actual libnl parsing and reads back the Linux XFRM state. The VM uses the original VyOS kernel with a temporary userspace, no NIC and no disk. Synthetic counters replace live traffic. The exercise runs each version on a new synthetic SA and checks the failure on the original before testing the fix. The expected final line from the test is GUEST PASS.

The harness tests lifetime fields in isolation. It does not run an IKE peer, test rekey policy or claim end-to-end behavior for this patch alone.
