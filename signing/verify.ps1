param(
    [Parameter(Mandatory)][string]$Folder,
    [switch]$Signed
)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$msi=Join-Path $Folder 'DarkExcel-Setup-x64.msi'
$zip=Join-Path $Folder 'DarkExcel-win-x64.zip'
$work=Join-Path $root "build\verify-$([guid]::NewGuid())"
$null=New-Item -ItemType Directory -Path $work
$xml="$work\installer.wxs"
& "$root\build\tools\wix.exe" msi decompile $msi -x "$work\payload" -o $xml
if($LASTEXITCODE){throw 'MSI extraction failed'}
$package=([xml](Get-Content $xml -Raw)).Wix.Package
$version=$package.Version
if($package.Name -cne 'DarkExcel' -or $package.Manufacturer -cne 'lippenyit' -or $version -notmatch '^\d+\.\d+\.\d+$'){
    throw 'Unexpected installer metadata'
}
if($env:GITHUB_REF_TYPE -eq 'tag' -and $env:GITHUB_REF_NAME -cne "v$version"){throw 'Version and tag differ'}
$files=@(Get-ChildItem "$work\payload\File" -File)
if($files.Count -ne 2){throw 'Unexpected MSI payload'}
Copy-Item "$work\payload\File\DarkExcelExe" "$work\DarkExcel.exe"
Expand-Archive -LiteralPath $zip -DestinationPath "$work\portable"
foreach($license in "$work\payload\File\License","$work\portable\LICENSE"){
    if((Get-FileHash $license).Hash -ne (Get-FileHash "$root\LICENSE").Hash){throw 'License missing or modified'}
}
$executables=@("$work\DarkExcel.exe","$work\portable\DarkExcel.exe")
foreach($path in $executables){
    $v=(Get-Item $path).VersionInfo
    if($v.ProductName -cne 'DarkExcel' -or $v.OriginalFilename -cne 'DarkExcel.exe' -or
       $v.CompanyName -cne 'lippenyit' -or $v.ProductVersion -cne $version -or $v.FileVersion -cne $version){
        throw "Unexpected metadata for $path"
    }
    if(!$Signed -and (Get-FileHash $path).Hash -ne (Get-FileHash "$root\dist\DarkExcel.exe").Hash){
        throw "Mismatched unsigned payload at $path"
    }
}
foreach($path in ($executables + $msi)){
    $sig=Get-AuthenticodeSignature $path
    if($Signed){
        if($sig.Status -ne 'Valid' -or !$sig.TimeStamperCertificate -or
           $sig.SignerCertificate.GetNameInfo('SimpleName',$false) -cne 'SignPath Foundation'){
            throw "Unexpected publisher, invalid signature or missing timestamp at $path"
        }
    }elseif($sig.Status -ne 'NotSigned'){throw "Expected an unsigned input at $path"}
}
if($Signed){
    Get-FileHash -Algorithm SHA256 $msi,$zip | ForEach-Object {
        '{0}  {1}' -f $_.Hash.ToLowerInvariant(),(Split-Path $_.Path -Leaf)
    } | Set-Content -Encoding ascii (Join-Path $Folder 'SHA256SUMS.txt')
}
if($env:GITHUB_OUTPUT){"version=$version" >> $env:GITHUB_OUTPUT}
"Verified DarkExcel $version MSI and portable ZIP. Signed = $Signed"
