#include "dispatch.hpp"
#include "fixture.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <random>
#include <sys/resource.h>

using namespace r14;
using Clock=std::chrono::steady_clock;
static long long ns(Clock::time_point start) {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-start).count();
}
int main(int argc,char** argv) {
    if (argc!=2) return 2;
    int c=std::stoi(argv[1]);
    if (c<0 || c>=6) return 2;
    const Image src=source(c);
    const Tables lut=functions(c);
    Image out(N);
    std::cout<<"case,phase,round,slot,method,init_ns,t1_ns,t8_ns,t32_ns,updated,bytes,rss_kib,load1\n";
    auto run=[&](int m,int round,int slot,const char* phase) {
        double load=-1;
        std::ifstream("/proc/loadavg")>>load;
        int updated=0;
        long long t1=0,t8=0;
        const auto start=Clock::now();
        Job job(Policy(m),src,lut,out);
        asm volatile("" : : "r"(out.data()) : "memory");
        auto init=ns(start);
        for (int t=1;t<=32;++t) {
            updated+=job.step(t%16);
            asm volatile("" : : "r"(out.data()) : "memory");
            if (t==1) t1=ns(start);
            if (t==8) t8=ns(start);
        }
        auto t32=ns(start);
        rusage usage{};
        getrusage(RUSAGE_SELF,&usage);
        std::cout<<cases[c]<<','<<phase<<','<<round<<','<<slot<<','<<names14[m]<<','
                 <<init<<','<<t1<<','<<t8<<','<<t32<<','<<updated<<','<<job.bytes()
                 <<','<<usage.ru_maxrss<<','<<load<<std::endl;
    };
    run(Witness,-1,0,"warm");
    for (int i=0;i<30;++i) {
        run(Witness,i,0,"aa");
        run(Witness,i,1,"aa");
    }
    std::mt19937 rng(0);
    std::array<int,Total> order{Always,Lazy,Guard,Range,Witness};
    for (int i=0;i<30;++i) {
        if (i%2==0) std::shuffle(order.begin(),order.end(),rng);
        else std::reverse(order.begin(),order.end());
        for (int j=0;j<Total;++j) run(order[j],i,j,"paired");
    }
}
