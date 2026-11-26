param(
    [string]$QtDir = 'E:\win10SoftWare\Qt\Qt5.12.8\5.12.8\mingw73_64',
    [string]$MingwDir = 'E:\win10SoftWare\Qt\Qt5.12.8\Tools\mingw730_64',
    [switch]$SkipBuild
)

$ErrorActionPreference = 'Stop'
$projectDir = Split-Path -Parent $PSScriptRoot
$releaseDir = [System.IO.Path]::GetFullPath((Join-Path $projectDir '..\..\bin\Release'))
$distDir = Join-Path $projectDir 'dist'
$workDir = Join-Path $distDir '_installer_work'
$payloadDir = Join-Path $workDir 'payload'
$output = Join-Path $distDir 'AjMqtt-5.0.0-Windows-x64-Setup.exe'
$zipOutput = Join-Path $distDir 'AjMqtt-5.0.0-Windows-x64-Installer.zip'
$env:PATH = "$MingwDir\bin;$QtDir\bin;$env:PATH"

if (-not $SkipBuild) {
    Push-Location $projectDir
    try {
        & "$QtDir\bin\qmake.exe" AjMqtt.pro -spec win32-g++ 'CONFIG+=release'
        if ($LASTEXITCODE -ne 0) { throw 'qmake failed' }
        & "$MingwDir\bin\mingw32-make.exe" -j4
        if ($LASTEXITCODE -ne 0) { throw 'build failed' }
    } finally {
        Pop-Location
    }
}

if (-not (Test-Path (Join-Path $releaseDir 'AjMqtt.exe'))) {
    throw "Release executable not found: $releaseDir\AjMqtt.exe"
}

Remove-Item -LiteralPath $workDir -Recurse -Force -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force -Path $payloadDir | Out-Null
Copy-Item -LiteralPath (Join-Path $releaseDir 'AjMqtt.exe') -Destination $payloadDir
Copy-Item -LiteralPath (Join-Path $projectDir 'themes') -Destination $payloadDir -Recurse
& "$QtDir\bin\windeployqt.exe" --release --compiler-runtime --no-translations (Join-Path $payloadDir 'AjMqtt.exe')
if ($LASTEXITCODE -ne 0) { throw 'windeployqt failed' }

# Qt MQTT is locally built and is not always detected by older windeployqt versions.
$mqttDll = Join-Path $QtDir 'bin\Qt5Mqtt.dll'
if (Test-Path -LiteralPath $mqttDll) {
    Copy-Item -LiteralPath $mqttDll -Destination $payloadDir -Force
}

Compress-Archive -Path (Join-Path $payloadDir '*') -DestinationPath (Join-Path $workDir 'payload.zip') -CompressionLevel Optimal
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'install.ps1'), (Join-Path $PSScriptRoot 'install.cmd') -Destination $workDir

$sedPath = Join-Path $workDir 'AjMqtt.sed'
$sed = @"
[Version]
Class=IEXPRESS
SEDVersion=3
[Options]
PackagePurpose=InstallApp
ShowInstallProgramWindow=1
HideExtractAnimation=0
UseLongFileName=1
InsideCompressed=0
CAB_FixedSize=0
CAB_ResvCodeSigning=0
RebootMode=N
InstallPrompt=%InstallPrompt%
DisplayLicense=%DisplayLicense%
FinishMessage=%FinishMessage%
TargetName=%TargetName%
FriendlyName=%FriendlyName%
AppLaunched=%AppLaunched%
PostInstallCmd=%PostInstallCmd%
AdminQuietInstCmd=%AdminQuietInstCmd%
UserQuietInstCmd=%UserQuietInstCmd%
SourceFiles=SourceFiles
[Strings]
InstallPrompt=
DisplayLicense=
FinishMessage="AjMqtt installation completed."
TargetName="$output"
FriendlyName="AjMqtt 5.0.0 Setup"
AppLaunched="install.cmd"
PostInstallCmd=<None>
AdminQuietInstCmd=
UserQuietInstCmd="install.cmd"
FILE0="payload.zip"
FILE1="install.ps1"
FILE2="install.cmd"
[SourceFiles]
SourceFiles0=$workDir\
[SourceFiles0]
%FILE0%=
%FILE1%=
%FILE2%=
"@
Set-Content -LiteralPath $sedPath -Value $sed -Encoding Default
Remove-Item -LiteralPath $output -Force -ErrorAction SilentlyContinue
Get-ChildItem -LiteralPath $distDir -Filter '~AjMqtt-5.0.0-Windows-x64-Setup.*' -ErrorAction SilentlyContinue | Remove-Item -Force
$iexpress = Start-Process -FilePath "$env:SystemRoot\System32\iexpress.exe" -ArgumentList '/N','/Q',("`"$sedPath`"") -Wait -PassThru
if ($iexpress.ExitCode -ne 0 -or -not (Test-Path -LiteralPath $output)) {
    Remove-Item -LiteralPath $zipOutput -Force -ErrorAction SilentlyContinue
    Compress-Archive -LiteralPath (Join-Path $workDir 'payload.zip'), (Join-Path $workDir 'install.ps1'), (Join-Path $workDir 'install.cmd') -DestinationPath $zipOutput -CompressionLevel NoCompression
    $zipHash = Get-FileHash -Algorithm SHA256 -LiteralPath $zipOutput
    Write-Warning 'IExpress is unavailable; created the ZIP installer instead. Extract it, then run install.cmd.'
    Write-Host "Created: $zipOutput"
    Write-Host "Size: $((Get-Item -LiteralPath $zipOutput).Length) bytes"
    Write-Host "SHA256: $($zipHash.Hash)"
    exit 0
}

$hash = Get-FileHash -Algorithm SHA256 -LiteralPath $output
Write-Host "Created: $output"
Write-Host "Size: $((Get-Item -LiteralPath $output).Length) bytes"
Write-Host "SHA256: $($hash.Hash)"
