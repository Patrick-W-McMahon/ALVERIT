#define main original_example_main
#include "checked-pixel-offset.cpp"
#undef main
#include <iostream>
#include <array>
__extension__ typedef unsigned __int128 U128;
int main(){
 using namespace alverit;
 using S=std::size_t;
 const auto m=(std::numeric_limits<S>::max)();
 unsigned n=0;
 auto check=[&](S w,S h,S x,S y,S row,S cap){
   S output=17;
   U128 total=U128(row)*h, within=U128(y)*row+U128(x)*4;
   bool want=w>=1&&w<=4096&&h>=1&&h<=4096&&x<w&&y<h&&U128(row)>=U128(w)*4&&row!=m&&total<=cap&&within+4<=cap;
   bool got=checked_pixel_offset_rgba(w,h,x,y,row,cap,output);
   if(got!=want||(got?U128(output)!=within:output!=17)) return false;
   ++n;return true;
 };
 for(S w=0;w<=24;++w)for(S h=0;h<=20;++h)
 for(S x=0;x<=w+1;++x)for(S y=0;y<=h+1;++y){
   for(S row: {S(0),w*4,w*4+7}){
     const S total=row*h;
     for(S cap: {S(0),total,total+1,total?total-1:S(0)})
       if(!check(w,h,x,y,row,cap)) return 1;
   }
 }
 for(S w: {S(0),S(1),S(4096),S(4097),m})
 for(S h: {S(0),S(1),S(2),S(4096),m})
 for(S x: {S(0),S(4095),m})for(S y: {S(0),S(1),S(4095),m})
 for(S row: {S(0),S(4),S(16384),m/2,m-1,m})
 for(S cap: {S(0),S(4),S(67108864),m-1,m}) if(!check(w,h,x,y,row,cap)) return 2;
 if(original_example_main()!=0) return 3;
 std::cout<<n<<" numeric layout reference cases passed\n";
}
