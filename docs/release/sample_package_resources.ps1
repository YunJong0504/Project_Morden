param(
    [Parameter(Mandatory=$true)][string]$ExpectedExecutable,
    [Parameter(Mandatory=$true)][string]$SampleFile
)
$previousProcess = Get-Process Project_Morden -ErrorAction SilentlyContinue |
    Where-Object { $_.Path -eq $ExpectedExecutable } | Select-Object -First 1
if (-not $previousProcess) { throw "Packaged child process missing: $ExpectedExecutable" }
$gameProcessId = $previousProcess.Id
$previousCpu = $previousProcess.TotalProcessorTime.TotalSeconds
$previousAt = Get-Date
while ($current = Get-Process -Id $gameProcessId -ErrorAction SilentlyContinue) {
    $now = Get-Date
    $elapsed = ($now - $previousAt).TotalSeconds
    $cpu = if ($elapsed -gt 0.1) {
        [math]::Round(100 * ($current.TotalProcessorTime.TotalSeconds - $previousCpu) / $elapsed / [Environment]::ProcessorCount, 2)
    } else { 0 }
    $previousAt = $now
    $previousCpu = $current.TotalProcessorTime.TotalSeconds
    $filter = "Name LIKE 'pid_${gameProcessId}_%'"
    $gpuEngines = Get-CimInstance Win32_PerfFormattedData_GPUPerformanceCounters_GPUEngine -Filter $filter -ErrorAction SilentlyContinue
    $gpuMem = Get-CimInstance Win32_PerfFormattedData_GPUPerformanceCounters_GPUProcessMemory -Filter $filter -ErrorAction SilentlyContinue
    $gpu3d = ($gpuEngines | Where-Object { $_.Name -match '_engtype_3D$' } | Measure-Object UtilizationPercentage -Maximum).Maximum
    $dedicated = ($gpuMem | Measure-Object DedicatedUsage -Sum).Sum
    $shared = ($gpuMem | Measure-Object SharedUsage -Sum).Sum
    [pscustomobject]@{
        time = $now.ToString('o')
        process_id = $gameProcessId
        cpu_pct = $cpu
        working_set_mib = [math]::Round($current.WorkingSet64 / 1MB, 1)
        private_mib = [math]::Round($current.PrivateMemorySize64 / 1MB, 1)
        gpu_3d_max_pct = $gpu3d
        gpu_dedicated_mib = [math]::Round($dedicated / 1MB, 1)
        gpu_shared_mib = [math]::Round($shared / 1MB, 1)
        gpu_engine_count = @($gpuEngines).Count
        gpu_memory_instances = @($gpuMem).Count
    } | Export-Csv -LiteralPath $SampleFile -NoTypeInformation -Append
    Start-Sleep -Seconds 5
}
