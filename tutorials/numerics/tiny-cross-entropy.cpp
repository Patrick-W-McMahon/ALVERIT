#include <array>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <limits>

namespace example {
struct PairLoss {
    float loss, grad0, grad1;
};

// Two finite float logits, one categorical target, float outputs.
// No allocation. All failures preserve out. Normal IEEE-style arithmetic
// on the tested target is assumed; do not compile with unsafe fast-math.
bool cross_entropy2(float a, float b, unsigned target, PairLoss& out) {
    if (!std::isfinite(a) || !std::isfinite(b) || target > 1) return false;
    const std::array<double,2> x{double(a),double(b)};
    const unsigned peak=x[0]>=x[1]?0U:1U, other=1U-peak;
    const double w=std::exp(x[other]-x[peak]); // shift in double
    const double log_z=std::log1p(w); // exclude the peak's exact 1
    const double loss=(x[peak]-x[target])+log_z;
    const double p_other=w/(1.0+w);
    const double p_peak=1.0/(1.0+w);
    std::array<double,2> g{};
    if (target==peak) {
        g[peak]=-p_other; // never subtract a rounded probability from 1
        g[other]=p_other;
    } else {
        g[peak]=p_peak;
        g[other]=-p_peak;
    }
    if (!std::isfinite(loss) || loss>double((std::numeric_limits<float>::max)())) return false;
    const PairLoss draft{float(loss),float(g[0]),float(g[1])};
    out=draft;
    return true;
}
} // namespace example

int main() {
    using namespace example;
    unsigned checks=0,passed=0;
    auto verify=[&](bool valid,const char* why){
        ++checks;
        if(valid)++passed;
        else std::cerr<<"FAIL "<<why<<'\n';
    };
    const auto is_sentinel=[](PairLoss r){return r.loss==7&&r.grad0==8&&r.grad1==9;};
    const auto max=(std::numeric_limits<float>::max)();
    const auto nan=std::numeric_limits<float>::quiet_NaN();
    const auto inf=std::numeric_limits<float>::infinity();
    const auto near=[](float actual,float expected) {
        return std::isfinite(actual)&&
          std::abs(double(actual)-double(expected))<=1e-6*std::abs(double(expected))+double(std::numeric_limits<float>::denorm_min());
    };

    // Independent target-centered long-double reference. The logistic
    // wrong-target probability is the negative target gradient magnitude.
    const std::array<float,8> values{-max,-100.F,-40.F,-1.F,0.F,1.F,40.F,max};
    for(float a:values)for(float b:values)for(unsigned target=0;target<2;++target) {
        const long double d=target==0?static_cast<long double>(a)-b:static_cast<long double>(b)-a;
        const long double w=std::exp(-std::abs(d));
        const long double expected_loss=std::log1p(w)+(d<0?-d:0);
        const long double wrong=d>=0?w/(1+w):1/(1+w);
        PairLoss out{7,8,9};
        const bool ok=cross_entropy2(a,b,target,out);
        if(expected_loss>max)verify(!ok&&is_sentinel(out),"unrepresentable result rollback");
        else {
            const float ga=float(target==0?-wrong:wrong);
            const float gb=-ga;
            verify(ok&&near(out.loss,float(expected_loss))&&near(out.grad0,ga)&&near(out.grad1,gb),"independent reference");
        }
    }

    // For near certainty, check against an independent series approximation
    // for log(1+w) and w/(1+w). Their w^3 error is negligible at these gaps.
    for(float gap:{40.F,80.F,100.F}) {
        const long double w=std::exp(-static_cast<long double>(gap));
        const float ref_loss=float(w-w*w/2);
        const float ref_wrong=float(w-w*w);
        PairLoss out{7,8,9};
        verify(ref_loss>0 && ref_wrong>0 && cross_entropy2(0,-gap,0,out) &&
               out.loss>0 && out.grad0<0 && out.grad1>0 &&
               near(out.loss,ref_loss)&&near(out.grad0,-ref_wrong)&&near(out.grad1,ref_wrong),
               "tiny representable positive loss and target complement");
        verify(cross_entropy2(-gap,0,1,out)&&out.loss>0&&out.grad1<0&&out.grad0>0,
               "opposite target position");
    }
    PairLoss out{7,8,9};
    verify(cross_entropy2(0,-110,0,out)&&out.loss==0&&out.grad0==0&&out.grad1==0,
           "documented float underflow");
    verify(cross_entropy2(1000,1001,0,out)&&out.loss>1&&out.grad0<0&&out.grad1>0,"shift avoids exp overflow");
    out={7,8,9};
    verify(!cross_entropy2(max,-max,1,out)&&is_sentinel(out),"wrong vast target overflow rollback");
    verify(!cross_entropy2(nan,0,0,out)&&is_sentinel(out),"NaN refusal");
    verify(!cross_entropy2(0,inf,0,out)&&is_sentinel(out),"infinity refusal");
    verify(!cross_entropy2(0,0,2,out)&&is_sentinel(out),"invalid target refusal");
    std::cout<<"TOTAL "<<passed<<'/'<<checks<<'\n';
    return passed==checks&&checks==140?0:1;
}
