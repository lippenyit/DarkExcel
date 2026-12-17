static void inspect(Gpu& gpu,ID3D11Texture2D* frame,int x,int y,int w,int h){
    D3D11_TEXTURE2D_DESC d{};
    frame->GetDesc(&d);
    d.Usage=D3D11_USAGE_STAGING;
    d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    d.BindFlags=d.MiscFlags=0;
    com_ptr<ID3D11Texture2D> copy;
    check_hresult(gpu.device->CreateTexture2D(&d,nullptr,copy.put()));
    gpu.context->CopyResource(copy.get(),frame);
    D3D11_MAPPED_SUBRESOURCE map{};
    check_hresult(gpu.context->Map(copy.get(),0,D3D11_MAP_READ,0,&map));
    for(int j:{0,2,10,17,18,19,20,21,22,23,24,25,26,27,30,40,58,80,h-3,h-2,h-1,h,h+1,h+6}){
        if(y+j>=int(d.Height))continue;
        auto row=(DWORD*)((BYTE*)map.pData+map.RowPitch*(y+j));
        std::string line;
        for(int i:{0,5,20,30,35,40,43,47,50,55,80,100,120,150,230,340,440,550,660,770,w-2,w-1,w,w+2}){
            if(x+i>=int(d.Width))continue;
            char px[12];sprintf_s(px,"%06lx ",row[x+i]&0xffffff);
            line+=px;
        }
        logLine("%d %s",j,line.c_str());
    }
    gpu.context->Unmap(copy.get(),0);
}
