#include "model.hpp"
#include <iostream>
#include <random>
using namespace flux;

static long checks;
void require(bool ok) {
    if (!ok) throw std::logic_error("failed invariant");
}
void check(const Session& s, const Image& oracle, int step) {
    auto [at, actual] = std::mismatch(oracle.begin(), oracle.end(), s.data());
    if (at!=oracle.end()) {
        std::cerr << "step=" << step << " pixel=" << at-oracle.begin()
                  << " want=" << int(*at) << " got=" << int(*actual) << '\n';
        throw std::logic_error("mismatch");
    }
    ++checks;
}
void lifecycle() {
    std::mt19937 rng(123);
    auto src = input(0);
    for (auto& x:src) x=Byte(rng());
    auto tables=presets(16,true);
    for (int epoch=0; epoch<3; ++epoch) {
        if (epoch==1) std::fill(src.begin(),src.end(),17);
        if (epoch==2) {
            for (auto& f:tables) for (auto& x:f) x=Byte(rng());
            tables[3]=tables[1];
        }
        for (int m=0;m<Count;++m) {
            Image out(N);
            Session s(Method(m),src,tables,out);
            check(s,reference(src,tables[0]),0);
            require(s.apply(0)==0);
            if (epoch==0 && m>=Set && m<=Label) {
                try { s.apply(1,1); require(false); }
                catch(const std::runtime_error&) {}
                try { (void)s.data(); require(false); }
                catch(const std::logic_error& e) {
                    require(std::string(e.what())=="no committed output");
                }
            }
            int p=0;
            for (int i=1;i<=24;++i) {
                // While hidden, the host coalesces edits without calling apply.
                p = i<4 ? i : int(rng()%16);
                if (i==9) { s.discard(); std::fill(out.begin(),out.end(),0); }
                s.apply(p);
                check(s,reference(src,tables[p]),i);
            }
            try { s.apply(16); require(false); }
            catch(const std::out_of_range&) {}
            check(s,reference(src,tables[p]),25);
        }
    }
}

int main() {
    const auto sample=presets(16,false);
    require(sample[0][0]==1 && sample[0][3]==2 && sample[0][4]==4 &&
            sample[1][4]==5 && sample[15][63]==62 && sample[15][255]==255);
    lifecycle();
    std::cout << "lifecycle=" << checks << std::endl;
    for (int k:{16,4,64}) for (int kind:{0,1,2}) for (bool global:{false,true}) {
        auto in=input(kind);
        auto tables=presets(k,global);
        std::vector<Image> expected;
        for (const auto& f:tables) expected.push_back(reference(in,f));
        for (int cycle:{k,2}) for (int m=0;m<Count;++m) {
            Image out(N);
            Session s(Method(m),in,tables,out);
            check(s,expected[0],0);
            for (int i=1;i<=256;++i) {
                s.apply(i%cycle);
                check(s,expected[i%cycle],i);
            }
        }
        std::cout << "k=" << k << " input=" << kind << " global=" << global
                  << " cumulative_checks=" << checks << std::endl;
    }
    require(checks==624+36*Count*257);
    std::cout << "PASS mismatches=0\n";
}
