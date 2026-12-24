# Edge qualification

**R16 hardware qualification** - [One-tunnel method, rekeys and final results](docs/R16.md).

Test procedures for [Edge builds](https://github.com/mhannis/vyos-edge-build). No lab access or router state is stored here.

- Run python3 boot.py IMAGE.iso on an isolated KVM host for a NIC-free and disk-free serial login check.
- Use sudo unshare -mnpf --mount-proc bash plugins.sh /path/to/extracted/root in a disposable Linux build VM with CPUs 0 through 4. The test checks the VPP plugin in isolation. It does not attach a PCI device.
- See [T8251](t8251/README.md) for original versus patched kernel tests with synthetic data. The submitted single patch is deliberately tested in isolation. R6 carries the lab version of that fix plus five more changes.
- Before deploying another release, retain the prior image and out-of-band access. Confirm identity guard, queue and worker map, QAT VF assignment, matched firmware counts and zero RAS errors under protected traffic. Check 1500 MTU, IPv4 MSS 1398, multiple automatic CHILD_SA renewals in each direction, loss, retransmits and both feed address families. Confirm saved and active configuration agreement, available rollback and dashboard health. Check for detached pages after ACL commits. R5 qualification includes checking that the initial feed state records bind before the refresh timer fires and the page IDs persist during ordinary rule edits. The isolated test uses a synthetic LAN, intentionally exercises a missing snapshot and tests 10,003 entries.

The builder includes its own pinned copies of the checks used by CI. No test in this repository contacts a real router.

The targets are Edge 680 and Edge 3400. The [isolated lifetime regression](t8251/) uses the patch from [VyOS PR 74](https://github.com/vyos/vyos-vpp-patches/pull/74) and externally supplied build dependencies. The [patch queue](https://github.com/vyos/vyos-vpp-patches) carries GPLv3 and the target source keeps the Cisco and Marvell Apache-2.0 notice. OpenAI Codex assisted with this patch and the tests.

## Verify the writable overlay before reboot

When running the pinned installer from a launch script, use a private temporary directory for staging. Restore the normal `umask 022` immediately before executing the installer. An inherited `077` can leave the writable overlay root at mode 0700. That prevents normal users and unprivileged services from traversing the new root even when the SquashFS checksum is correct.

For the two qualified profiles, run `sudo bash check-staged.sh PREVIOUS_IMAGE_DIRECTORY NEW_IMAGE_DIRECTORY` with the actual mounted image directories before reboot. On any mismatch stay on the running image, restore its boot selection and investigate. Keep application directory ownership and permissions separate from the OS directory checks. Never apply recursive permission changes to the configuration or SSH keys.

## R6 qualification

Run `sudo bash check-associations.sh 680` on each spoke and `sudo bash check-associations.sh 3400` at the hub after the previous CHILD_SAs have retired. This compares the ESP SPI sets on these dedicated profiles without exporting keys. Also check the two peer routes and carry protected probes through both tunnels. Repeat after a concurrent lifetime change. Test both directions with both tunnels loaded, and compare WAN receive misses with tunnel counter deltas. Preserve the raw, zero-SPI and unknown-tunnel counters separately.

## R8 driver checks

Run `sudo unshare -mnpf --mount-proc bash pmd-smoke.sh /path/to/build/output/root` for the isolated no-PCI DPDK plugin check. The empty module directory lets DPDK initialize in the temporary sysfs tree. Run `sudo bash test-guard.sh /path/to/build` to exercise both directions and both AAD sizes in a disposable VPP instance using a temporary stand-in. Neither test requires access to a real accelerator. The builder also includes a [RAM-only PMD test](https://github.com/mhannis/vyos-edge-build/blob/main/driver/test-pmd.py).

On the actual lab appliances require raw-api and guard-active equal to one. Compare driver validated deltas, guard accepted-packets and firmware completions over the same traffic window. Record every rejection category separately. No invalid hardware submissions are required for qualification.
