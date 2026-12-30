#define main original_example_main
#include "bounded-record-state.cpp"
#undef main
int main(){
 using namespace alverit;
 const auto maximum=(std::numeric_limits<std::uint32_t>::max)();
 unsigned n=0;
 for(unsigned a=0;a<256;++a) for(unsigned b=0;b<256;++b)
 for(std::uint32_t c: {0u,1u,100u,maximum-1,maximum}){
   Record in{static_cast<RecordState>(a),c};
   auto got=ApplyTransition(in,static_cast<RecordState>(b));
   ApplyStatus want=ApplyStatus::TransitionNotAllowed; unsigned dest=a; auto count=c;
   if(a>3||b>3) want=ApplyStatus::InvalidStateValue;
   else if(a==b) want=ApplyStatus::NoOp;
   else if((a==0&&(b==1||b==3)) || (a==1&&(b==2||b==3))){
      if(c==maximum) want=ApplyStatus::CounterAtMaximum;
      else {want=ApplyStatus::Applied;dest=b;++count;}
   }
   if(got.status!=want||static_cast<unsigned>(got.record.state)!=dest||got.record.transition_count!=count) return 1;
   ++n;
 }
 if(original_example_main()!=0) return 2;
 std::cout<<n<<" complete enum/counter reference combinations passed\n";
}
