$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
if(Get-Process DarkExcel -ErrorAction SilentlyContinue){throw 'Close the existing DarkExcel before testing'}
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System;
using System.Runtime.InteropServices;
public static class PanelTest {
 [DllImport("user32")] public static extern IntPtr FindWindow(string className,string title);
 [DllImport("user32")] public static extern bool PostMessage(IntPtr w,uint msg,int wp,int lp);
 [DllImport("user32")] public static extern bool PrintWindow(IntPtr w,IntPtr dc,int flags);
 [DllImport("user32")] public static extern bool GetWindowRect(IntPtr w,[Out]int[] r);
 [DllImport("user32")] public static extern int GetDpiForWindow(IntPtr w);
 [DllImport("user32")] public static extern int GetWindowThreadProcessId(IntPtr w,out int pid);
}
"@
$app=Start-Process "$root\dist\DarkExcel.exe" -WindowStyle Hidden -PassThru
try{
    Start-Sleep -Milliseconds 950
    $panel=[PanelTest]::FindWindow('DarkExcel.Panel','DarkExcel')
    $owner=0
    [void][PanelTest]::GetWindowThreadProcessId($panel,[ref]$owner)
    if($owner -ne $app.Id){throw 'No panel'}
    $r=[int[]]::new(4)
    [void][PanelTest]::GetWindowRect($panel,$r)
    $img=[Drawing.Bitmap]::new(($r[2]-$r[0]),($r[3]-$r[1]))
    $g=[Drawing.Graphics]::FromImage($img)
    $dc=$g.GetHdc()
    [void][PanelTest]::PrintWindow($panel,$dc,2)
    $g.ReleaseHdc($dc)
    $img.Save("$root\build\panel.png")
    $g.Dispose();$img.Dispose()
    foreach($key in @(1,1,2)){
        [void][PanelTest]::PostMessage($panel,0x312,$key,0)
        Start-Sleep -Milliseconds 240
        if(!$app.Responding){throw 'Panel stopped responding'}
    }
    $scale=[PanelTest]::GetDpiForWindow($panel)/96
    $point=([int](528*$scale) -shl 16)+[int](143*$scale)
    [void][PanelTest]::PostMessage($panel,0x201,1,$point)
    if(!$app.WaitForExit(4800) -or $app.ExitCode){throw 'Exit failed'}
    'Panel smoke passed'
}finally{
    if(!$app.HasExited){$app.Kill()}
}
