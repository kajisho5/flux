#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>

namespace flux {
using Byte = uint8_t;
using Word = uint64_t;
using Image = std::vector<Byte>;
using Table = std::array<Byte, 256>;
using Tables = std::vector<Table>;
constexpr int W = 1920, H = 1080, N = W*H, side = 64;
constexpr int cols = (W+63)/64, blocks = cols*((H+63)/64);
using Mask = std::array<Word,4>;
using Map = std::array<Word,(blocks+63)/64>;
enum Method { Full, Set, SetLazy, Pair, PairLazy, Label, Copy, View, Count };
constexpr const char* names[] = {"B0","B1","B1L","B2","B2L","H1","B3C","B3V"};

inline Image input(int kind) {
    Image in(N);
    for (int y=0; y<H; ++y)
        for (int x=0; x<W; ++x)
            in[y*W+x] = kind==0 ? (y/64*cols+x/64)%256 :
                        kind==1 ? 128 : (x+64*y)%256;
    return in;
}

inline Tables presets(int k, bool global) {
    Tables tables(k);
    for (int p=0; p<k; ++p)
        for (int x=0; x<256; ++x)
            tables[p][x] = global ? (x+p)%256 : x ^ (x/4==p);
    return tables;
}

// Independent full-output oracle. No reuse and no tile traversal.
inline Image reference(const Image& in, const Table& f) {
    Image result;
    result.reserve(in.size());
    for (Byte value: in) result.push_back(f[value]);
    return result;
}

template<class F> inline void rows(int b, F fn) {
    int start = b/cols*side;
    for (int y=start; y<std::min(start+side,H); ++y)
        fn(y*W+b%cols*side);
}
static_assert(W%side==0);
inline int pair_id(int a, int b) {
    if (a>b) std::swap(a,b);
    return b*(b-1)/2+a;
}
inline bool overlap(const Mask& a, const Mask& b) {
    return ((a[0]&b[0]) | (a[1]&b[1]) | (a[2]&b[2]) | (a[3]&b[3])) != 0;
}

// Caller supplies immutable input and tables. Replace the entire session on
// input/table changes. Current output belongs to the session or the caller.
class Session {
    Method mode;
    const Image& in;
    const Tables& lut;
    Image& out;
    int k, bits, current = -1;
    std::vector<Mask> present, diffs;
    std::vector<Map> maps;
    std::vector<int> lookup;
    std::vector<Word> labels;
    Image cache;
    size_t peak = 0;

    void account() {
        size_t bytes = sizeof(*this) + k*sizeof(Table) + cache.capacity()
            + (present.capacity()+diffs.capacity())*sizeof(Mask)
            + maps.capacity()*sizeof(Map) + lookup.capacity()*sizeof(int)
            + labels.capacity()*sizeof(Word);
        peak = std::max(peak,bytes);
    }

