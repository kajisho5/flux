#include "dispatch.hpp"
#include "fixture.hpp"
#include <iostream>
#include <random>

using namespace r14;
static int checks=0;
static void require(bool ok) {
    if (!ok) throw std::logic_error("invariant failed");
}
static void compare(const Image& image,const Image& oracle,int m,int p) {
    if (image!=oracle) {
        auto i=std::mismatch(image.begin(),image.end(),oracle.begin()).first-image.begin();
        std::cerr<<"method="<<names14[m]<<" preset="<<p<<" pixel="<<i
                 <<" expected="<<int(oracle[i])<<" got="<<int(image[i])<<"\n";
        throw std::runtime_error("output mismatch");
    }
    ++checks;
}
static void trial(const Image& src,const Tables& tables,const std::vector<int>& requests) {
    std::vector<Image> oracle;
    for (const auto& f:tables) oracle.push_back(reference(src,f));
    for (int m=0;m<Total;++m) {
        Image out(N,199);
        Job job(Policy(m),src,tables,out);
        compare(out,oracle[0],m,0);
        for (int p:requests) {
            job.step(p);
            compare(out,oracle[p],m,p);
        }
        int last=requests.back();
        require(job.step(last)==0);
        try { job.step(-1); require(false); } catch (const std::out_of_range&) {}
        compare(out,oracle[last],m,last);
        job.discard();
        std::fill(out.begin(),out.end(),99);
        require(job.step(last)==blocks);
        compare(out,oracle[last],m,last);
        require(job.bytes()<1024*1024);
    }
}
int main() {
    std::vector<int> seq;
    for (int i=1;i<=32;++i) seq.push_back(i%16);
    for (int c=0;c<6;++c) {
        trial(source(c),functions(c),seq);
        std::cout<<cases[c]<<" cumulative="<<checks<<std::endl;
    }
    // Early witness at the start, a later value at the very last pixel.
    Image edge(N,211);
    edge[0]=0;
    edge[W*64-1]=4;
    edge.back()=12;
    auto t=functions(2);
    trial(edge,t,{1,2,3,0,3,2,1,0});
    // Deliberately bias the eight sampled tiles both ways.
    for (int flip=0;flip<2;++flip) {
        Image biased(N,flip?1:200);
        for (int i=0;i<8;++i)
            rows(i*blocks/8,[&](int off){std::fill_n(biased.data()+off,side,flip?200:1);});
        trial(biased,t,{1,0,2,3,4,0});
    }
    // Rebuild the entire session for new immutable inputs and table versions.
    std::mt19937 rng(7331);
    for (auto& v:edge) v=Byte(rng());
    for (int i=0;i<16;++i) {
        for (int x=0;x<256;++x) t[i][x]=Byte(x);
        for (int j=0;j<i;++j) t[i][rng()%256]=Byte(rng());
    }
    seq.clear();
    for (int i=0;i<16;++i) for (int j=i+1;j<16;++j) {
        seq.push_back(i); seq.push_back(j); seq.push_back(i);
    }
    trial(edge,t,seq);
    try { Job bad(Guard,edge,t,edge); require(false); } catch (const std::invalid_argument&) {}
    require(checks==6*35*5+(11+9+9+363)*5);
    std::cout<<"PASS full_image_checks="<<checks<<" mismatches=0\n";
}
