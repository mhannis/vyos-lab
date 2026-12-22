# Edge qualification

Test procedures for [Edge builds](https://github.com/mhannis/vyos-edge-build). No lab access or router state is stored here.

- Run python3 boot.py IMAGE.iso on an isolated KVM host for a NIC-free and disk-free serial login check.
- Use sudo unshare -mnpf --mount-proc bash plugins.sh /path/to/extracted/root in a disposable Linux build VM with CPUs 0 through 4. The test checks the VPP plugin in isolation. It does not attach a PCI device.
- See [T8251](t8251/README.md) for original versus patched kernel tests with synthetic data. The submitted single patch is deliberately tested in isolation. R5 carries the lab version of that fix plus four more changes.
- Before deploying another release, retain the prior image and out-of-band access. Confirm identity guard, queue and worker map, QAT VF assignment, matched firmware counts and zero RAS errors under protected traffic. Check 1500 MTU, IPv4 MSS 1398, multiple automatic CHILD_SA renewals in each direction, loss, retransmits and both feed address families. Confirm saved and active configuration agreement, available rollback and dashboard health. Check for detached pages after ACL commits. R5 qualification includes checking that the initial feed state records bind before the refresh timer fires and the page IDs persist during ordinary rule edits. The isolated test uses a synthetic LAN, intentionally exercises a missing snapshot and tests 10,003 entries.

The builder includes its own pinned copies of the checks used by CI. No test in this repository contacts a real router.

The targets are Edge 680 and Edge 3400. The [isolated lifetime regression](t8251/) uses the patch from [VyOS PR 74](https://github.com/vyos/vyos-vpp-patches/pull/74) and externally supplied build dependencies. The [patch queue](https://github.com/vyos/vyos-vpp-patches) carries GPLv3 and the target source keeps the Cisco and Marvell Apache-2.0 notice. OpenAI Codex assisted with this patch and the tests.
