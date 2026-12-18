# Run from PowerShell 7 on Windows after building the application.
$ErrorActionPreference='Stop'
Push-Location $PSScriptRoot
try {
    $exe='dist\DarkExcel.exe'
    if(!(Test-Path $exe)){throw 'Build DarkExcel with build.cmd first.'}
    $bytes=[IO.File]::ReadAllBytes((Resolve-Path $exe))
    foreach($encoding in @([Text.Encoding]::ASCII,[Text.Encoding]::Unicode)){
        if($encoding.GetString($bytes) -match '(?i)[a-z]:\\users\\'){throw 'Local source path in EXE. Check WINRT_NO_SOURCE_LOCATION.'}
    }
    $wix='build\tools\wix.exe'
    if(!(Test-Path $wix)){
        dotnet tool install wix --version 5.0.2 --tool-path build\tools
        if($LASTEXITCODE){throw 'WiX installation failed'}
    }
    New-Item -ItemType Directory -Force release | Out-Null
    $msi='release\DarkExcel-Setup-x64.msi'
    & $wix build installer\DarkExcel.wxs -arch x64 -intermediateFolder build\wix -pdbtype none -o $msi
    if($LASTEXITCODE){throw 'MSI build failed'}
    $zip='release\DarkExcel-win-x64.zip'
    Compress-Archive -LiteralPath $exe,LICENSE,README.md,docs -DestinationPath $zip -Force
    Get-FileHash -Algorithm SHA256 $msi,$zip | ForEach-Object {
        '{0}  {1}' -f $_.Hash.ToLowerInvariant(),(Split-Path $_.Path -Leaf)
    } | Set-Content -Encoding ascii release\SHA256SUMS.txt
    Get-Content release\SHA256SUMS.txt
} finally {
    Pop-Location
}
