#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <span>
#include <string_view>

namespace example {
using std::string_view;
constexpr std::size_t cap=32, max_name=64;
struct Capability { string_view name; std::uint16_t major, minor; };
enum class Status { ready, malformed, duplicate, too_many, missing, incompatible };
enum class Table { none, required, available };
struct Result { Status status; std::size_t index; Table table=Table::none; };
constexpr bool valid(Capability c) noexcept {
    if(c.name.empty() || c.name.size()>max_name || c.major==0) return false;
    for(char ch:c.name) if(!((ch>='a'&&ch<='z') || (ch>='0'&&ch<='9') || ch=='.'||ch=='_')) return false;
    return true;
}
constexpr Result validate(std::span<const Capability> items) noexcept {
    if(items.size()>cap) return {Status::too_many,cap};
    for(std::size_t i=0;i<items.size();++i){
        if(!valid(items[i])) return {Status::malformed,i};
        for(std::size_t j=0;j<i;++j) if(items[i].name==items[j].name) return {Status::duplicate,i};
    }
    return {Status::ready,0};
}
// Only a compatibility check against an already trusted host inventory.
// It does not authorize or invoke the capabilities. Borrowed views remain valid
// only during this call. Major versions must match; host minor >= required minor.
constexpr Result preflight(std::span<const Capability> required,
                           std::span<const Capability> available) noexcept {
    const auto r=validate(required), a=validate(available);
    if(r.status!=Status::ready) return {r.status,r.index,Table::required};
    if(a.status!=Status::ready) return {a.status,a.index,Table::available};
    for(std::size_t i=0;i<required.size();++i){
        const auto req=required[i]; bool found=false;
        for(auto have:available){
            if(have.name!=req.name) continue;
            found=true;
            if(have.major!=req.major || have.minor<req.minor) return {Status::incompatible,i,Table::required};
            break;
        }
        if(!found) return {Status::missing,i,Table::required};
    }
    return {Status::ready,0};
}
} // namespace example

int main() {
    using namespace example;
    unsigned checks=0, failures=0;
    auto check=[&](bool ok){++checks;if(!ok)++failures;};
    constexpr std::array<Capability,4> names{{{"sprite.bind",1,2},{"audio.play",1,0},{"state.read",2,1},{"layout.scroll",1,4}}};
    // Independent exhaustive subset oracle. Order of both sets is varied.
    for(unsigned req=0;req<16;++req) for(unsigned have=0;have<16;++have) for(unsigned flip=0;flip<4;++flip){
        std::array<Capability,4> rr{}, hh{};std::size_t rn=0,hn=0;
        std::array<unsigned,4> req_indices{};
        for(unsigned i=0;i<4;++i){
            unsigned j=(flip&1u)?3-i:i, k=(flip&2u)?3-i:i;
            if(req&(1u<<j)){req_indices[rn]=j;rr[rn++]=names[j];}
            if(have&(1u<<k))hh[hn++]=names[k];
        }
        auto got=preflight({rr.data(),rn},{hh.data(),hn});
        if((req&~have)==0)check(got.status==Status::ready);
        else {
            std::size_t missing=0;while(missing<rn&&(have&(1u<<req_indices[missing])))++missing;
            check(got.status==Status::missing && got.index==missing && got.table==Table::required);
        }
    }
    for(unsigned major=1;major<=3;++major) for(unsigned minor=0;minor<6;++minor){
        std::array<Capability,1> required{{{"sprite.bind",2,3}}}, token{{{"sprite.bind",static_cast<std::uint16_t>(major),static_cast<std::uint16_t>(minor)}}};
        check(preflight(required,token).status==((major==2&&minor>=3)?Status::ready:Status::incompatible));
    }
    std::array<Capability,2> duplicate{{names[0],names[0]}};
    auto dr=preflight(duplicate,names), da=preflight(names,duplicate);
    check(dr.status==Status::duplicate&&dr.index==1&&dr.table==Table::required);
    check(da.status==Status::duplicate&&da.index==1&&da.table==Table::available);
    constexpr std::array<Capability,1> bad{{{"../unknown",1,0}}}, bad_version{{{"valid",0,9}}};
    check(preflight(bad,names).status==Status::malformed);
    check(preflight(names,bad_version).status==Status::malformed);
    std::array<Capability,33> too_many{}; check(preflight(too_many,names).status==Status::too_many);
    check(preflight(names,too_many).status==Status::too_many);
    constexpr std::array<char,65> long_name=[] {std::array<char,65> a{};a.fill('a');return a;}();
    const std::array<Capability,1> edge_name{{{string_view(long_name.data(),64),1,0}}}, oversize{{{string_view(long_name.data(),65),1,0}}};
    check(preflight(edge_name,edge_name).status==Status::ready);
    check(preflight(oversize,edge_name).status==Status::malformed);
    const std::array<Capability,1> nul{{{string_view("a\0b",3),1,0}}}, utf8{{{"\xC3\xA9",1,0}}};
    check(preflight(nul,names).status==Status::malformed);
    check(preflight(names,utf8).status==Status::malformed);
    std::array<std::array<char,3>,32> key_names{}; std::array<Capability,32> exact{};
    for(unsigned i=0;i<32;++i){key_names[i]={'k',char('a'+i/26),char('a'+i%26)};exact[i]={string_view(key_names[i].data(),3),1,0};}
    check(preflight(exact,exact).status==Status::ready);
    auto both=preflight(duplicate,bad);check(both.status==Status::duplicate&&both.table==Table::required);
    std::printf("%u checks, %u failures\n",checks,failures);return failures?1:0;
}
