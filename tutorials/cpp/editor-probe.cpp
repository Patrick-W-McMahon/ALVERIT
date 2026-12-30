#define main drag_original_main
#include "editor-drag-delta-v2.cpp"
#undef main
#define main zoom_original_main
#include "editor-zoom-index-v2.cpp"
#undef main
#define main selection_original_main
#include "editor-selection-index-v2.cpp"
#undef main
#include <iostream>
#include <algorithm>
#include <array>
int main(){
 using I=std::int32_t;using W=std::int64_t;
 const I mn=(std::numeric_limits<I>::min)(),mx=(std::numeric_limits<I>::max)();
 unsigned drag=0,zoom=0,sel=0;
 auto check_drag=[&](I a,I b,I cap){
  I out=4444;
  bool ok=ComputeEditorDragDelta(a,b,cap,&out);
  if(cap<0){ if(ok||out!=4444)return false; }
  else {
    W diff=W(b)-W(a);W expect=std::min<W>(W(cap),std::max<W>(-W(cap),diff));
    if(!ok||out!=expect)return false;
  }
  ++drag;return true;
 };
 for(I a=-128;a<=128;++a)for(I b=-128;b<=128;++b)
 for(I cap:{I(-1),I(0),I(1),I(7),I(150),mx})if(!check_drag(a,b,cap))return 1;
 for(I a:{mn,mn+1,I(-1),I(0),I(1),mx-1,mx})
 for(I b:{mn,mn+1,I(-1),I(0),I(1),mx-1,mx})
 for(I cap:{mn,I(-1),I(0),I(1),mx-1,mx})if(!check_drag(a,b,cap))return 2;
 auto check_zoom=[&](I a,I delta){
  I out=4444;bool ok=StepEditorZoomIndex(a,delta,&out);
  if(a<0||a>15){if(ok||out!=4444)return false;}
  else {I expect=delta>15-a?15:(delta< -a?0:a+delta);if(!ok||out!=expect)return false;}
  ++zoom;return true;
 };
 for(I a=-3;a<=18;++a)for(I delta=-4096;delta<=4096;++delta)if(!check_zoom(a,delta))return 3;
 for(I a:{mn,I(-1),I(0),I(8),I(15),I(16),mx})
 for(I delta:{mn,mn+1,I(-1),I(0),I(1),mx-1,mx})if(!check_zoom(a,delta))return 4;
 auto check_selection=[&](I a,I b,I sentinel,I index){
  I out=4444;bool ok=StabilizeEditorSelectionIndex(a,b,sentinel,index,&out);
  if(a<0||a>4096||b<0||b>4096||sentinel!=-1){if(ok||out!=4444)return false;}
  else {I smaller=std::min(a,b);I expect=(index>=0&&index<smaller)?index:-1;if(!ok||out!=expect)return false;}
  ++sel;return true;
 };
 for(I a=-1;a<=50;++a)for(I b=-1;b<=50;++b)for(I index=-2;index<=52;++index)
 for(I sentinel:{I(-1),I(0)})if(!check_selection(a,b,sentinel,index))return 5;
 for(I a:{mn,I(-1),I(0),I(1),I(4095),I(4096),I(4097),mx})
 for(I b:{mn,I(-1),I(0),I(1),I(4095),I(4096),I(4097),mx})
 for(I index:{mn,I(-1),I(0),I(1),I(4095),I(4096),mx})
 for(I sentinel:{mn,I(-1),I(0),mx})if(!check_selection(a,b,sentinel,index))return 6;
 if(drag_original_main()!=0||zoom_original_main()!=0||selection_original_main()!=0)return 7;
 std::cout<<drag<<" drag, "<<zoom<<" zoom, "<<sel<<" selection reference checks plus original fixtures passed\n";
}
