// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Patrick W. McMahon
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string_view>

// Synthetic, two-dimensional sample: a clickable swatch and its label.
// This is a reference fixture, not a renderer or a font engine.
constexpr int width = 32, height = 16;
struct Rect { int x, y, w, h; };
struct Pixel { std::uint8_t r, g, b; };
constexpr Pixel paper{25,32,42}, swatch{50,117,120}, ink{240,240,227}, caption{173,179,192};
constexpr bool eq(Pixel a, Pixel b) { return a.r==b.r && a.g==b.g && a.b==b.b; }
constexpr bool valid(Rect r) {
    return r.x >= 0 && r.y >= 0 && r.w > 0 && r.h > 0 && r.x <= width && r.y <= height &&
           r.w <= width-r.x && r.h <= height-r.y;
}
constexpr bool contains(Rect r,int x,int y) {
    return valid(r) && x>=r.x && y>=r.y && x-r.x<r.w && y-r.y<r.h;
}
constexpr bool overlaps(Rect a,Rect b) {
    return valid(a)&&valid(b)&&a.x<b.x+b.w&&b.x<a.x+a.w&&a.y<b.y+b.h&&b.y<a.y+a.h;
}
using Frame=std::array<Pixel,static_cast<std::size_t>(width*height)>;
void fill(Frame& frame,Rect r,Pixel color) {
    if(!valid(r)) return;
    for(int y=r.y;y<r.y+r.h;++y)for(int x=r.x;x<r.x+r.w;++x)
        frame[static_cast<std::size_t>(y*width+x)]=color;
}
constexpr Rect target{2,2,18,7}, glyphs{5,4,9,2}, help{2,10,22,2}, help_wrong{4,4,22,2};
Frame render(bool selected,bool hide_label,bool overlap_help) {
    Frame frame{};frame.fill(paper); fill(frame,target,swatch);
    // Label visibility is independent from the selected appearance.
    if(!selected || !hide_label) fill(frame,glyphs,ink);
    fill(frame,overlap_help?help_wrong:help,caption);
    return frame;
}
struct Evidence { bool hit, declared_geometry, visible_label; };
Evidence inspect(const Frame& frame,Rect help_area,int click_x,int click_y) {
    const bool hit=contains(target,click_x,click_y);
    const bool geometry=valid(target)&&valid(glyphs)&&valid(help_area)&&!overlaps(target,help_area);
    bool label=true;
    for(int y=glyphs.y;y<glyphs.y+glyphs.h;++y)for(int x=glyphs.x;x<glyphs.x+glyphs.w;++x)
        if(!eq(frame[static_cast<std::size_t>(y*width+x)],ink)) label=false;
    return {hit,geometry,label};
}
int main() {
    unsigned checks=0,failed=0;
    const auto check=[&](bool ok,std::string_view label){++checks;if(!ok){++failed;std::cerr<<"FAIL: "<<label<<'\n';}};
    for(bool selected:{false,true}) for(bool hidden:{false,true}) for(bool overlap:{false,true}) {
        const auto frame=render(selected,hidden,overlap);
        const auto e=inspect(frame,overlap?help_wrong:help,3,3);
        check(e.hit,"click remains valid for every visual state");
        check(e.declared_geometry==!overlap,"help geometry intersects swatch only in overlap case");
        check(e.visible_label==(!overlap&&(!selected||!hidden)),"label pixels agree with visible state and later draws");
        check(!inspect(frame,overlap?help_wrong:help,25,15).hit,"outside click refused");
    }
    check(!valid({-1,0,2,2}),"negative origin");
    check(!valid({0,0,0,2}),"zero extent");
    check(!valid({31,0,2,2}),"out of bounds");
    check(!overlaps({0,0,2,2},{2,0,2,2}),"touching edges are disjoint");
    std::cout<<"Visible evidence: "<<checks<<" checks, "<<failed<<" failures\n";
    return failed?1:0;
}
