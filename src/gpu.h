#pragma once
#include "palette.h"
#include "vs.h"
#include "cs.h"
#include "ps.h"

struct Settings {
    int background=0, text=0, contrast=100, saturation=100;
};
struct View {
    int x,y,pad[2];
    float background,text,contrast,saturation;
};
struct Gpu {
    com_ptr<ID3D11Device> device;
    com_ptr<ID3D11DeviceContext> context;
    com_ptr<IDXGIFactory2> factory;
    com_ptr<IDCompositionDevice> compositor;
    Direct3D11::IDirect3DDevice projected{nullptr};
    com_ptr<ID3D11ComputeShader> cs;
    com_ptr<ID3D11ShaderResourceView> limits;
    com_ptr<ID3D11UnorderedAccessView> dest;
    com_ptr<ID3D11PixelShader> ps;
    com_ptr<ID3D11VertexShader> vs;
    com_ptr<ID3D11SamplerState> sampler;
    com_ptr<ID3D11Buffer> constants;
    com_ptr<ID3D11ShaderResourceView> lut;
    Gpu(){
        check_hresult(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,
            D3D11_CREATE_DEVICE_BGRA_SUPPORT,nullptr,0,D3D11_SDK_VERSION,device.put(),nullptr,context.put()));
        auto dxgi=device.as<IDXGIDevice>();
        com_ptr<IDXGIAdapter> adapter;
        check_hresult(dxgi->GetAdapter(adapter.put()));
        check_hresult(adapter->GetParent(IID_PPV_ARGS(factory.put())));
        check_hresult(DCompositionCreateDevice(dxgi.get(),IID_PPV_ARGS(compositor.put())));
        check_hresult(CreateDirect3D11DeviceFromDXGIDevice(dxgi.get(),reinterpret_cast<::IInspectable**>(put_abi(projected))));
        check_hresult(device->CreateComputeShader(headerCode,sizeof(headerCode),nullptr,cs.put()));
        D3D11_BUFFER_DESC storage{8,D3D11_USAGE_DEFAULT,D3D11_BIND_UNORDERED_ACCESS|D3D11_BIND_SHADER_RESOURCE,0,D3D11_RESOURCE_MISC_BUFFER_STRUCTURED,8};
        com_ptr<ID3D11Buffer> result;
        check_hresult(device->CreateBuffer(&storage,nullptr,result.put()));
        check_hresult(device->CreateShaderResourceView(result.get(),nullptr,limits.put()));
        check_hresult(device->CreateUnorderedAccessView(result.get(),nullptr,dest.put()));
        check_hresult(device->CreateVertexShader(vertexCode,sizeof(vertexCode),nullptr,vs.put()));
        check_hresult(device->CreatePixelShader(pixelCode,sizeof(pixelCode),nullptr,ps.put()));
        D3D11_SAMPLER_DESC sm{};
        sm.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        sm.AddressU=sm.AddressV=sm.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;
        sm.ComparisonFunc=D3D11_COMPARISON_NEVER;
        check_hresult(device->CreateSamplerState(&sm,sampler.put()));
        D3D11_BUFFER_DESC cb{sizeof(View),D3D11_USAGE_DEFAULT,D3D11_BIND_CONSTANT_BUFFER};
        check_hresult(device->CreateBuffer(&cb,nullptr,constants.put()));
        static const auto data=color::lut();
        D3D11_TEXTURE3D_DESC desc{65,65,65,1,DXGI_FORMAT_R8G8B8A8_UNORM,D3D11_USAGE_IMMUTABLE,D3D11_BIND_SHADER_RESOURCE};
        D3D11_SUBRESOURCE_DATA init{data.data(),65*4,65*65*4};
        com_ptr<ID3D11Texture3D> tex;
        check_hresult(device->CreateTexture3D(&desc,&init,tex.put()));
        check_hresult(device->CreateShaderResourceView(tex.get(),nullptr,lut.put()));
    }
};
struct Surface {
    Gpu& gpu;
    com_ptr<IDXGISwapChain1> chain;
    com_ptr<IDCompositionTarget> target;
    com_ptr<IDCompositionVisual> visual;
    com_ptr<ID3D11RenderTargetView> output;
    UINT w=0,h=0;
    explicit Surface(Gpu& g):gpu(g){}
    void resize(HWND window,UINT width,UINT height){
        if(w==width && h==height)return;
        output=nullptr;
        if(!chain){
            DXGI_SWAP_CHAIN_DESC1 d{};
            d.Width=width;d.Height=height;
            d.Format=DXGI_FORMAT_B8G8R8A8_UNORM;
            d.SampleDesc.Count=1;
            d.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
            d.BufferCount=2;
            d.Scaling=DXGI_SCALING_STRETCH;
            d.SwapEffect=DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
            d.AlphaMode=DXGI_ALPHA_MODE_IGNORE;
            check_hresult(gpu.factory->CreateSwapChainForComposition(gpu.device.get(),&d,nullptr,chain.put()));
            check_hresult(gpu.compositor->CreateTargetForHwnd(window,TRUE,target.put()));
            check_hresult(gpu.compositor->CreateVisual(visual.put()));
            check_hresult(visual->SetContent(chain.get()));
            check_hresult(target->SetRoot(visual.get()));
        } else check_hresult(chain->ResizeBuffers(0,width,height,DXGI_FORMAT_UNKNOWN,0));
        com_ptr<ID3D11Texture2D> back;
        check_hresult(chain->GetBuffer(0,IID_PPV_ARGS(back.put())));
        check_hresult(gpu.device->CreateRenderTargetView(back.get(),nullptr,output.put()));
        check_hresult(gpu.compositor->Commit());
        w=width;h=height;
    }
    void draw(ID3D11Texture2D* frame,int x,int y,const Settings& settings){
        com_ptr<ID3D11ShaderResourceView> source;
        check_hresult(gpu.device->CreateShaderResourceView(frame,nullptr,source.put()));
        auto ctx=gpu.context.get();
        View view{x,y,{int(w),int(h)},settings.background/255.f,settings.text/255.f,settings.contrast/100.f,settings.saturation/100.f};
        ctx->UpdateSubresource(gpu.constants.get(),0,nullptr,&view,0,0);
        D3D11_VIEWPORT vp{0,0,float(w),float(h),0,1};
        ctx->RSSetViewports(1,&vp);
        ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        ctx->VSSetShader(gpu.vs.get(),nullptr,0);
        ctx->PSSetShader(gpu.ps.get(),nullptr,0);
        auto cb=gpu.constants.get();
        auto sm=gpu.sampler.get();
        auto rt=output.get();
        ID3D11ShaderResourceView* sources[]={source.get(),gpu.lut.get(),gpu.limits.get()};
        auto uav=gpu.dest.get();
        ctx->CSSetShader(gpu.cs.get(),nullptr,0);
        ctx->CSSetShaderResources(0,1,sources);
        ctx->CSSetUnorderedAccessViews(0,1,&uav,nullptr);
        ctx->CSSetConstantBuffers(0,1,&cb);
        ctx->Dispatch(1,1,1);
        uav=nullptr;
        ctx->CSSetUnorderedAccessViews(0,1,&uav,nullptr);
        ID3D11ShaderResourceView* empty=nullptr;
        ctx->CSSetShaderResources(0,1,&empty);
        ctx->PSSetConstantBuffers(0,1,&cb);
        ctx->PSSetSamplers(0,1,&sm);
        ctx->PSSetShaderResources(0,3,sources);
        ctx->OMSetRenderTargets(1,&rt,nullptr);
        ctx->Draw(3,0);
        sources[0]=sources[1]=sources[2]=nullptr;
        ctx->PSSetShaderResources(0,3,sources);
        ctx->OMSetRenderTargets(0,nullptr,nullptr);
        check_hresult(chain->Present(0,0));
    }
};
