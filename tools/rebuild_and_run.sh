#!/bin/bash
# Copy sources into Ubuntu, rebuild, run all scenarios and copy transcripts back.
W="/mnt/c/Users/ASUS/Claude Code/Major assignment completion/OSProject"
mkdir -p ~/OSProject
cp "$W/src/"* ~/OSProject/
cd ~/OSProject && make clean >/dev/null && make 2>&1 | tee "$W/outputs_build.txt"
sed 's/\r$//' "$W/tools/run_scenarios.sh" > /tmp/run.sh
bash /tmp/run.sh | tail -1
rm -rf "$W/outputs"; mkdir -p "$W/outputs"
cp ~/OSProject/out/*.txt "$W/outputs/"
# extra evidence: directory tree and log after the runs
{ echo '$ ls -l'; ls -l; echo; echo '$ ls -l StudentRecords backup reports'; ls -l StudentRecords backup reports; } > "$W/outputs/30_files_after_runs.txt"
uname -a > "$W/outputs/env_uname.txt"; whoami >> "$W/outputs/env_uname.txt"; hostname >> "$W/outputs/env_uname.txt"
