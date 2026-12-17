#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace color {
struct RGB {
    float r,g,b;
    RGB operator+(RGB v) const {return {r+v.r,g+v.g,b+v.b};}
    RGB operator-(RGB v) const {return {r-v.r,g-v.g,b-v.b};}
    RGB operator*(float f) const {return {r*f,g*f,b*f};}
    float norm2() const {return r*r+g*g+b*b;}
};
inline RGB hex(int n) {return RGB{float(n>>16),float((n>>8)&255),float(n&255)}*(1.f/255);}
inline float linear(float v){return v<=.04045f?v/12.92f:powf((v+.055f)/1.055f,2.4f);}
inline float gamma(float v){return v<=.0031308f?12.92f*v:1.055f*powf(v,1.f/2.4f)-.055f;}
inline float cube(float v){return v*v*v;}

// sRGB -> OKLab. Reverse the lightness progression, retain the hue direction.
inline RGB base(RGB v){
    float r=linear(v.r), g=linear(v.g), b=linear(v.b);
    float l=cbrtf(.41222147f*r+.53633254f*g+.05144599f*b);
    float m=cbrtf(.21190350f*r+.68069955f*g+.10739696f*b);
    float s=cbrtf(.08830246f*r+.28171884f*g+.62997870f*b);
    float L=.21045426f*l+.79361779f*m-.00407205f*s;
    float A=1.9779985f*l-2.4285922f*m+.4505937f*s;
    float B=.02590404f*l+.78277177f*m-.80867577f*s;
    float t=powf(std::max(0.f,1-powf(L,1.35f)),1.12f);
    RGB neutral=hex(0x202124)*(1-t)+hex(0xdadce0)*t;
    float k=.74f/(1+2.6f*sqrtf(A*A+B*B));
    float Y=cbrtf(linear(neutral.g));
    l=cube(Y+k*(.39633778f*A+.21580376f*B));
    m=cube(Y-k*(.10556135f*A+.06385417f*B));
    s=cube(Y-k*(.08948418f*A+1.29148555f*B));
    RGB tone={gamma(4.076742f*l-3.307712f*m+.230970f*s),
              gamma(-1.268438f*l+2.609757f*m-.341319f*s),
              gamma(-.004196f*l-.703419f*m+1.707615f*s)};
    return tone+neutral-RGB{neutral.g,neutral.g,neutral.g};
}
struct Anchor {
    RGB src,delta;
    float width;
    Anchor(int from,int to,float w):src(hex(from)),delta(hex(to)-base(src)),width(w){}
};
inline RGB map(RGB v){
    static const Anchor anchors[]={
        {0xffff00,0x665500,.42f},{0xc6efce,0x204b32,.16f},
        {0xffc7ce,0x592d33,.16f},{0x0000ff,0x82aaff,.5f},
        {0x107c41,0x60cc92,.23f},{0xff0000,0xec807d,.34f}
    };
    RGB out=base(v);
    float chroma=std::max({v.r,v.g,v.b})-std::min({v.r,v.g,v.b});
    for(auto& a:anchors){
        float x=std::max(0.f,1-(v-a.src).norm2()/(a.width*a.width));
        out=out+a.delta*(x*x*std::min(1.f,chroma/.12f));
    }
    return out;
}
inline std::vector<uint32_t> lut(){
    std::vector<uint32_t> data;
    data.reserve(65*65*65);
    auto quant=[](float v){return uint32_t(std::clamp(v,0.f,1.f)*255+.5f);};
    for(int z=0;z<=64;z++)for(int y=0;y<=64;y++)for(int x=0;x<=64;x++){
        RGB c=map({x/64.f,y/64.f,z/64.f});
        data.push_back(quant(c.r)|(quant(c.g)<<8)|(quant(c.b)<<16)|0xff000000u);
    }
    return data;
}
}
