#define main original_fixture_main
#include "completion-policy-fixture.cpp"
#undef main
#include <cstdint>
int main() {
 std::uint64_t total=0, accepted=0, refused=0, deadline=0, hold=0, pending=0;
 for(int a=0;a<3;++a)for(int r=0;r<5;++r)for(int e=0;e<3;++e)
 for(int m=0;m<4;++m)for(int p=0;p<4;++p)for(int l=0;l<4;++l)
 for(int reason=0;reason<5;++reason)for(int expired=0;expired<2;++expired)
 for(int code=0;code<4;++code)for(int v:{0,7}) {
   Observation x{Admission(a),Root(r),Entry(e),Members(m),Pipes(p),Release(l),
                  Reason(reason),expired!=0,ExitCodeEvidence(code),v};
   auto out=classify(x); ++total;
   const bool known=x.root==Root::exited && x.code_evidence==ExitCodeEvidence::known;
   if(out.deadline_missed!=x.expired || out.code_evidence!=x.code_evidence ||
      bool(out.observed_root_code)!=known || (known && *out.observed_root_code!=v)) return 1;
   switch(out.decision){
   case Decision::root_exit_verified:
     ++accepted;
     if(x.admission!=Admission::admitted || x.root!=Root::exited ||
        x.entry!=Entry::resumed || x.members!=Members::zero_confirmed ||
        x.pipes!=Pipes::joined || x.release!=Release::closed_confirmed ||
        x.reason!=Reason::none || x.expired || !known || out.cleanup!=Cleanup::verified) return 2;
     break;
   case Decision::refused_start:
     ++refused;
     if(out.cleanup!=Cleanup::verified || x.entry!=Entry::not_resumed ||
        x.reason!=Reason::start_failure || x.admission==Admission::unknown) return 3;
     break;
   case Decision::deadline_settled:
     ++deadline;
     if(!x.expired || out.cleanup!=Cleanup::verified ||
        (x.reason!=Reason::deadline && x.reason!=Reason::none) ||
        x.admission==Admission::unknown) return 4;
     break;
   case Decision::hold: ++hold; break;
   case Decision::pending:
     ++pending;
     if(x.expired || x.reason!=Reason::none || out.cleanup!=Cleanup::unverified) return 5;
     break;
   }
 }
 std::cout<<"TOTAL "<<total<<" synthetic observations; verified root="<<accepted<<", refused="<<refused<<", deadline="<<deadline<<", hold="<<hold<<", pending="<<pending<<"\n";
 return accepted==2 && total==230400 ? 0:6;
}
