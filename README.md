# Edge qualification

Private test procedures for [Edge builds](https://github.com/mhannis/vyos-build). No lab access or router state is stored here.

- Run python3 boot.py IMAGE.iso on an isolated KVM host for a NIC-free and disk-free serial login check.
- Use sudo unshare -mnpf --mount-proc bash plugins.sh /path/to/extracted/root in a disposable Linux build VM with CPUs 0 through 4. The test checks the VPP plugin in isolation. It does not attach a PCI device.
- See [T8251](t8251/README.md) for original versus patched kernel tests with synthetic data. The submitted single patch is deliberately tested in isolation. R4 carries the lab version of that fix plus four more changes.
- Before deploying another release, retain the prior image and out-of-band access. Confirm identity guard, queue and worker map, QAT VF assignment, matched firmware counts and zero RAS errors under protected traffic. Check 1500 MTU, IPv4 MSS 1398, multiple automatic CHILD_SA renewals in each direction, loss, retransmits and both feed address families. Confirm saved and active configuration agreement, available rollback and dashboard health. Check for detached pages after ACL commits. The boot delay and possible ACL detachment remain open issues.

The builder includes its own pinned copies of the checks used by CI. No test in this repository contacts a real router.
