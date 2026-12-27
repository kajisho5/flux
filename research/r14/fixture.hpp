#pragma once
#include "../r13/model.hpp"
#include <string_view>

namespace r14 {
using namespace flux;
constexpr const char* cases[]{"same","global","tiles","dense","slide","mixed"};

// Independent raster fixture. Seven 5-bit rows per glyph, no platform fonts.
inline Image slide() {
    Image image(N,242);
    auto rect=[&](int x,int y,int w,int h,Byte v) {
        if (x<0 || y<0 || x+w>W || y+h>H) throw std::logic_error("layout");
        for (int j=y;j<y+h;++j) std::fill_n(image.data()+j*W+x,w,v);
    };
    constexpr std::string_view alphabet="0123456789ABCEFILMNOPRSTUV";
    constexpr Byte glyph[][7]={
        {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
        {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
        {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
        {14,17,17,15,1,1,14},{14,17,17,31,17,17,17},{30,17,17,30,17,17,30},
        {15,16,16,16,16,16,15},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
        {14,4,4,4,4,4,14},{16,16,16,16,16,16,31},{17,27,21,21,17,17,17},
        {17,25,25,21,19,19,17},{14,17,17,17,17,17,14},{30,17,17,30,16,16,16},
        {30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},
        {17,17,17,17,17,17,14},{17,17,17,17,17,10,4}
    };
    static_assert(std::size(glyph)==alphabet.size());
    auto line=[&](std::string_view s,int x,int y,int scale,Byte v) {
        for (char c:s) {
            if (c!=' ') {
                auto g=alphabet.find(c);
                if (g==alphabet.npos) throw std::logic_error("glyph");
                for (int j=0;j<7;++j) for (int i=0;i<5;++i)
                    if (glyph[g][j]&(16>>i)) rect(x+i*scale,y+j*scale,scale,scale,v);
            }
            x+=6*scale;
        }
    };
    rect(0,0,W,218,18);
    line("SESSION REPORT",100,67,12,245);
    line("2026",1590,104,8,152);
    line("ROOM",100,292,6,44);
    line("VISITORS",425,292,6,44);
    rect(100,363,1720,3,166);
    const int lengths[]={94,72,58,36};
    for (int i=0;i<4;++i) {
        int y=414+132*i;
        line(std::to_string(i+1),112,y+8,8,20);
        rect(425,y,1200,72,219);
        rect(425,y,lengths[i]*12,72,Byte(5+16*i));
        line(std::to_string(lengths[i]),1696,y+8,8,20);
    }
    line("SAMPLE  01",100,981,5,109);
    return image;
}

inline Image source(int c) {
    return c>=4 ? slide() : input(c==3 ? 2 : 0);
}
inline Tables functions(int c) {
    auto t=presets(16,c==1);
    if (c==0) for (auto& f:t) f=t[0];
    if (c==5) {
        for (int i=0;i<16;i+=4) {
            t[i+1]=t[i];
            for (int x=0;x<256;++x) t[i+3][x]=Byte((x+128)%256);
        }
    }
    return t;
}
} // namespace r14
