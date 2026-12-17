Add-Type -AssemblyName System.Drawing
if(Get-Process DarkExcel -ErrorAction SilentlyContinue){throw 'Close the existing DarkExcel before testing'}
if(@(Get-Process Excel).Count -ne 1){throw 'Preview needs an isolated Excel session'}
function Read-Preview([string]$name){
    $r=[int[]]::new(4)
    [void][Probe]::GetWindowRect($grid,$r)
    $img=[Drawing.Bitmap]::new(677,266)
    $g=[Drawing.Graphics]::FromImage($img)
    try{
        foreach($x in @(0,333,676)){
            foreach($y in @(0,135,265)){
                $win=[TestWindow]::WindowFromPoint((([long]($r[1]+$y) -shl 32) + $r[0]+$x))
                if($win -ne $grid){$b=[Text.StringBuilder]::new(120);[void][Probe]::GetClassName($win,$b,120);throw "Fixture obscured $win $b at $x $y"}
            }
        }
        $g.CopyFromScreen($r[0],$r[1],0,0,$img.Size)
        if($name){$img.Save("$root\build\$name.png")}
        $img.GetPixel(88,122).Name
    }finally{$g.Dispose();$img.Dispose()}
}
$raw=Read-Preview ''
$app=Start-Process "$root\dist\DarkExcel.exe" -WindowStyle Hidden -ArgumentList '--tray' -PassThru
try{
    Start-Sleep -Milliseconds 1000
    $panel=[TestWindow]::FindWindowEx(0,0,'DarkExcel.Panel',0)
    $owner=0
    [void][Probe]::GetWindowThreadProcessId($panel,[ref]$owner)
    if($owner -ne $app.Id){throw 'No panel'}
    $dark=Read-Preview 'sample'
    if($raw -eq $dark){throw 'Layer missing'}
    [void][TestWindow]::PostMessage($panel,0x312,2,0)
    Start-Sleep -Milliseconds 450
    if((Read-Preview '') -ne $raw){throw 'Peek failed'}
    Start-Sleep -Milliseconds 5450
    if((Read-Preview '') -ne $dark){throw 'Timed return failed'}
    [void][TestWindow]::PostMessage($panel,0x312,1,0)
    Start-Sleep -Milliseconds 450
    if((Read-Preview '') -ne $raw){throw 'Disable failed'}
    [void][TestWindow]::PostMessage($panel,0x312,1,0)
    Start-Sleep -Milliseconds 700
    if((Read-Preview '') -ne $dark){throw 'Enable failed'}
    $scale=[Probe]::GetDpiForWindow($panel)/96
    $point=([int](528*$scale) -shl 16)+[int](143*$scale)
    [void][TestWindow]::PostMessage($panel,0x201,1,$point)
    if(!$app.WaitForExit(4800) -or $app.ExitCode){throw 'Exit failed'}
    "PASS original=$raw mapped=$dark"
    $app=Start-Process "$root\dist\DarkExcel.exe" -WindowStyle Hidden -ArgumentList '--tray' -PassThru
    Start-Sleep -Milliseconds 1050
    $panel=[TestWindow]::FindWindowEx(0,0,'DarkExcel.Panel',0)
    [void][Probe]::GetWindowThreadProcessId($panel,[ref]$owner)
    if($owner -ne $app.Id){throw 'No panel on restart'}
    [void][TestWindow]::SetWindowPos($panel,0,1240,50,423,609,80)
    [void][TestWindow]::SetWindowPos($hw,-1,0,0,0,0,19)
    [void][TestWindow]::SetWindowPos($hw,-2,0,0,0,0,19)
    $app.Refresh()
    $cpu=$app.TotalProcessorTime
    Start-Sleep -Milliseconds 2000
    $app.Refresh()
    "Idle CPU ms in 2 s = $(($app.TotalProcessorTime-$cpu).TotalMilliseconds)"
    $scale=[Probe]::GetDpiForWindow($panel)/96
    $point=([int](176*$scale) -shl 16)+[int](320*$scale)
    # End our test process during the drag, before the release that commits settings.
    [void][TestWindow]::PostMessage($panel,0x201,1,$point)
    Start-Sleep -Milliseconds 350
    $adjusted=Read-Preview ''
    $app.Kill()
    $app.WaitForExit()
    Start-Sleep -Milliseconds 300
    if((Read-Preview '') -ne $raw){throw 'Crash restoration failed'}
    if($adjusted -eq $dark -or $adjusted -eq $raw){throw 'Live adjustment failed'}
    "PASS changed=$adjusted crash restoration OK"
}finally{if(!$app.HasExited){$app.Kill()}}
