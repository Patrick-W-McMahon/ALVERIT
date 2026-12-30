#define main original_example_main
#include "bounded-grid-cell.cpp"
#undef main
#include <iostream>
#include <limits>
int main() {
 unsigned verified=0;
 using alverit::GridCell; using alverit::TryIndexToGridCell;
 auto check=[&](unsigned count,unsigned cols,unsigned slot,bool want,unsigned row=0,unsigned col=0) {
   GridCell c{60000,60001}; bool got=TryIndexToGridCell(count,cols,slot,c);
   if(got!=want || (got ? (c.row!=row||c.column!=col):(c.row!=60000||c.column!=60001))) return false;
   ++verified; return true;
 };
 for(unsigned cols=1;cols<=64;++cols) {
   unsigned row=0,col=0;
   for(unsigned slot=0;slot<4096;++slot){
     if(!check(4096,cols,slot,true,row,col) || !check(slot+1,cols,slot,true,row,col) || !check(slot,cols,slot,false)) return 1;
     if(++col==cols){col=0;++row;}
   }
 }
 const unsigned bad=std::numeric_limits<unsigned>::max();
 for(unsigned n: {0u,1u,32u,4096u,4097u,bad})
 for(unsigned c: {0u,1u,2u,64u,65u,bad})
 for(unsigned i: {0u,1u,31u,4095u,4096u,bad}) {
   bool ok=n>=1&&n<=4096&&c>=1&&c<=64&&i<n;
   if(!check(n,c,i,ok,ok?i/c:0,ok?i%c:0)) return 2;
 }
 GridCell uninitialized;
 if(!TryIndexToGridCell(1,1,0,uninitialized)||uninitialized.row!=0||uninitialized.column!=0) return 3;
 ++verified;
 if(original_example_main()!=0) return 4;
 std::cout<<verified<<" independent checks plus original fixture passed\n";
}
