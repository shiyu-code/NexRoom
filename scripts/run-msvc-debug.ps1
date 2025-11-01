param(
    [switch]$PluginDebug
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$exe = Join-Path $root 'run\msvc\Debug\NexRoom.exe'

if (-not (Test-Path $exe)) {
    Write-Error "未找到可执行文件: $exe。请先构建 MSVC Debug。"
}

if ($PluginDebug) {
    $env:QT_DEBUG_PLUGINS = '1'
    Write-Host '已启用 QT_DEBUG_PLUGINS=1'
}

Write-Host "从统一目录启动: $exe"
& $exe