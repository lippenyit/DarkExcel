Add-Type @"
using System;
using System.Runtime.InteropServices;
public static class TestWindow {
 [DllImport("user32")] public static extern bool SetWindowPos(IntPtr w,IntPtr after,int x,int y,int width,int height,int flags);
 [DllImport("user32")] public static extern IntPtr WindowFromPoint(long pt);
 [DllImport("user32")] public static extern IntPtr GetDC(IntPtr w);
 [DllImport("user32")] public static extern int ReleaseDC(IntPtr w, IntPtr dc);
 [DllImport("gdi32")] public static extern uint GetPixel(IntPtr dc,int x,int y);
 [DllImport("user32")] public static extern IntPtr FindWindowEx(IntPtr root,IntPtr child,string name,IntPtr text);
 [DllImport("user32")] public static extern bool PostMessage(IntPtr w,uint msg,int wp,int lp);
}
"@
$hw=[intptr]$xl.Hwnd
$desk=[TestWindow]::FindWindowEx($hw,0,'XLDESK',0)
$grid=[TestWindow]::FindWindowEx($desk,0,'EXCEL7',0)
function Read-TestPixels {
    $rect=[int[]]::new(4)
    [void][Probe]::GetWindowRect($grid,$rect)
    $x=$rect[0]
    $y=$rect[1]
    $win=[TestWindow]::WindowFromPoint((([long]($y+120) -shl 32) + $x+90))
    if($win -ne $grid){throw "Hit test failed or obscured ($win instead of $grid)"}
    $dc=[TestWindow]::GetDC(0)
    try{
        $a=@(15,85,150,230,340,440,550,660,770) | ForEach-Object {'{0:X6}' -f [TestWindow]::GetPixel($dc,($x+$_),($y+80))}
        foreach($dy in @(-8,4,($rect[3]-$y-8),($rect[3]-$y+8))){$a+='{0:X6}' -f [TestWindow]::GetPixel($dc,($x+100),($y+$dy))}
        $a -join ' '
    }finally{ [void][TestWindow]::ReleaseDC(0,$dc) }
}
[void][TestWindow]::SetWindowPos($hw,-1,0,0,0,0,19)
[void][TestWindow]::SetWindowPos($hw,-2,0,0,0,0,19)
Start-Sleep -Milliseconds 250
if($Mode -eq 'Preview'){ . "$PSScriptRoot\Preview.ps1"; return }
$raw=Read-TestPixels
"original $raw"
$book.Saved=$true # disposable, unsaved fixture only
$p=Start-Process "$root\dist\DarkExcel.exe" -WorkingDirectory $root -ArgumentList "--bench $excelId $Seconds" -WindowStyle Hidden -PassThru
Start-Sleep -Milliseconds 1200
$dark=Read-TestPixels
"dark $dark saved=$($book.Saved)"
if($dark -ne ($raw.Replace('FFFFFF 000000 D4D4D4 00FFFF CEEFC6 CEC7FF FF0000 FFFFFF','242120 E0DCDA 3E3B3A 005566 324B20 332D59 FFAA82 242120')) -or $raw -eq $dark -or !$book.Saved){throw 'Palette / chrome / Saved mismatch'}
if($Mode -eq 'Run'){
    $xl.Left=120
    $xl.Top=150
    Start-Sleep -Milliseconds 200
    "move $(Read-TestPixels)"
    $xl.Width=970
    $xl.Height=645
    Start-Sleep -Milliseconds 500
    "resize $(Read-TestPixels)"
    $sheet.Range("H5").Select()
    Start-Sleep -Milliseconds 150
    [void][TestWindow]::PostMessage($grid,0x102,55,1)
    Start-Sleep -Milliseconds 200
    [void][TestWindow]::PostMessage($grid,0x100,13,0x1c0001)
    [void][TestWindow]::PostMessage($grid,0x101,13,0x1c0001)
    Start-Sleep -Milliseconds 300
    "entry=$($sheet.Range('H5').Value2) selected=$($xl.Selection.Address())"
    if($sheet.Range('H5').Value2 -ne 7){throw 'Input not received'}
    $xl.CommandBars.ExecuteMso('Undo')
    Start-Sleep -Milliseconds 150
    if($null -ne $sheet.Range('H5').Value2){throw 'Undo failed'}
    $xl.CommandBars.ExecuteMso('Redo')
    Start-Sleep -Milliseconds 150
    if($sheet.Range('H5').Value2 -ne 7){throw 'Redo failed'}
    'Undo and Redo passed'
    $win=$xl.ActiveWindow
    $t0=[Diagnostics.Stopwatch]::GetTimestamp()*1000.0/[Diagnostics.Stopwatch]::Frequency
    $sw=[Diagnostics.Stopwatch]::StartNew()
    $i=0
    while($sw.ElapsedMilliseconds -lt 3200) {
        $win.ScrollRow=1+($i%180)
        $i++
        # Excel drives the update rate.
    }
    $t1=[Diagnostics.Stopwatch]::GetTimestamp()*1000.0/[Diagnostics.Stopwatch]::Frequency
    "scroll changes=$i"
    $win.ScrollRow=1
    $xl.WindowState=-4137
    Start-Sleep -Milliseconds 800
    "maximized $(Read-TestPixels)"
    $xl.WindowState=-4143
    Start-Sleep -Milliseconds 600
    "restored $(Read-TestPixels)"
    $second=$book.Windows.Item(1).NewWindow()
    Start-Sleep -Milliseconds 700
    "windows=$($book.Windows.Count)"
    $second.Close($false)
    Start-Sleep -Milliseconds 500
    $sheet.Range("A1").Select()
    $xl.Width=800
    $xl.Height=570
    Start-Sleep -Milliseconds 550
}
if(!$p.WaitForExit(15000)){throw 'Watchdog timeout'}
"exit=$($p.ExitCode) after $(Read-TestPixels)"
if($p.ExitCode -or (Read-TestPixels).Substring(0,62) -ne $raw.Substring(0,62)){throw 'Exit / restoration failed'}
if($Mode -eq 'Run'){
    $times=@(Get-Content "$root\build\bench.log" | Where-Object {$_ -like 'frame *'} | ForEach-Object {
        $parts=$_.Split(' ')
        if([double]$parts[1] -gt $t0 -and [double]$parts[1] -lt $t1){[double]$parts[3]}
    } | Sort-Object)
    'scroll frames={0} rate={1:N2} fps callback-to-Present p50={2} p95={3} ms' -f $times.Count,($times.Count*1000/($t1-$t0)),$times[[int]($times.Count*0.50)],$times[[int]($times.Count*0.95)]
}
