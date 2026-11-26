param([switch]$NoDesktopShortcut)

$ErrorActionPreference = 'Stop'
$appName = 'AjMqtt'
$installDir = Join-Path $env:LOCALAPPDATA 'Programs\AjMqtt'
$startMenuDir = Join-Path $env:APPDATA 'Microsoft\Windows\Start Menu\Programs\AjMqtt'
$desktopLink = Join-Path ([Environment]::GetFolderPath('Desktop')) 'AjMqtt.lnk'
$payload = Join-Path $PSScriptRoot 'payload.zip'

if (-not (Test-Path -LiteralPath $payload)) {
    throw "Installer payload is missing: $payload"
}

New-Item -ItemType Directory -Force -Path $installDir, $startMenuDir | Out-Null
Get-ChildItem -LiteralPath $installDir -Force -ErrorAction SilentlyContinue | Remove-Item -Recurse -Force
Expand-Archive -LiteralPath $payload -DestinationPath $installDir -Force

$shell = New-Object -ComObject WScript.Shell
function New-Shortcut([string]$Path, [string]$Target, [string]$Arguments = '') {
    $shortcut = $shell.CreateShortcut($Path)
    $shortcut.TargetPath = $Target
    $shortcut.Arguments = $Arguments
    $shortcut.WorkingDirectory = Split-Path -Parent $Target
    $shortcut.IconLocation = "$Target,0"
    $shortcut.Save()
}

$exe = Join-Path $installDir 'AjMqtt.exe'
$uninstallScript = Join-Path $installDir 'uninstall.ps1'
$uninstallBody = @'
$ErrorActionPreference = 'SilentlyContinue'
$installDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$startMenuDir = Join-Path $env:APPDATA 'Microsoft\Windows\Start Menu\Programs\AjMqtt'
$desktopLink = Join-Path ([Environment]::GetFolderPath('Desktop')) 'AjMqtt.lnk'
Remove-Item -LiteralPath $startMenuDir -Recurse -Force
Remove-Item -LiteralPath $desktopLink -Force
Remove-Item -LiteralPath 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\AjMqtt' -Recurse -Force
Start-Process powershell.exe -WindowStyle Hidden -ArgumentList '-NoProfile','-Command',("Start-Sleep -Seconds 2; Remove-Item -LiteralPath '" + $installDir.Replace("'", "''") + "' -Recurse -Force")
'@
Set-Content -LiteralPath $uninstallScript -Value $uninstallBody -Encoding UTF8

New-Shortcut (Join-Path $startMenuDir 'AjMqtt.lnk') $exe
New-Shortcut (Join-Path $startMenuDir '卸载 AjMqtt.lnk') 'powershell.exe' "-NoProfile -ExecutionPolicy Bypass -File `"$uninstallScript`""
if (-not $NoDesktopShortcut) {
    New-Shortcut $desktopLink $exe
}

$uninstallKey = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\AjMqtt'
New-Item -Path $uninstallKey -Force | Out-Null
New-ItemProperty -Path $uninstallKey -Name DisplayName -Value 'AjMqtt' -PropertyType String -Force | Out-Null
New-ItemProperty -Path $uninstallKey -Name DisplayVersion -Value '5.0.0' -PropertyType String -Force | Out-Null
New-ItemProperty -Path $uninstallKey -Name Publisher -Value 'AjMqtt' -PropertyType String -Force | Out-Null
New-ItemProperty -Path $uninstallKey -Name DisplayIcon -Value $exe -PropertyType String -Force | Out-Null
New-ItemProperty -Path $uninstallKey -Name InstallLocation -Value $installDir -PropertyType String -Force | Out-Null
New-ItemProperty -Path $uninstallKey -Name UninstallString -Value "powershell.exe -NoProfile -ExecutionPolicy Bypass -File `"$uninstallScript`"" -PropertyType String -Force | Out-Null
New-ItemProperty -Path $uninstallKey -Name NoModify -Value 1 -PropertyType DWord -Force | Out-Null
New-ItemProperty -Path $uninstallKey -Name NoRepair -Value 1 -PropertyType DWord -Force | Out-Null

Start-Process -FilePath $exe

