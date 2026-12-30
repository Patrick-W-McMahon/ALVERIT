#define main original_example_main
#include "deterministic-candidate-tie.cpp"
#undef main
#include <algorithm>
#include <iostream>
#include <limits>
#include <utility>
int main(){
 using namespace alverit;
 using Pair=std::pair<std::int32_t,std::size_t>;
 constexpr std::array<std::int32_t,4> values{-1,0,1,(std::numeric_limits<std::int32_t>::max)()};
 std::size_t n=0;
 for(unsigned pattern=0;pattern<512;++pattern){
  std::array<std::int32_t,8> c{};
  for(unsigned i=0;i<c.size();++i)c[i]=values[((pattern*73u)>>(2*(i%4)))&3u];
  for(unsigned mask=0;mask<256;++mask){
   std::array<bool,8> eligible{};
   for(unsigned i=0;i<eligible.size();++i)eligible[i]=(mask&(1u<<i))!=0;
   for(std::size_t count=0;count<=9;++count){
    std::array<Pair,8> valid{};std::size_t k=0;
    bool negative=false;
    if(count<=8)for(std::size_t i=0;i<count;++i)if(eligible[i]){if(c[i]<0)negative=true;else valid[k++]={c[i],i};}
    PickStatus expected=count==0||count>8?PickStatus::invalid_count:(negative?PickStatus::negative_eligible_cost:(k==0?PickStatus::no_eligible:PickStatus::ok));
    const Pair best=k?*std::min_element(valid.begin(),valid.begin()+k):Pair{};
    std::uint8_t idx=255;std::int32_t cost=-123;
    auto got=pick_smallest_eligible_cost(c,eligible,count,idx,cost);
    if(got!=expected||(got==PickStatus::ok?(idx!=best.second||cost!=best.first):(idx!=255||cost!=-123)))return 1;
    ++n;
   }
  }
 }
 if(original_example_main()!=0)return 2;
 std::cout<<n<<" deterministic selection reference cases plus original fixtures passed\n";
}
