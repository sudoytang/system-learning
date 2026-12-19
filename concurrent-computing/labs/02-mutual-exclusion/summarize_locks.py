"""Report medians across the five rotated trials of each benchmark case."""
import csv
import statistics
import sys

rows = list(csv.DictReader(sys.stdin))
print("| Workload | Lock | Ops/s | Mean µs | P99 µs | Max ms | Jain | CPU ms | CPU cores | Zero trials |")
print("|---|---|---:|---:|---:|---:|---:|---:|---:|---:|")
for mode in ('high', 'low', 'long', 'over'):
    for name in ('TAS', 'TTAS', 'Ticket', 'MCS', 'mutex'):
        group = [r for r in rows if r['workload'] == mode and r['lock'] == name]
        assert sorted(int(r['trial']) for r in group) == [1, 2, 3, 4, 5]
        zero = 0
        for r in group:
            counts = list(map(int, r['counts'].split(':')))
            window_ms = int(r.get('window_ms', 200))
            assert len(counts) == int(r['workers'])
            assert sum(counts)*1000/window_ms == float(r['ops_s'])
            if 'worker_samples' in r:
                assert sum(map(int, r['worker_samples'].split(':'))) == int(r['samples'])
                assert max(map(int, r['worker_max_ns'].split(':'))) == int(r['max_ns'])
            zero += min(counts) == 0
        def med(field):
            return statistics.median(float(r[field]) for r in group)
        cores = statistics.median(float(r['cpu_ms']) / float(r['wall_ms']) for r in group)
        print(f"| {mode} | {name} | {med('ops_s'):,.1f} | {med('mean_ns')/1000:.3f} | "
              f"{med('p99_ns')/1000:.3f} | {med('max_ns')/1e6:.2f} | {med('jain'):.4f} | "
              f"{med('cpu_ms'):.1f} | {cores:.2f} | {zero}/5 |")
