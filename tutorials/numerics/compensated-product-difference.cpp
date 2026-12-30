#include <array>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>

// Small teaching example restricted to exactly represented integer factors.
// A bounded product of two such factors cannot overflow binary64. The goal is
// to preserve a small difference between two separately rounded large products.
namespace example {
constexpr double bound = 4503599627370496.0; // 2^52
bool difference(double a, double b, double c, double d, double& out) {
    for (double f : {a,b,c,d}) {
        if (!std::isfinite(f) || std::abs(f) > bound || std::trunc(f) != f)
            return false;
    }
    const double p = c*d;
    const double residual = std::fma(a,b,-p);
    const double correction = std::fma(-c,d,p);
    const double result = residual + correction;
    if (!std::isfinite(result)) return false;
    out = result;
    return true;
}
}

// Independent exact integer reference, not the same floating-point algorithm.
// GCC/Clang extension only in this teaching fixture, not in the helper above.
__extension__ typedef __int128 I128;
int main() {
    using example::difference;
    unsigned passed=0, checks=0;
    auto expect=[&](bool ok){++checks;if(ok)++passed;};
    auto check=[&](std::int64_t a,std::int64_t b,std::int64_t c,std::int64_t d,bool exact){
        const I128 ref=I128(a)*I128(b)-I128(c)*I128(d);
        const double rounded=static_cast<double>(ref);
        double result=12345;
        bool ok=difference(double(a),double(b),double(c),double(d),result);
        // Correct rounding is not claimed for arbitrary products. Permit one
        // representable adjacent value for broad comparisons; demand exact
        // on the analytic cancellation family below.
        const bool matches=exact ? result==rounded :
            result>=std::nextafter(rounded,-std::numeric_limits<double>::infinity()) &&
            result<=std::nextafter(rounded,std::numeric_limits<double>::infinity());
        expect(ok&&matches);
    };
    for(std::int64_t n=(1LL<<23);n<(1LL<<23)+1024;++n){
        const auto a=(n+1)*(n+1), b=n+4, c=n, d=(n+3)*(n+3);
        check(a,b,c,d,true); // algebraic difference is exactly 4
        check(c,d,a,b,true); // -4
        check(-a,b,-c,d,true); // -4
        check(a,b,a,b,true); // 0
    }
    // Confirm the teaching discriminator on this build (volatile stops the
    // compiler contracting the naive two rounded products into an FMA).
    {
        const double n=double(1LL<<23);
        volatile double left=(n+1)*(n+1)*(n+4);
        volatile double right=n*(n+3)*(n+3);
        double out=0;
        expect(left-right==0 && difference((n+1)*(n+1),n+4,n,(n+3)*(n+3),out) && out==4);
    }
    std::uint64_t state=0x9e3779b97f4a7c15ULL;
    auto next=[&](){state=state*6364136223846793005ULL+1442695040888963407ULL;
        return std::int64_t((state>>12)&((1ULL<<52)-1))-(1LL<<51);};
    for(unsigned i=0;i<4096;++i){auto a=next(),b=next(),c=next(),d=next();check(a,b,c,d,false);}
    // Reject inputs outside the intentionally narrow teaching domain without
    // changing the caller's output.
    for(double invalid:{std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity(),-std::numeric_limits<double>::infinity(),example::bound+1,-example::bound-1,0.5}){
        for(unsigned k=0;k<4;++k){std::array<double,4> args{1,2,3,4};args[k]=invalid;double out=12345;
            expect(!difference(args[0],args[1],args[2],args[3],out)&&out==12345);}
    }
    std::cout<<passed<<'/'<<checks<<" product difference checks\n";
    return passed==checks&&checks==8217?0:1;
}
