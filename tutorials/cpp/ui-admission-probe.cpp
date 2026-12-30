#include <algorithm>
#include <array>
#include <iostream>
#include <limits>
#include <vector>
#define main list_example_main
#include "bounded-list-window.cpp"
#undef main
#define main clip_example_main
#include "checked-rectangle-clip.cpp"
#undef main
#include "bounded-id-label.cpp"

int main() {
    using namespace alverit;
    std::size_t ranges=0,rectangles=0,ids=0,extra=0;
    if(list_example_main()!=0||clip_example_main()!=0||!BoundedIdLabelCaseChecks())return 1;
    for(std::size_t total=0;total<=32;++total)
      for(std::size_t first=0;first<=total+1;++first)
        for(std::size_t count=0;count<=33;++count){
            const std::size_t requested=count==33?(std::numeric_limits<std::size_t>::max)():count;
            VisibleRange out{77,88};
            const bool ok=compute_visible_range(total,first,requested,out);
            if(first>total){if(ok||out.begin!=77||out.end!=88)return 2;}
            else{
                std::size_t expected=first;
                for(std::size_t i=first;i<total&&i-first<requested;++i)++expected;
                if(!ok||out.begin!=first||out.end!=expected)return 3;
            }
            ++ranges;
        }
    for(const auto total:{std::size_t{4097},(std::numeric_limits<std::size_t>::max)()}){
        VisibleRange r{7,8};if(compute_visible_range(total,0,0,r)||r.begin!=7||r.end!=8)return 4;++extra;
    }

    std::vector<Rect> all;
    for(int l=0;l<=3;++l)for(int r=l;r<=3;++r)
      for(int t=0;t<=3;++t)for(int b=t;b<=3;++b) all.push_back({l,t,r,b});
    auto contains=[](Rect r,int x,int y){return r.left<=x&&x<r.right&&r.top<=y&&y<r.bottom;};
    for(auto a:all)for(auto b:all){
        Rect out{9,9,9,9};
        if(!intersect_checked_half_open(a,b,out))return 5;
        bool any=false;
        for(int y=0;y<3;++y)for(int x=0;x<3;++x){
            const bool expected=contains(a,x,y)&&contains(b,x,y);
            if(contains(out,x,y)!=expected)return 6;
            any=any||expected;
        }
        if(!any&&!same_rect(out,kCanonicalEmpty))return 7;
        ++rectangles;
    }
    for(auto malformed:{Rect{-1,0,2,2},Rect{0,0,4097,2},Rect{2,0,1,2},Rect{0,2,2,1},Rect{0,0,(std::numeric_limits<int>::max)(),2}}){
        Rect r{7,8,9,10};if(intersect_checked_half_open(malformed,Rect{0,0,2,2},r)||!same_rect(r,{7,8,9,10}))return 8;++extra;
    }

    for(unsigned i=0;i<256;++i){
        std::array<char,65> out;out.fill('Z');const auto old=out;std::size_t len=99;
        const char c=static_cast<char>(static_cast<unsigned char>(i));
        const bool expected=(i>=65&&i<=90)||(i>=97&&i<=122)||(i>=48&&i<=57)||i==95||i==45;
        const bool ok=TryWriteBoundedIdLabel(std::string_view(&c,1),1,out,len);
        if(ok!=expected)return 9;
        if(ok){
            if(len!=1||out[0]!=c||std::any_of(out.begin()+1,out.end(),[](char a){return a!=0;}))return 10;
        }else if(out!=old||len!=99)return 11;
        ++ids;
    }
    std::array<char,65> alias{};alias[0]='A';alias[1]='B';std::size_t len=99;
    if(!TryWriteBoundedIdLabel(std::string_view(alias.data(),2),2,alias,len)||len!=2||alias[0]!='A'||alias[1]!='B'||alias[2]!=0)return 12;
    ++extra;
    std::cout<<"PASS original 3 routines; range="<<ranges<<", rectangle="<<rectangles<<", id="<<ids<<", additional="<<extra<<'\n';
    return ranges==20196&&rectangles==10000&&ids==256&&extra==8?0:13;
}
