Texture2D<float4> sheet : register(t0);
Texture3D<float4> palette : register(t1);
StructuredBuffer<uint2> limits : register(t2);
SamplerState linearClamp : register(s0);
cbuffer View : register(b0) {
    int2 origin;
    int2 unused;
    float background;
    float text;
    float contrast;
    float saturation;
};

float4 VS(uint id : SV_VertexID) : SV_Position {
    return float4(id == 2 ? 3 : -1, id == 1 ? 3 : -1, 0, 1);
}
float4 PS(float4 pos : SV_Position) : SV_Target {
    // Exact source pixel. Only the colour table is interpolated.
    float3 c = sheet.Load(int3(origin + int2(pos.xy), 0)).rgb;
    if(any(uint2(pos.xy)<limits[0])) return float4(c,1);
    // Reduce coloured ClearType fringes between light and dark neutral pixels.
    if(max(c.r,max(c.g,c.b))-min(c.r,min(c.g,c.b))>0.08) {
        int2 p=origin+int2(pos.xy);
        float3 a=sheet.Load(int3(p-int2(1,0),0)).rgb;
        float3 b=sheet.Load(int3(p+int2(1,0),0)).rgb;
        if(all(abs(a-b)>0.55) && abs(a.r-a.b)+abs(b.r-b.b)<0.2)
            c=dot(c,float3(0.25,0.5,0.25)).xxx;
    }
    float3 mapped = palette.SampleLevel(linearClamp, (64*c + 0.5)/65, 0).rgb;
    float y = dot(mapped, float3(0.213,0.715,0.072));
    float t = saturate((y - 0.13) / 0.73);
    mapped = lerp(y.xxx, mapped, saturation) + lerp(background, text, t);
    return float4(clamp(mapped + (contrast - 1) * (y - 0.39), 0, 1.0), 1);
}
