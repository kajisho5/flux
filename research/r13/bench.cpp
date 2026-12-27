#include "model.hpp"
#include <chrono>
#include <iostream>
#include <random>
#include <sys/resource.h>

using namespace flux;
using Clock = std::chrono::steady_clock;
long long elapsed(Clock::time_point start) {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-start).count();
}

// Make the complete result observable without a second full image scan.
inline void expose(const Byte* buffer) {
    asm volatile("" : : "r"(buffer) : "memory");
}

int main(int argc, char** argv) {
    if (argc!=5) return 2;
    const int k=std::stoi(argv[1]), kind=std::stoi(argv[2]);
    const int global=std::stoi(argv[3]), cycle=std::stoi(argv[4]);
    if ((k!=4 && k!=16 && k!=64) || kind<0 || kind>2 || global<0 ||
        global>1 || (cycle!=2 && cycle!=k)) return 2;
    const auto in=input(kind);
    const auto tables=presets(k,global);
    Image out(N);
    std::cout << "k,input,global,cycle,phase,round,slot,method,init_ns,t1_ns,t8_ns,t64_ns,t256_ns,updated,bytes,process_peak_kib\n";
    auto run=[&](int m, int round, int slot, const char* phase) {
        std::array<long long,4> times{};
        int updated=0;
        const auto start=Clock::now();
        Session session(Method(m),in,tables,out);
        expose(session.data());
        auto init=elapsed(start);
        int j=0;
        for (int step=1;step<=256;++step) {
            updated+=session.apply(step%cycle);
            expose(session.data());
            if (step==1 || step==8 || step==64 || step==256)
                times[j++]=elapsed(start);
        }
        rusage usage{};
        getrusage(RUSAGE_SELF,&usage);
        std::cout << k << ',' << kind << ',' << global << ',' << cycle << ','
                  << phase << ',' << round << ',' << slot << ',' << names[m] << ',' << init;
        for (auto v:times) std::cout << ',' << v;
        std::cout << ',' << updated << ',' << session.bytes() << ',' << usage.ru_maxrss << std::endl;
    };

    // Adjacent H1/H1 runs before the paired comparisons. One untimed-for-analysis warm-up.
    run(Label,-1,0,"warm");
    for (int r=0;r<30;++r) {
        run(Label,r,0,"aa");
        run(Label,r,1,"aa");
    }
    std::mt19937 rng(0);
    std::array<int,Count> order{Full,Set,SetLazy,Pair,PairLazy,Label,Copy,View};
    for (int r=0;r<30;++r) {
        if (r%2==0) std::shuffle(order.begin(),order.end(),rng);
        else std::reverse(order.begin(),order.end());
        for (int slot=0;slot<Count;++slot) run(order[slot],r,slot,"paired");
    }
}
