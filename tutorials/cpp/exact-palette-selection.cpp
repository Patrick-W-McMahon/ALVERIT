#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>

namespace example {
struct Rgb { std::uint8_t r=0,g=0,b=0; };
struct Pixel { Rgb rgb{}; std::uint8_t alpha=0; };
struct Mapping { Rgb key{},color{}; };
constexpr bool equal(Rgb a,Rgb b) noexcept { return a.r==b.r && a.g==b.g && a.b==b.b; }
constexpr bool equal(Pixel a,Pixel b) noexcept { return equal(a.rgb,b.rgb) && a.alpha==b.alpha; }
template<std::size_t N> bool equal(const std::array<Pixel,N>& a,const std::array<Pixel,N>& b) noexcept {
    for(std::size_t i=0;i<N;++i) if(!equal(a[i],b[i])) return false;
    return true;
}
constexpr std::size_t max_pixels=8,max_keys=4;
using Image=std::array<Pixel,max_pixels>;
using Map=std::array<Mapping,max_keys>;
enum class Result { applied, too_many_pixels, too_many_keys, empty_map, duplicate_key };

// Tiny fixed-capacity educational example; caller owns original and output.
// Only declared exact RGB keys change. Transparent pixels retain all bytes.
// Rules are evaluated against the original pixel, never a previous replacement.
// Every failure leaves the existing output unchanged.
Result select(const Image& source,std::size_t pixel_count,const Map& map,
              std::size_t key_count,Image& output) noexcept {
    if(pixel_count>max_pixels) return Result::too_many_pixels;
    if(key_count>max_keys) return Result::too_many_keys;
    if(key_count==0) return Result::empty_map;
    for(std::size_t i=0;i<key_count;++i)
        for(std::size_t j=0;j<i;++j)
            if(equal(map[i].key,map[j].key)) return Result::duplicate_key;
    Image candidate=source;
    for(std::size_t i=0;i<pixel_count;++i) {
        if(source[i].alpha==0) continue;
        for(std::size_t j=0;j<key_count;++j) {
            if(equal(source[i].rgb,map[j].key)) {
                candidate[i].rgb=map[j].color;
                break;
            }
        }
    }
    output=candidate;
    return Result::applied;
}
} // namespace example

int main() {
    using namespace example;
    constexpr Rgb a{10,20,30},b{50,60,70},c{80,90,100},d{111,122,133};
    const Image original{{{a,255},{b,128},{a,0},{{10,20,31},255},{c,1},{b,255},{a,17},{c,0}}};
    const Map variant1{{{a,b},{b,c},{c,d},{d,a}}};
    const Map variant2{{{a,d},{b,a},{c,b},{d,c}}};
    unsigned total=0,failed=0;
    auto check=[&](bool yes,const char* label){++total;if(!yes){++failed;std::cerr<<"FAIL "<<label<<'\n';}else std::cout<<"PASS "<<label<<'\n';};
    Image out{};
    check(select(original,max_pixels,variant1,max_keys,out)==Result::applied,"exact pixel and rule capacity accepted");
    check(equal(out[0],Pixel{b,255}),"first key replaced once not cascaded");
    check(equal(out[1],Pixel{c,128}),"second key and partial alpha preserved");
    check(equal(out[2],original[2]),"transparent matching pixel fully unchanged");
    check(equal(out[3],original[3]),"one-channel near match unchanged");
    check(equal(out[4],Pixel{d,1}),"low alpha preserved");
    check(equal(out[7],original[7]),"second invisible match unchanged");
    const auto first=out;
    check(select(original,max_pixels,variant2,max_keys,out)==Result::applied,"second variant begins from original");
    check(equal(out[0],Pixel{d,255})&&equal(out[1],Pixel{a,128}),"variant has independent keys");
    check(select(original,max_pixels,variant1,max_keys,out)==Result::applied&&equal(out,first),"A/B/A selection has no cumulative drift");
    check(equal(original[0],Pixel{a,255})&&equal(original[1],Pixel{b,128}),"immutable input remains unchanged");
    const Map reversed{{{d,a},{c,d},{b,c},{a,b}}};
    check(select(original,max_pixels,reversed,max_keys,out)==Result::applied&&equal(out,first),"rule order does not change unique-key mapping");
    const Map duplicate{{{a,b},{a,c},{c,d},{d,a}}};
    const auto before=out;
    check(select(original,max_pixels,duplicate,max_keys,out)==Result::duplicate_key&&equal(out,before),"duplicate refuses before any destination write");
    check(select(original,max_pixels+1,variant1,max_keys,out)==Result::too_many_pixels&&equal(out,before),"over-cap pixel count refuses atomically");
    check(select(original,max_pixels,variant1,max_keys+1,out)==Result::too_many_keys&&equal(out,before),"over-cap key count refuses atomically");
    check(select(original,max_pixels,variant1,0,out)==Result::empty_map&&equal(out,before),"empty map refuses atomically");
    check(select(original,2,variant1,2,out)==Result::applied&&equal(out[2],original[2])&&equal(out[4],original[4]),"prefix selection leaves unprocessed image tail original");
    check(select(original,0,variant1,max_keys,out)==Result::applied&&equal(out,original),"zero active pixels produces original copy");
    Image alias=original;
    check(select(alias,max_pixels,variant1,max_keys,alias)==Result::applied&&equal(alias,first),"same-object call safe within one transaction");
    // Keep a separate original for future selections; same-object apply is not a palette store.
    check(equal(out,original),"independent destination unchanged by other selection");
    std::cout<<"TOTAL "<<total-failed<<'/'<<total<<'\n';return failed?1:0;
}
