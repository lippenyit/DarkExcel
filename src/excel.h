#pragma once
inline long width(RECT r){return r.right-r.left;}
inline long height(RECT r){return r.bottom-r.top;}
inline bool isClass(HWND h,const wchar_t* name){
    wchar_t cls[96]{};
    return GetClassNameW(h,cls,96) && !wcscmp(cls,name);
}
inline bool excel(HWND h,DWORD filter){
    if(!isClass(h,L"XLMAIN"))return false;
    DWORD pid=0;
    GetWindowThreadProcessId(h,&pid);
    if(!pid || (filter && pid!=filter))return false;
    handle process{OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid)};
    wchar_t path[1024]{};
    DWORD n=1024;
    return process && QueryFullProcessImageNameW(process.get(),0,path,&n) && n>=10 && !_wcsicmp(path+n-10,L"\\EXCEL.EXE");
}
struct Sheet {
    HWND grid{};
    RECT area{};
};
inline Sheet locate(HWND root){
    DWORD cloaked=0;
    if(!IsWindowVisible(root)||IsIconic(root)||
        (SUCCEEDED(DwmGetWindowAttribute(root,DWMWA_CLOAKED,&cloaked,sizeof(cloaked)))&&cloaked))return {};
    HWND desk=FindWindowExW(root,nullptr,L"XLDESK",nullptr);
    if(!desk || !IsWindowVisible(desk))return {};
    for(HWND h=nullptr;(h=FindWindowExW(desk,h,L"EXCEL7",nullptr));){
        RECT r{};
        if(!IsWindowVisible(h)||!GetWindowRect(h,&r))continue;
        RECT deskRect{};
        if(!GetWindowRect(desk,&deskRect)||!IntersectRect(&r,&deskRect,&r))continue;
        auto px=[&](int n){return MulDiv(n,GetDpiForWindow(h),96);};
        RECT region=r;
        bool tabs=false;
        for(HWND child=GetWindow(h,GW_CHILD);child;child=GetWindow(child,GW_HWNDNEXT)){
            RECT c{};
            if(!IsWindowVisible(child)||!GetWindowRect(child,&c))continue;
            if(isClass(child,L"NUIScrollbar") || isClass(child,L"ScrollBar")){
                if(height(c)>width(c)){
                    if(c.left>r.left+width(r)/2)region.right=std::min(region.right,c.left-px(2));
                    else region.left=std::max(region.left,c.right);
                }else if(c.top>r.top+height(r)/2){
                    region.bottom=std::min(region.bottom,c.top-px(4));
                    tabs=true;
                }
            }else if(isClass(child,L"XLCTL") && c.top>r.top+height(r)/2){
                region.bottom=std::min(region.bottom,c.top);
                tabs=true;
            }
        }
        if(!tabs)region.bottom-=px(27);
        if(width(region)>40 && height(region)>40)return {h,region};
    }
    return {};
}
inline bool captureBounds(HWND root,int w,int h,RECT& r){
    RECT full{},dwm{},client{};
    GetWindowRect(root,&full);
    DwmGetWindowAttribute(root,DWMWA_EXTENDED_FRAME_BOUNDS,&dwm,sizeof(dwm));
    GetClientRect(root,&client);
    MapWindowPoints(root,nullptr,reinterpret_cast<POINT*>(&client),2);
    for(auto bounds:{dwm,full,client}){
        if(width(bounds)==w && height(bounds)==h){r=bounds;return true;}
    }
    return false;
}
