#pragma once
#include "../r13/model.hpp"
#include <optional>

namespace r14 {
using namespace flux;
enum Policy { Always, Lazy, Guard, Range, Witness, Total };
constexpr const char* names14[]={"B0","B2L","G","Z","H2"};
constexpr int Pairs=120;

struct Change {
    Mask d{};
    std::array<int,257> prefix{};
    bool has(Byte x) const { return (d[x/64]>>(x%64))&1; }
    Change(const Table& a,const Table& b) {
        for (int x=0;x<256;++x) {
            bool diff=a[x]!=b[x];
            prefix[x+1]=prefix[x]+diff;
            if (diff) d[x/64] |= Word(1)<<(x%64);
        }
    }
};

class Job {
    Policy method;
    const Image& src;
    const Tables& lut;
    Image& dst;
    std::optional<Session> baseline;
    int current=-1;
    std::array<int,Pairs> known{};
    std::vector<Map> saved;
    std::vector<Mask> sets;
    std::vector<Byte> complete;
    std::vector<std::array<Byte,2>> bounds;

    void full(int p) {
        const auto& f=lut[p];
        for (int i=0;i<N;++i) dst[i]=f[src[i]];
    }
    void ranges() {
        bounds.resize(blocks);
        for (int t=0;t<blocks;++t) {
            Byte lo=255,hi=0;
            rows(t,[&](int off){
                for (int i=0;i<side;++i) {
                    lo=std::min(lo,src[off+i]);
                    hi=std::max(hi,src[off+i]);
                }
            });
            bounds[t]={lo,hi};
        }
    }
    bool inspect(int t,const Change& d) {
        if (complete[t]) return overlap(sets[t],d.d);
        Mask seen{};
        const int y0=t/cols*side,x0=t%cols*side;
        for (int y=y0;y<std::min(H,y0+side);++y) {
            for (int i=0;i<side;++i) {
                auto v=src[y*W+x0+i];
                // Positive evidence is enough for a redraw, never for reuse.
                if (method==Witness && d.has(v)) return true;
                seen[v/64]|=Word(1)<<(v%64);
            }
        }
        sets[t]=seen;
        complete[t]=1;
        return overlap(seen,d.d);
    }
    bool many(const Change& d) const {
        int hits=0;
        for (int i=0;i<8;++i) {
            int t=i*blocks/8;
            int off=(t/cols)*side*W+(t%cols)*side;
            bool hit=false;
            for (int j=0;j<4 && !hit;++j)
                for (int x=0;x<side;++x)
                    if (d.has(src[off+j*W+x])) { hit=true; break; }
            hits+=hit;
        }
        return hits>=7;
    }
    // Plan codes: -1 keep current, -2 redraw all, positive index+1 for tiles.
    int plan(int a,int b) {
        int& code=known[pair_id(a,b)];
        if (code) return code;
        Change d(lut[a],lut[b]);
        if (d.prefix[256]==0) return code=-1;
        if (d.prefix[256]==256 || (method==Witness && many(d))) return code=-2;
        if (method==Range) {
            if (bounds.empty()) ranges();
        } else if (sets.empty()) {
            sets.resize(blocks);
            complete.resize(blocks);
        }
        Map map{};
        int dirty=0;
        for (int t=0;t<blocks;++t) {
            bool must;
            if (method==Range) {
                auto [lo,hi]=bounds[t];
                must=d.prefix[hi+1]!=d.prefix[lo];
            } else must=inspect(t,d);
            if (must) {
                map[t/64]|=Word(1)<<(t%64);
                ++dirty;
            }
        }
        if (dirty==0) return code=-1;
        if (4*dirty>=3*blocks) return code=-2;
        saved.push_back(map);
        return code=int(saved.size());
    }
public:
    Job(Policy m,const Image& s,const Tables& t,Image& o)
        :method(m),src(s),lut(t),dst(o) {
        if (s.size()!=N || o.size()!=N || t.size()!=16 || &s==&o || m<Always || m>=Total)
            throw std::invalid_argument("input contract");
        if (m==Always || m==Lazy) baseline.emplace(m==Always?Full:PairLazy,s,t,o);
        else full(0);
        current=0;
    }
    Job(const Job&)=delete;
    Job& operator=(const Job&)=delete;
    void discard() {
        current=-1;
        if (baseline) baseline->discard();
    }
    size_t bytes() const {
        if (baseline) return sizeof(*this)-sizeof(Session)+baseline->bytes();
        return sizeof(*this)+16*sizeof(Table)+sets.capacity()*sizeof(Mask)
               +complete.capacity()+bounds.capacity()*2+saved.capacity()*sizeof(Map);
    }
    int step(int p) {
        if (p<0 || p>=16) throw std::out_of_range("preset");
        if (p==current) return 0;
        if (baseline) {
            int n=baseline->apply(p);
            current=p;
            return n;
        }
        int code=current<0 ? -2 : plan(current,p);
        int n=0;
        if (code==-2) {
            full(p);
            n=blocks;
        } else if (code>0) {
            const auto& map=saved[code-1];
            const auto& f=lut[p];
            for (int t=0;t<blocks;++t) if ((map[t/64]>>(t%64))&1) {
                ++n;
                rows(t,[&](int i){
                    for (int j=0;j<side;++j) dst[i+j]=f[src[i+j]];
                });
            }
        }
        current=p;
        return n;
    }
};
} // namespace r14
