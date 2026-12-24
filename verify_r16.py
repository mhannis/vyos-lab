"""Validate a downloaded R16 CSV and recompute per-path results offline."""
import csv
from collections import defaultdict
from statistics import mean
import sys


def check(rows):
    groups = defaultdict(list)
    for row in rows:
        groups[row["path"]].append(row)
    expected = {"680 A to 3400": 2, "680 B to 3400": 2,
                "3400 to 680 A": 1, "3400 to 680 B": 1}
    if {k: len(v) for k, v in groups.items()} != expected:
        raise ValueError("Unexpected path coverage")
    if len({(r["path"], r["repeat"]) for r in rows}) != 6:
        raise ValueError("Duplicate window")
    totals = {"probes": 36209, "tcp_retries": 2, "above_10ms": 30,
              "qat_responses_both_ends": 572454622, "guest_tx_full": 1,
              "sender_dsack": 2}
    for field in ("lost", "icx_drops", "branch_lan_misses", "hub_tester_misses",
                  "replay", "fragments", "dpdk_failed", "timeouts"):
        totals[field] = 0
    for field, expected_total in totals.items():
        values = [int(r[field]) for r in rows]
        if min(values) < 0 or sum(values) != expected_total:
            raise ValueError(f"Unexpected total for {field}")
    print("Path            Gb/s   retries   mean p99 ms   peak ms")
    for path, samples in groups.items():
        speed = mean(float(r["gbps"]) for r in samples)
        p99 = mean(float(r["p99_ms"]) for r in samples)
        peak = max(float(r["max_ms"]) for r in samples)
        retries = sum(int(r["tcp_retries"]) for r in samples)
        print(f"{path:15} {speed:.2f} {retries:9} {p99:13.2f} {peak:9.2f}")


if __name__ == "__main__":
    with open(sys.argv[1], newline="", encoding="utf-8-sig") as stream:
        check(list(csv.DictReader(stream)))
