#pragma once
#include <windowsx.h>
#include <shlobj.h>
#include <string>
namespace panel {
constexpr wchar_t panelClass[]=L"DarkExcel.Panel";
constexpr wchar_t startupKey[]=L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
constexpr UINT trayEvent=WM_APP+10;
const UINT created=RegisterWindowMessageW(L"TaskbarCreated");
constexpr Settings defaults[]={{},{-12,-26,95,85},{4,17,110,115}};
Settings profiles[3]={defaults[0],defaults[1],defaults[2]};
constexpr int Settings::* fields[]={&Settings::background,&Settings::text,&Settings::contrast,&Settings::saturation};
constexpr int lo[]={-22,-55,75,0},hi[]={30,25,125,155};
constexpr const wchar_t* labels[]={L"Background brightness",L"Text brightness",L"Contrast",L"Saturation"};
constexpr const wchar_t* names[]={L"Default",L"Evening",L"Vivid"};
constexpr const wchar_t* keys[]={L"Background",L"Text",L"Contrast",L"Saturation"};
std::wstring ini, startupLink;
bool legacyRun=false;
int selected=0,drag=-1,focus=-1;
bool start=false,hotkey=false,peekKey=false,preview=false,saved=true;
NOTIFYICONDATAW nid{sizeof(nid)};
HICON icons[2]{};
HWND window{};
constexpr COLORREF bg=RGB(25,27,32),fg=RGB(224,228,235),muted=RGB(160,170,184),
    accent=RGB(118,222,179),tile=RGB(42,46,54),tint=RGB(27,65,56);
int px(int n){return MulDiv(n,GetDpiForWindow(window),96);}
void refresh(){InvalidateRect(window,nullptr,FALSE);}
void publish(){
    {std::lock_guard lock(settingsMutex);current=profiles[selected];}
    ++revision;SetEvent(wake->event.get());refresh();
}
void load(){
    PWSTR local=nullptr;
    if(SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&local))){
        ini=std::wstring(local)+L"\\DarkExcel";
        CoTaskMemFree(local);
        CreateDirectoryW(ini.c_str(),nullptr);
        ini+=L"\\profiles.ini";
        selected=std::min(2u,GetPrivateProfileIntW(L"DarkExcel",L"Profile",0,ini.c_str()));
        for(int p=0;p<3;p++)for(int j=0;j<4;j++){
            auto& v=profiles[p].*fields[j];
            v=std::clamp(int(GetPrivateProfileIntW(std::to_wstring(p).c_str(),keys[j],v,ini.c_str())),lo[j],hi[j]);
        }
    }
    wchar_t cmd[2048]{};
    DWORD len=sizeof(cmd);
    legacyRun=RegGetValueW(HKEY_CURRENT_USER,startupKey,L"DarkExcel",RRF_RT_REG_SZ,nullptr,cmd,&len)==ERROR_SUCCESS;
    PWSTR folder=nullptr;
    if(SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Startup,0,nullptr,&folder))){
        startupLink=std::wstring(folder)+L"\\DarkExcel.lnk";
        CoTaskMemFree(folder);
    }
    start=legacyRun || (!startupLink.empty() && GetFileAttributesW(startupLink.c_str())!=INVALID_FILE_ATTRIBUTES);
    current=profiles[selected];
}
void save(){
    saved=!ini.empty() && WritePrivateProfileStringW(L"DarkExcel",L"Profile",std::to_wstring(selected).c_str(),ini.c_str());
    for(int j=0;j<4 && saved;j++)
        saved=WritePrivateProfileStringW(std::to_wstring(selected).c_str(),keys[j],
            std::to_wstring(profiles[selected].*fields[j]).c_str(),ini.c_str())!=FALSE;
    refresh();
}
void autorun(){
    if(start){
        if(legacyRun && RegDeleteKeyValueW(HKEY_CURRENT_USER,startupKey,L"DarkExcel")!=ERROR_SUCCESS)return;
        legacyRun=false;
        if(!startupLink.empty() && !DeleteFileW(startupLink.c_str()) && GetLastError()!=ERROR_FILE_NOT_FOUND)return;
        start=false;
    }else{
        wchar_t path[2048]{};
        if(startupLink.empty() || !GetModuleFileNameW(nullptr,path,2048))return;
        try{
            com_ptr<IShellLinkW> link;
            check_hresult(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(link.put())));
            check_hresult(link->SetPath(path));
            check_hresult(link->SetArguments(L"--tray"));
            check_hresult(link->SetDescription(L"Start DarkExcel in the system tray"));
            check_hresult(link.as<IPersistFile>()->Save(startupLink.c_str(),TRUE));
            start=true;
        }catch(const hresult_error&){return;}
    }
    refresh();
}
HICON makeIcon(bool on){
    // Premultiplied BGRA, transparent corners, three-by-three worksheet.
    BITMAPINFO info{};
    info.bmiHeader={sizeof(BITMAPINFOHEADER),32,-32,1,32,BI_RGB};
    DWORD* pixels=nullptr;
    auto color=CreateDIBSection(nullptr,&info,DIB_RGB_COLORS,(void**)&pixels,nullptr,0);
    if(!color)return nullptr;
    for(int y=0;y<32;y++)for(int x=0;x<32;x++){
        int dx=std::max(0,abs(2*x-31)-19),dy=std::max(0,abs(2*y-31)-19);
        bool cell=x>=5&&x<27&&y>=6&&y<26&&(x-5)%8<6&&(y-6)%7<5;
        pixels[y*32+x]=dx*dx+dy*dy>140?0:cell?(on?0xff76deb3:0xff999999):0xff1a2731;
    }
    BYTE mask[128]{};
    auto mono=CreateBitmap(32,32,1,1,mask);
    ICONINFO ii{TRUE,0,0,mono,color};
    HICON icon=CreateIconIndirect(&ii);
    DeleteObject(mono);DeleteObject(color);
    return icon;
}
void tray(DWORD cmd){
    nid.hWnd=window;nid.uID=1;nid.uFlags=NIF_ICON|NIF_TIP|NIF_MESSAGE;
    nid.uCallbackMessage=trayEvent;
    nid.hIcon=icons[enabled?1:0];
    wcscpy_s(nid.szTip,enabled?L"DarkExcel  •  Enabled":L"DarkExcel  •  Original colors");
    Shell_NotifyIconW(cmd,&nid);
}
void toggle(bool peek=false){
    KillTimer(window,2);
    if(peek){
        if(!enabled && !preview)return;
        preview=true;enabled=false;SetTimer(window,2,5000,nullptr);
    }else{
        preview=false;enabled=!enabled;
    }
    SetEvent(wake->event.get());tray(NIM_MODIFY);refresh();
}
struct Box {int x,y,w,h;};
Box box(int i){
    if(i==0)return {276,22,104,34};
    if(i<=3)return {20+(i-1)*122,88,116,34};
    if(i<=7)return {20,138+58*(i-4),360,53};
    if(i==8)return {20,382,360,34};
    if(i==9)return {20,428,174,34};
    if(i==10)return {206,428,174,34};
    return {20,512,360,34};
}
RECT rect(Box b){return {px(b.x),px(b.y),px(b.x+b.w),px(b.y+b.h)};}
void paint(){
    PAINTSTRUCT paintInfo{};
    HDC screen=BeginPaint(window,&paintInfo);
    RECT client{};GetClientRect(window,&client);
    HDC dc=CreateCompatibleDC(screen);
    HBITMAP buffer=CreateCompatibleBitmap(screen,client.right,client.bottom);
    auto prev=SelectObject(dc,buffer);
    SetBkMode(dc,TRANSPARENT);
    auto draw=[&](Box b,COLORREF color,int radius=9){
        RECT r=rect(b);
        auto brush=CreateSolidBrush(color);
        auto old=SelectObject(dc,brush);
        auto pen=SelectObject(dc,GetStockObject(NULL_PEN));
        RoundRect(dc,r.left,r.top,r.right,r.bottom,px(radius),px(radius));
        SelectObject(dc,pen);SelectObject(dc,old);DeleteObject(brush);
    };
    auto label=[&](Box b,const wchar_t* s,COLORREF color,int size=15,int align=DT_LEFT,int weight=400){
        RECT r=rect(b);
        auto font=CreateFontW(-px(size),0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
        auto old=SelectObject(dc,font);
        SetTextColor(dc,color);
        DrawTextW(dc,s,-1,&r,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|align);
        SelectObject(dc,old);DeleteObject(font);
    };
    auto button=[&](int i,const wchar_t* s,bool active=false){
        auto b=box(i);
        draw(b,active?tint:tile);
        label(b,s,active?accent:fg,14,DT_CENTER,600);
    };
    SetDCBrushColor(dc,bg);
    FillRect(dc,&client,(HBRUSH)GetStockObject(DC_BRUSH));
    draw({0,0,402,564},bg,0);
    label({20,13,246,33},L"DarkExcel",fg,24,DT_LEFT,650);
    label({21,46,254,21},!enabled?L"Original Excel colors":activeCount?L"Worksheet detected":captureFailed?L"Window capture failed":L"Waiting for Excel",muted,13);
    button(0,enabled?L"Enabled":preview?L"Paused (5s)":L"Disabled",enabled);
    for(int i=0;i<3;i++)button(i+1,names[i],i==selected);
    for(int i=0;i<4;i++){
        int y=box(i+4).y,v=profiles[selected].*fields[i];
        label({20,y,260,24},labels[i],fg);
        auto number=std::wstring(i<2&&v>0?L"+":L"")+std::to_wstring(v)+(i>=2?L"%":L"");
        label({300,y,80,24},number.c_str(),accent,15,DT_RIGHT,600);
        int n=MulDiv(346,v-lo[i],hi[i]-lo[i]);
        draw({27,y+36,346,4},RGB(62,68,78),4);
        draw({27,y+36,n,4},accent,4);
        draw({20+n,y+31,14,14},accent,14);
    }
    button(8,start?L"Start with Windows    •    On":L"Start with Windows    •    Off",start);
    button(9,L"Reset profile");button(10,L"Original colors · 5s");
    label({15,473,370,26},!saved?L"Could not save this profile":!hotkey||!peekKey?L"A keyboard shortcut is already in use":L"Ctrl + Alt + D    toggle       Ctrl + Alt + O    original",muted,13,DT_CENTER);
    button(11,L"Quit DarkExcel");
    if(focus>=0){RECT r=rect(box(focus));DrawFocusRect(dc,&r);}
    BitBlt(screen,0,0,client.right,client.bottom,dc,0,0,SRCCOPY);
    SelectObject(dc,prev);DeleteObject(buffer);DeleteDC(dc);EndPaint(window,&paintInfo);
}
void adjust(int x){
    int i=drag-4;
    profiles[selected].*fields[i]=lo[i]+MulDiv(std::clamp(x-px(27),0,px(346)),hi[i]-lo[i],px(346));
    publish();
}
void activate(int i){
    if(i==0)toggle();
    else if(i>=1&&i<=3){selected=i-1;publish();save();}
    else if(i==8)autorun();
    else if(i==9){profiles[selected]=defaults[selected];publish();save();}
    else if(i==10)toggle(true);
    else if(i==11)PostQuitMessage(0);
}
void show(){
    POINT p{};GetCursorPos(&p);
    MONITORINFO mi{sizeof(mi)};
    GetMonitorInfoW(MonitorFromPoint(p,MONITOR_DEFAULTTONEAREST),&mi);
    auto r=mi.rcWork;
    RECT rc{0,0,px(400),px(564)};
    AdjustWindowRectExForDpi(&rc,WS_CAPTION|WS_SYSMENU,FALSE,WS_EX_TOOLWINDOW,GetDpiForWindow(window));
    SetWindowPos(window,HWND_TOP,r.right-width(rc)-px(16),std::max(r.top,r.bottom-height(rc)-px(16)),width(rc),height(rc),SWP_SHOWWINDOW);
    SetForegroundWindow(window);
}
LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==created){tray(NIM_ADD);return 0;}
    switch(msg){
    case WM_ERASEBKGND:return 1;
    case WM_PAINT:paint();return 0;
    case WM_DPICHANGED:{
        RECT r=*reinterpret_cast<RECT*>(lp);
        SetWindowPos(h,nullptr,r.left,r.top,width(r),height(r),SWP_NOACTIVATE|SWP_NOZORDER);
        refresh();return 0;
    }
    case WM_CLOSE:ShowWindow(h,SW_HIDE);return 0;
    case WM_HOTKEY:toggle(wp==2);return 0;
    case WM_TIMER:
        if(wp==2){if(preview)toggle();}
        else {
            auto t=pulse.load();
            if(t && GetTickCount64()-t>6000)ExitProcess(3);
            static int status=-1;
            int s=activeCount.load()*2+int(captureFailed.load());
            if(s!=status){refresh();status=s;}
        }
        return 0;
    case WM_DISPLAYCHANGE:case WM_POWERBROADCAST:
        reset=true;pulse=GetTickCount64();SetEvent(wake->event.get());return TRUE;
    case trayEvent:
        if(lp==WM_LBUTTONUP || lp==WM_RBUTTONUP || lp==NIN_KEYSELECT)show();
        return 0;
    case WM_LBUTTONDOWN:{
        POINT p{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
        for(int i=0;i<12;i++){
            RECT r=rect(box(i));
            if(!PtInRect(&r,p))continue;
            focus=-1;
            if(i>=4&&i<=7){drag=i;SetCapture(h);adjust(p.x);}
            else activate(i);
            break;
        }
        return 0;
    }
    case WM_MOUSEMOVE:if(drag>=0)adjust(GET_X_LPARAM(lp));return 0;
    case WM_LBUTTONUP:if(drag>=0)ReleaseCapture();return 0;
    case WM_CAPTURECHANGED:if(drag>=0){drag=-1;save();}return 0;
    case WM_KEYDOWN:
        if(wp==VK_ESCAPE)ShowWindow(h,SW_HIDE);
        else if(wp==VK_TAB){focus=(focus+(GetKeyState(VK_SHIFT)<0?11:1))%12;refresh();}
        else if(wp==VK_SPACE || wp==VK_RETURN)activate(focus);
        else if(focus>=4 && focus<=7 && (wp==VK_LEFT||wp==VK_RIGHT)){
            int i=focus-4;
            int& v=profiles[selected].*fields[i];
            v=std::clamp(v+(wp==VK_RIGHT?1:-1),lo[i],hi[i]);
            publish();save();
        }
        return 0;
    }
    return DefWindowProcW(h,msg,wp,lp);
}
int run(HINSTANCE instance,bool silent){
    handle single{CreateMutexW(nullptr,FALSE,L"Local\\DarkExcel.Panel")};
    if(GetLastError()==ERROR_ALREADY_EXISTS){
        if(HWND other=FindWindowW(panelClass,nullptr))PostMessageW(other,trayEvent,1,WM_LBUTTONUP);
        return 0;
    }
    init_apartment(apartment_type::single_threaded);
    load();
    WNDCLASSW cls{};
    cls.hInstance=instance;cls.lpszClassName=panelClass;cls.lpfnWndProc=proc;
    cls.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    RegisterClassW(&cls);
    window=CreateWindowExW(WS_EX_TOOLWINDOW,panelClass,L"DarkExcel",WS_CAPTION|WS_SYSMENU,
        0,0,400,564,nullptr,nullptr,instance,nullptr);
    if(!window)return 2;
    BOOL dark=TRUE;
    DwmSetWindowAttribute(window,DWMWA_USE_IMMERSIVE_DARK_MODE,&dark,sizeof(dark));
    icons[0]=makeIcon(false);icons[1]=makeIcon(true);
    tray(NIM_ADD);
    hotkey=RegisterHotKey(window,1,MOD_CONTROL|MOD_ALT|MOD_NOREPEAT,'D')!=FALSE;
    peekKey=RegisterHotKey(window,2,MOD_CONTROL|MOD_ALT|MOD_NOREPEAT,'O')!=FALSE;
    SetTimer(window,1,500,nullptr);
    std::thread worker(render);
    if(!silent)show();
    MSG msg{};
    while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
    tray(NIM_DELETE);
    quit=true;SetEvent(wake->event.get());
    if(WaitForSingleObject(worker.native_handle(),3000)!=WAIT_OBJECT_0)ExitProcess(4);
    worker.join();
    DestroyWindow(window);
    for(auto icon:icons)DestroyIcon(icon);
    return 0;
}
}
