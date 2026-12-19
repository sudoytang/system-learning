"""Rotate layout order and emit raw samples as CSV."""
import subprocess

print("workers,trial,layout,node_bytes,entries_per_s,mean_wait_ns,wait_samples", flush=True)
for workers in (1, 2, 3, 4, 5, 6, 8, 12):
    for trial in range(6):
        for offset in range(3):
            layout = (trial + offset * (1 if trial < 3 else -1)) % 3
            result = subprocess.check_output(
                [f"./mcs-bench-{layout}", str(workers)], text=True, timeout=15
            )
            print(f"{workers},{trial+1},{'ABC'[layout]},{result.strip()}", flush=True)
