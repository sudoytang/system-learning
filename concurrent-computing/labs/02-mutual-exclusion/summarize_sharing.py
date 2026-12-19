"""Summarize paired false-sharing trials from CSV on stdin."""
import csv
from statistics import median
import sys

trials = {}
for row in csv.DictReader(sys.stdin):
    key = int(row["workers"]), int(row["trial"]), row["variant"]
    trials[key] = int(row["elapsed_ns"]) / int(row["iterations_per_worker"])

print("| Workers | A | B | C | D | A/B | C/D | A−B | C−D | A/B > C/D trials |")
print("|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|")
for n in range(1, 7):
    data = [[trials[n, i, v] for v in "ABCD"] for i in range(1, 9)]
    wins = sum(a / b > c / d for a, b, c, d in data)
    a, b, c, d = map(median, zip(*data))
    print(f"| {n} | {a:.3f} | {b:.3f} | {c:.3f} | {d:.3f} | "
          f"{a/b:.2f} | {c/d:.2f} | {a-b:.2f} | {c-d:.2f} | {wins}/8 |")
