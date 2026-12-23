#include "context.h"

namespace jigsaw::assembly {
namespace {
// Balance competition for a neighbor on both sides of the seam. Avoid a
// handful of smooth pieces becoming everyone's preferred neighbor.
void balance(Evidence& e) {
    for(int pass=0;pass<3;++pass) for(int d:{Right,Down}) {
        std::vector<double> sum(e.n);
        for(int a=0;a<e.n;++a) {
            double s=0;
            for(int b=0;b<e.n;++b) s+=e.at(a,b,d);
            double scale=1/std::max(s,1e-80);
            for(int b=0;b<e.n;++b) {
                double& v=e.at(a,b,d);
                v*=scale;
                sum[b]+=v;
            }
        }
        for(double& v:sum) v=1/std::max(v,1e-80);
        for(int a=0;a<e.n;++a) for(int b=0;b<e.n;++b)
            e.at(a,b,d)*=sum[b];
    }
}

struct Arc {int id; double value;};
using Fan=std::vector<std::array<std::vector<Arc>,4>>;
Fan strongest(const Evidence& e) {
    Fan f(e.n);
    std::vector<Arc> all;
    all.reserve(e.n);
    for(int a=0;a<e.n;++a) for(int d=0;d<4;++d) {
        all.clear();
        for(int b=0;b<e.n;++b) if(e.at(a,b,d)>1e-5) all.push_back({b,e.at(a,b,d)});
        auto end=all.begin()+std::min<size_t>(8,all.size());
        std::partial_sort(all.begin(),end,all.end(),[](Arc u,Arc v){
            return u.value==v.value ? u.id<v.id : u.value>v.value;
        });
        f[a][d].assign(all.begin(),end);
    }
    return f;
}
}

bool refine(Evidence& e,Evidence& support,const CostMatrix& c,const SolverConfig& cfg,
            const Timer& timer,bool sharp) {
    const int n=e.n;
    for(int a=0;a<n;++a) for(int d:{Right,Down}) {
        if((a&31)==0 && timer.expired(cfg)) return false;
        double low=std::numeric_limits<double>::infinity();
        for(int b=0;b<n;++b) low=std::min(low,edge(c,a,b,d));
        for(int b=0;b<n;++b) if(a!=b) {
            // Inverse powers 3 and 6 give wide and narrow neighborhoods.
            // Using the minimum as the scale keeps every entry in [0, 1].
            double x=(low+1e-10)/(edge(c,a,b,d)+1e-10);
            double cube=x*x*x;
            e.at(a,b,d)=sharp ? cube*cube : cube;
        }
    }
    balance(e);
    const double prior=std::pow(0.002,0.65);
    const Evidence base=e;
    Evidence next(n);
    for(int pass=0;pass<4;++pass) {
        if(timer.expired(cfg)) return false;
        const Fan fan=strongest(e);
        for(int a=0;a<n;++a) {
            if((a&15)==0 && timer.expired(cfg)) return false;
            for(int d:{Right,Down}) {
                // Validate a -> b by two independent detours around 2x2 squares:
                // a -> u -> v -> b, above/below a horizontal edge or left/right
                // of a vertical edge. Expand only the strongest 8 arcs per step.
                std::vector<double> votes(n);
                const int side=d^2;
                for(int turn:{side,side^1})
                    for(auto u:fan[a][turn])
                        for(auto v:fan[u.id][d]) if(v.id!=a)
                            for(auto b:fan[v.id][turn^1]) if(b.id!=a && b.id!=u.id)
                                votes[b.id]+=u.value*v.value*b.value;
                for(int b=0;b<n;++b) {
                    // Keep a small prior for true borders and ambiguous patches.
                    const double v=votes[b];
                    next.at(a,b,d)=base.at(a,b,d)*(v==0 ? prior : std::pow(0.002+v,0.65));
                    if(pass==3) support.at(a,b,d)=v;
                }
            }
        }
        balance(next);
        e.weight.swap(next.weight);
    }
    return !timer.expired(cfg);
}
}
