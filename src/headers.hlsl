// LTSC black theme. Locate the two continuous separator lines, even when
// the selected row / column changes colour. Work entirely on the GPU.
Texture2D<float4> image : register(t0);
RWStructuredBuffer<uint2> limits : register(u0);
cbuffer Area : register(b0) { int2 origin; uint2 extent; };
groupshared uint firstX, firstY;

bool nearColor(float3 rgb,float3 expected) {
    return all(abs(rgb*255-expected)<2);
}
uint edge(int2 p,int2 inward) {
    float3 c=image.Load(int3(origin+p,0)).rgb;
    if (!nearColor(c,153) && !nearColor(c,float3(33,115,70))) return 0;
    float3 prev=image.Load(int3(origin+p-inward,0)).rgb;
    return nearColor(prev,10) || nearColor(prev,100) || nearColor(prev,float3(33,115,70));
}
[numthreads(256,1,1)]
void CS(uint i : SV_GroupIndex) {
    if(i==0){firstX=256;firstY=256;}
    GroupMemoryBarrierWithGroupSync();
    uint hitsX=0,hitsY=0;
    if(i>=6) {
        [unroll] for(uint j=0;j<20;j++) {
            uint2 pos=(extent-1)*(j*2+1)/40;
            if(i<extent.x/2)hitsX+=edge(int2(i,pos.y),int2(3,0));
            if(i<extent.y/2)hitsY+=edge(int2(pos.x,i),int2(0,3));
        }
        if(hitsX>=10)InterlockedMin(firstX,i);
        if(hitsY>=10)InterlockedMin(firstY,i);
    }
    GroupMemoryBarrierWithGroupSync();
    if(i==0) {
        bool corner=nearColor(image.Load(int3(origin+2,0)).rgb,10);
        limits[0]=(corner || (firstX<256 && firstY<256))
            ? uint2(firstX<256 ? firstX+1 : 0,firstY<256 ? firstY+1 : 0) : uint2(0,0);
    }
}
