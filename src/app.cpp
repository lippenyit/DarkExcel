#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <dwmapi.h>
#include <d3d11.h>
#include <dxgi1_3.h>
#include <dcomp.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Graphics.Capture.h>
#include <winrt/Windows.Graphics.DirectX.Direct3D11.h>
#include <windows.graphics.capture.interop.h>
#include <windows.graphics.directx.direct3d11.interop.h>
#include <atomic>
#include <memory>
#include <map>
#include <cstdio>
#include <cstdarg>
#include <thread>
#include <mutex>
using namespace winrt;
using namespace winrt::Windows::Graphics;
using namespace winrt::Windows::Graphics::Capture;
using namespace winrt::Windows::Graphics::DirectX;

#include "gpu.h"
#include "excel.h"

constexpr wchar_t overlayClass[]=L"DarkExcel.Layer";
constexpr auto capturePixelFormat=DirectXPixelFormat::B8G8R8A8UIntNormalized;
static std::atomic_uint revision=0;
static DWORD filterPid=0;
static FILE* trace=nullptr;
static void logLine(const char* fmt,...){
    if(!trace)return;
    va_list args;
    va_start(args,fmt);
    vfprintf(trace,fmt,args);
    va_end(args);
    fputc('\n',trace);
    fflush(trace);
}
#ifdef TEST_INSPECT
#include "../tests/inspect.h"
#endif
static double now(){
    static const double scale=[](){LARGE_INTEGER f; QueryPerformanceFrequency(&f);return 1000./double(f.QuadPart);}();
    LARGE_INTEGER tick; QueryPerformanceCounter(&tick);
    return tick.QuadPart*scale;
}
struct Signal {
    handle event{CreateEventW(nullptr,FALSE,FALSE,nullptr)};
};
auto wake=std::make_shared<Signal>();
std::atomic_bool enabled=true,quit=false,reset=false;
std::mutex settingsMutex;
Settings current;
struct Layer {
    HWND h{};
    Layer(){
        h=CreateWindowExW(WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_NOREDIRECTIONBITMAP,
            overlayClass,L"",WS_POPUP,0,0,1,1,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
        check_pointer(h);
        check_bool(SetLayeredWindowAttributes(h,0,255,LWA_ALPHA));
    }
    void hide(){if(IsWindowVisible(h))ShowWindow(h,SW_HIDE);}
    ~Layer(){DestroyWindow(h);}
    void place(HWND root,RECT r){
        HWND above=GetWindow(root,GW_HWNDPREV);
        RECT pos{};
        GetWindowRect(h,&pos);
        if(above==h && EqualRect(&pos,&r) && IsWindowVisible(h))return;
        auto flags=SWP_NOACTIVATE|SWP_NOOWNERZORDER|SWP_SHOWWINDOW;
        if(above==h)flags|=SWP_NOZORDER;
        else if(above && (GetWindowLongPtrW(above,GWL_EXSTYLE)&WS_EX_TOPMOST))above=HWND_TOP;
        check_bool(SetWindowPos(h,above,r.left,r.top,width(r),height(r),flags));
    }
};
struct Notices {
    std::atomic<double> arrival=0;
    std::atomic_bool ready=false,closed=false;
    std::shared_ptr<Signal> signal=wake;
};
struct Capture {
    HWND root;
    Gpu& gpu;
    Layer layer;
    Surface surface;
    std::shared_ptr<Notices> state=std::make_shared<Notices>();
    GraphicsCaptureItem item{nullptr};
    Direct3D11CaptureFramePool pool{nullptr};
    GraphicsCaptureSession session{nullptr};
    event_token onFrame{},onClose{};
    Direct3D11CaptureFrame retained{nullptr};
    unsigned applied=0;
    SizeInt32 size{};
    RECT last{};
    double started=now(),lastFrame=0;
    int count=0;
    Capture(HWND h,Gpu& g):root(h),gpu(g),surface(g){
        auto factory=get_activation_factory<GraphicsCaptureItem,IGraphicsCaptureItemInterop>();
        check_hresult(factory->CreateForWindow(h,guid_of<GraphicsCaptureItem>(),put_abi(item)));
        size=item.Size();
        pool=Direct3D11CaptureFramePool::CreateFreeThreaded(gpu.projected,capturePixelFormat,3,size);
        session=pool.CreateCaptureSession(item);
        session.IsCursorCaptureEnabled(false);
        try{session.MinUpdateInterval(std::chrono::milliseconds(4));}catch(const hresult_error&){}
        try{session.IsBorderRequired(false);}catch(const hresult_error&){}
        onClose=item.Closed([s=state](auto&&,auto&&){s->closed=true;SetEvent(s->signal->event.get());});
        onFrame=pool.FrameArrived([s=state](auto&&,auto&&){if(trace)s->arrival=now();s->ready=true;SetEvent(s->signal->event.get());});
        logLine("start %p %dx%d",root,size.Width,size.Height);
        session.StartCapture();
    }
    ~Capture(){
        layer.hide();
        pool.FrameArrived(onFrame);
        item.Closed(onClose);
        retained=nullptr;
        try{session.Close();}catch(...){}
        try{pool.Close();}catch(...){}
        logLine("end frames=%d elapsed=%.2f",count,now()-started);
    }
    void update(){
        auto sheet=locate(root);
        RECT r=sheet.area;
        if(!sheet.grid || state->closed){layer.hide();lastFrame=0;return;}
        auto version=revision.load();
        bool arrived=state->ready.exchange(false);
        if(!arrived && (!retained || version==applied)){
            RECT bounds{};
            if(lastFrame && captureBounds(root,size.Width,size.Height,bounds) &&
                width(last)==width(r)&&height(last)==height(r)&&
                r.left-bounds.left==last.left && r.top-bounds.top==last.top)layer.place(root,r);
            else layer.hide();
            return;
        }
        double notice=state->arrival.load();
        auto f=arrived?pool.TryGetNextFrame():retained;
        if(!f)return;
        if(auto newer=pool.TryGetNextFrame())f=std::move(newer);
        double begin=now();
        auto sz=f.ContentSize();
        if(sz.Width<=0 || sz.Height<=0){layer.hide();return;}
        if(sz.Width!=size.Width || sz.Height!=size.Height){
            layer.hide(); lastFrame=0;
            retained=nullptr;
            f.Close();
            size=sz;
            pool.Recreate(gpu.projected,capturePixelFormat,3,size);
            logLine("resize %dx%d",size.Width,size.Height);
            return;
        }
        RECT bounds{};
        if(!captureBounds(root,sz.Width,sz.Height,bounds)||!IntersectRect(&r,&bounds,&r)){
            layer.hide();
            logLine("unmatched bounds %dx%d",sz.Width,sz.Height);
            return;
        }
        RECT crop=r;
        OffsetRect(&crop,-bounds.left,-bounds.top);
        com_ptr<ID3D11Texture2D> texture;
        auto access=f.Surface().as<::Windows::Graphics::DirectX::Direct3D11::IDirect3DDxgiInterfaceAccess>();
        check_hresult(access->GetInterface(IID_PPV_ARGS(texture.put())));
        if(count==0 || !EqualRect(&crop,&last)){
            logLine("crop %ld %ld %ld %ld",crop.left,crop.top,width(crop),height(crop));
#ifdef TEST_INSPECT
            if(filterPid && !count)inspect(gpu,texture.get(),crop.left,crop.top,width(crop),height(crop));
#endif
        }
        surface.resize(layer.h,width(crop),height(crop));
        Settings options;
        {std::lock_guard lock(settingsMutex);options=current;}
        surface.draw(texture.get(),crop.left,crop.top,options);
        layer.place(root,r);
        applied=version;
        retained=f;
        last=crop;
        lastFrame=now();
        ++count;
        if(trace)logLine("frame %.3f %.3f %.3f",lastFrame,lastFrame-begin,lastFrame-notice);
    }
};
static std::atomic<ULONGLONG> pulse=0;
static std::atomic<int> activeCount=0;
static std::atomic_bool captureFailed=false;
// Wake the render loop on window moves even if the sheet pixels stay identical.
static void CALLBACK moved(HWINEVENTHOOK,DWORD,HWND h,LONG obj,LONG child,DWORD,DWORD){
    if(h && obj==OBJID_WINDOW && child==CHILDID_SELF && isClass(h,L"XLMAIN"))SetEvent(wake->event.get());
}
static void render(){
    init_apartment(apartment_type::multi_threaded);
    std::unique_ptr<Gpu> gpu;
    std::map<HWND,std::unique_ptr<Capture>> captures;
    auto hook=SetWinEventHook(EVENT_OBJECT_LOCATIONCHANGE,EVENT_OBJECT_LOCATIONCHANGE,nullptr,
        moved,0,0,WINEVENT_OUTOFCONTEXT|WINEVENT_SKIPOWNPROCESS);
    double scan=0;
    while(!quit){
        pulse=GetTickCount64();
        MSG msg{};
        while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE))DispatchMessageW(&msg);
        try {
            if(reset.exchange(false)){
                captures.clear();gpu.reset();scan=0;
            }
            if(!enabled){
                captures.clear();scan=0;
            }else if(now()>=scan){
                scan=now()+300;
                std::vector<HWND> windows;
                EnumWindows([](HWND h,LPARAM p)->BOOL{
                    if(excel(h,filterPid) && locate(h).grid)reinterpret_cast<std::vector<HWND>*>(p)->push_back(h);
                    return TRUE;
                },reinterpret_cast<LPARAM>(&windows));
                std::erase_if(captures,[&](auto& it){
                    return it.second->state->closed||std::find(windows.begin(),windows.end(),it.first)==windows.end();
                });
                for(auto h:windows)if(!captures.contains(h)){
                    if(!gpu)gpu=std::make_unique<Gpu>();
                    captures.emplace(h,std::make_unique<Capture>(h,*gpu));
                }
            }
            for(auto& [hwnd,c]:captures)c->update();
            activeCount=int(captures.size());
            if(!captures.empty()||!enabled)captureFailed=false;
        }catch(const hresult_error& e){
            logLine("failure %08x %ls",unsigned(e.code().value),e.message().c_str());
            activeCount=0;captureFailed=true;
            captures.clear();gpu.reset();scan=now()+1800;
        }
        HANDLE signal=wake->event.get();
        MsgWaitForMultipleObjectsEx(1,&signal,captures.empty()?300:(hook?80:16),QS_ALLINPUT,MWMO_INPUTAVAILABLE);
    }
    if(hook)UnhookWinEvent(hook);
}
#include "panel.h"
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR args,int){
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    WNDCLASSW cls{};
    cls.hInstance=instance;
    cls.lpszClassName=overlayClass;
    cls.lpfnWndProc=DefWindowProcW;
    RegisterClassW(&cls);
    if(wcsncmp(args,L"--bench ",8))return panel::run(instance,!wcscmp(args,L"--tray"));
    unsigned long secs=0;
    if(swscanf_s(args,L"--bench %lu %lu",&filterPid,&secs)!=2 || !filterPid || !secs)return 1;
    fopen_s(&trace,"build/bench.log","w");
    std::thread worker(render);
    Sleep(secs*1000);
    quit=true;SetEvent(wake->event.get());
    if(WaitForSingleObject(worker.native_handle(),3000)!=WAIT_OBJECT_0)ExitProcess(4);
    worker.join();
    return 0;
}
