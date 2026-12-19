"""Rotate locks and workloads. A timeout or failed correctness check stops the run."""
import subprocess

locks = ['TAS', 'TTAS', 'Ticket', 'MCS', 'mutex']
modes = ['high', 'low', 'long', 'over']
print('trial,workload,lock,workers,ops_s,cpu_ms,wall_ms,jain,samples,mean_ns,p99_ns,max_ns,checksum,counts,window_ms,worker_samples,worker_max_ns', flush=True)
for trial in range(5):
    for j in range(4):
        mode = modes[(j + trial) % 4]
        for k in range(5):
            name = locks[(k + trial) % 5]
            row = subprocess.check_output(['./lock_bench', name, mode], text=True, timeout=45)
            print(f'{trial+1},{mode},{name},{row.strip()}', flush=True)
