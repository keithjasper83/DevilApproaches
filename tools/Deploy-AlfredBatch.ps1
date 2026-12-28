param(
    [string]$SshTarget = 'alfred',
    [ValidateSet('Preflight', 'Plan', 'Smoke', 'Run', 'Status')][string]$Mode = 'Preflight',
    [ValidateRange(1, 20)][int]$Limit,
    [switch]$GpuLeaseConfirmed
)
$ErrorActionPreference = 'Stop'
if ($SshTarget -notmatch '^(?:[a-zA-Z0-9_.-]+@)?[a-zA-Z0-9][a-zA-Z0-9_.-]*$') { throw 'Use an SSH alias, hostname, or user@hostname.' }
if ($PSBoundParameters.ContainsKey('Limit') -and $Mode -ne 'Run') { throw '-Limit applies only to Run.' }
if ($Mode -in @('Smoke', 'Run') -and -not $GpuLeaseConfirmed) { throw 'Obtain exclusive GPU time from Friday before starting, then add -GpuLeaseConfirmed.' }
$opts = @('-o', 'BatchMode=yes', '-o', 'ConnectTimeout=10', '-o', 'StrictHostKeyChecking=yes')
function Invoke-Remote([string]$Command) {
    & ssh @opts $SshTarget $Command
    if ($LASTEXITCODE -ne 0) { throw "SSH command failed ($LASTEXITCODE)" }
}
$dir = 'cd "$HOME/devil-approaches-batch" && '
if ($Mode -eq 'Status') {
    Invoke-Remote ($dir + 'if [ -f batch.log ]; then tail -n 30 batch.log; fi; if [ -f outputs/ledger.json ]; then python3 -c ''import json; from collections import Counter; print(Counter(x["state"] for x in json.load(open("outputs/ledger.json")).values()))''; fi')
    return
}
if ($Mode -eq 'Plan') {
    Invoke-Remote ($dir + 'python3 alfred_batch.py plan')
    return
}
if ($Mode -eq 'Preflight') {
    Invoke-Remote 'mkdir -p "$HOME/devil-approaches-batch"'
    foreach ($file in @('alfred_generate_assets.py', 'alfred_batch.py')) {
        & scp @opts (Join-Path $PSScriptRoot $file) "${SshTarget}:devil-approaches-batch/$file"
        if ($LASTEXITCODE -ne 0) { throw "Failed uploading $file" }
    }
    Invoke-Remote ($dir + 'python3 alfred_batch.py preflight')
    return
}
$limitArg = if ($Mode -eq 'Smoke') { ' --limit 1' } elseif ($Limit) { " --limit $Limit" } else { '' }
# The worker checks its own lock, GPU/node inventory, storage and existing ComfyUI queues.
# Do not start until Friday has granted this project exclusive GPU time.
Invoke-Remote ($dir + 'test -f alfred_batch.py && test -f alfred_generate_assets.py && { nohup python3 -u alfred_batch.py run' + $limitArg + ' >> batch.log 2>&1 < /dev/null & echo "Launched worker PID: $!"; }')
