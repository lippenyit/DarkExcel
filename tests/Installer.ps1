# Tests a fresh per-user installation. Never replace an existing copy.
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$msi=Join-Path $root 'release\DarkExcel-Setup-x64.msi'
$folder="$env:LOCALAPPDATA\Programs\DarkExcel"
$app="$folder\DarkExcel.exe"
$menu=Join-Path ([Environment]::GetFolderPath('Programs')) 'DarkExcel.lnk'
$startup=Join-Path ([Environment]::GetFolderPath('Startup')) 'DarkExcel.lnk'
$reg='HKCU:\Software\DarkExcel'
foreach($path in @($folder,$menu,$startup,$reg)){
    if(Test-Path -LiteralPath $path){throw "Existing DarkExcel data found at $path"}
}
if(Get-Process DarkExcel -ErrorAction SilentlyContinue){throw 'Quit DarkExcel first'}
function Invoke-DarkExcelMsi([string]$action){
    $log=Join-Path $root "build\msi-$action.log"
    $process=Start-Process msiexec.exe -ArgumentList "/$action ""$msi"" /qn /norestart /L*v ""$log""" -WindowStyle Hidden -Wait -PassThru
    if($process.ExitCode -ne 0){throw "MSI returned $($process.ExitCode). See $log"}
}
Invoke-DarkExcelMsi i
try {
    if((Get-FileHash $app).Hash -ne (Get-FileHash "$root\dist\DarkExcel.exe").Hash){throw 'Payload mismatch'}
    $shell=New-Object -ComObject WScript.Shell
    if($shell.CreateShortcut($menu).TargetPath -ne $app){throw 'Start menu shortcut target mismatch'}
    if(Test-Path $startup){throw 'Startup must be opt-in'}
    if(!(Test-Path $reg)){throw 'Missing per-user installation record'}
    'Installed payload, Start menu shortcut and startup defaults verified'
} finally {
    Invoke-DarkExcelMsi x
}
foreach($path in @($folder,$menu,$startup,$reg)){
    if(Test-Path -LiteralPath $path){throw "Unexpected file or key after uninstall at $path"}
}
'Uninstall verified'