    void scan() {
        present.resize(blocks);
        for (int b=0; b<blocks; ++b) {
            Mask s{};
            rows(b,[&](int i) {
                for (int j=0; j<side; ++j) {
                    int x = in[i+j];
                    s[x/64] |= Word(1) << (x%64);
                }
            });
            present[b] = s;
        }
    }
    int prepare(int a, int b) {
        auto& index = lookup[pair_id(a,b)];
        if (index>=0) return index;
        Mask d{};
        for (int x=0; x<256; ++x)
            if (lut[a][x]!=lut[b][x]) d[x/64] |= Word(1)<<(x%64);
        if (mode==Set || mode==SetLazy) {
            index = int(diffs.size());
            diffs.push_back(d);
        } else {
            Map m{};
            for (int t=0; t<blocks; ++t)
                if (overlap(present[t],d)) m[t/64] |= Word(1)<<(t%64);
            index = int(maps.size());
            maps.push_back(m);
        }
        account();
        return index;
    }
    // Pack k labels per block into words, without crossing word boundaries.
    // k=64 uses byte labels, k=16 nibbles and k=4 two-bit fields.
    int label(int t, int p) const {
        int offset = (t*k+p)*bits;
        return (labels[offset/64] >> (offset%64)) & (k-1);
    }
    void classify() {
        labels.resize((blocks*k*bits+63)/64);
        for (int t=0; t<blocks; ++t) {
            std::array<int,64> cls{};
            int groups = 1;
            for (int w=0; w<4 && groups<k; ++w) {
                for (Word s=present[t][w]; s && groups<k; s &= s-1) {
                    int x = w*64 + std::countr_zero(s);
                    // Equal (previous class, output byte) pairs get equal IDs.
                    std::array<int,64> keys;
                    groups = 0;
                    for (int p=0; p<k; ++p) {
                        int key = cls[p]*256 + lut[p][x];
                        int j = 0;
                        while (j<groups && keys[j]!=key) ++j;
                        if (j==groups) keys[groups++] = key;
                        cls[p] = j;
                    }
                }
            }
            for (int p=0; p<k; ++p) {
                int offset = (t*k+p)*bits;
                labels[offset/64] |= Word(cls[p]) << (offset%64);
            }
        }
    }
    void all(int p, Byte* dest) const {
        const auto& f = lut[p];
        for (int i=0; i<N; ++i) dest[i]=f[in[i]];
    }
public:
    Session(Method method, const Image& src, const Tables& tables, Image& dst)
        : mode(method), in(src), lut(tables), out(dst), k(int(lut.size())),
          bits(k==4?2:k==16?4:8) {
        if ((k!=4 && k!=16 && k!=64) || in.size()!=N || out.size()!=N ||
            &in==&out || mode<Full || mode>=Count) throw std::invalid_argument("session");
        if (mode==Copy || mode==View) {
            cache.resize(k*N);
            for (int p=0; p<k; ++p) all(p,cache.data()+p*N);
        } else if (mode!=Full) {
            scan();
            if (mode==Label) classify();
            else {
                lookup.assign(k*(k-1)/2,-1);
                if (mode==Set || mode==Pair) {
                    if (mode==Set) diffs.reserve(lookup.size());
                    else maps.reserve(lookup.size());
                    for (int b=1; b<k; ++b)
                        for (int a=0; a<b; ++a) prepare(a,b);
                }
            }
            account();
            if (mode==Pair || mode==Label) std::vector<Mask>().swap(present);
        }
        account();
        apply(0);
    }
    size_t bytes() const { return peak; }
    const Byte* data() const {
        if (current<0) throw std::logic_error("no committed output");
        return mode==View ? cache.data()+current*N : out.data();
    }
    void discard() { current = -1; }
    // A failed partial write invalidates the output until a full retry.
    int apply(int p, int abort_after=-1) {
        if (p<0 || p>=k) throw std::out_of_range("preset");
        if (p==current) return 0;
        int old=current, count=blocks;
        current=-1;
        if (mode==Copy || mode==View) {
            if (mode==Copy) std::memcpy(out.data(),cache.data()+p*N,N);
            count=0;
        } else if (old<0 || mode==Full) all(p,out.data());
        else {
            int index = mode==Label ? -1 : prepare(old,p);
            count=0;
            const auto& f = lut[p];
            for (int t=0; t<blocks; ++t) {
                bool dirty;
                if (mode==Label) dirty=label(t,old)!=label(t,p);
                else if (mode==Set || mode==SetLazy) dirty=overlap(present[t],diffs[index]);
                else dirty=(maps[index][t/64]>>(t%64))&1;
                if (!dirty) continue;
                rows(t,[&](int i) {
                    for (int j=0; j<side; ++j) out[i+j]=f[in[i+j]];
                });
                if (++count==abort_after) throw std::runtime_error("interrupted");
            }
        }
        current=p;
        return count;
    }
};
} // namespace flux
