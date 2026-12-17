Add-Type @"
using System;
using System.Runtime.InteropServices;
using System.Text;
public static class Probe {
  [DllImport("user32")] public static extern IntPtr SetThreadDpiAwarenessContext(IntPtr v);
  [DllImport("user32")] public static extern IntPtr GetWindow(IntPtr w,int n);
  [DllImport("user32")] public static extern bool IsWindowVisible(IntPtr w);
  [DllImport("user32")] public static extern bool IsIconic(IntPtr w);
  [DllImport("user32")] public static extern int GetClassName(IntPtr w,StringBuilder b,int n);
  [DllImport("user32")] public static extern bool GetWindowRect(IntPtr w,[Out]int[] r);
  [DllImport("user32")] public static extern int GetWindowThreadProcessId(IntPtr w,out int pid);
  [DllImport("user32")] public static extern int GetDpiForWindow(IntPtr w);
  [DllImport("dwmapi")] public static extern int DwmGetWindowAttribute(IntPtr w,int a,[Out]int[] r,int n);
  public static void Walk(IntPtr w,int level) {
    for(;w!=IntPtr.Zero;w=GetWindow(w,2)){
      var b=new StringBuilder(128);GetClassName(w,b,128);
      if(!IsWindowVisible(w) || (level==0 && b.ToString()!="XLMAIN"))continue;
      int pid; GetWindowThreadProcessId(w,out pid);
      var r=new int[4];GetWindowRect(w,r);
      Console.WriteLine(new string(' ',level*2)+b+" "+w+" "+String.Join(",",r));
      if(level==0) { DwmGetWindowAttribute(w,9,r,16);Console.WriteLine("pid="+pid+" dpi="+GetDpiForWindow(w)+" iconic="+IsIconic(w)+" dwm="+String.Join(",",r)); }
      if(level<5 && (level==0 || b.ToString()=="XLDESK" || b.ToString()=="EXCEL7"))Walk(GetWindow(w,5),level+1);
    }
  }
  [DllImport("user32")] public static extern IntPtr GetTopWindow(IntPtr w);
}
"@
$old=[Probe]::SetThreadDpiAwarenessContext(-4)
try { [Probe]::Walk([Probe]::GetTopWindow(0),0) } finally { [void][Probe]::SetThreadDpiAwarenessContext($old) }
