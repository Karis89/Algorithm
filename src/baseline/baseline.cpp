#include "baseline/baseline.h"
#include "core/adjacency.h"
#include "context.h"
#include <queue>
#include <tuple>

namespace jigsaw {
namespace {
double score(const Layout& p,const CostMatrix& c,const SolverConfig& q) {
    return calculate_cost(p,c,q.rows,q.cols);
}
Layout greedy(const CostMatrix& c,const SolverConfig& q,int start) {
    Layout p{start};
    std::vector<bool> used(c.size());
    used[start]=true;
    for(int i=1;i<c.size();++i) {
        int next=-1;
        double low=std::numeric_limits<double>::infinity();
        for(int b=0;b<c.size();++b) if(!used[b]) {
            double v=0;
            if(i%q.cols) v+=c.right(p[i-1],b);
            if(i>=q.cols) v+=c.down(p[i-q.cols],b);
            if(v<low || next<0) {next=b; low=v;}
        }
        p.push_back(next);
        used[next]=true;
    }
    return p;
}

// Each component keeps its own translation-invariant coordinates. Test the
// proposed union before committing any coordinate, ownership or bounding box.
struct Point {int x=0,y=0;};
struct Box {
    int l=0,r=0,t=0,b=0;
    int width() const {return r-l+1;}
    int height() const {return b-t+1;}
};
struct Components {
    Layout owner;
    std::vector<Layout> groups;
    std::vector<Box> bounds;
    std::vector<Point> pos;
    Layout scratch;
    int w,h;
    Components(Layout p,int cols,int rows):owner(p),groups(p.size()),bounds(p.size()),
            pos(p.size()),scratch(p.size()),w(cols),h(rows) {
        for(int i:p) groups[i].push_back(i);
    }
    bool join(int a,int b,int d) {
        int A=owner[a],B=owner[b];
        if(A==B) return false;
        int tx=pos[a].x+dx[d]-pos[b].x, ty=pos[a].y+dy[d]-pos[b].y;
        auto u=bounds[A], v=bounds[B];
        Box box{std::min(u.l,v.l+tx),std::max(u.r,v.r+tx),
                std::min(u.t,v.t+ty),std::max(u.b,v.b+ty)};
        if(box.width()>w || box.height()>h) return false;
        std::fill(scratch.begin(),scratch.end(),0);
        for(int i:groups[A]) scratch[(pos[i].y-box.t)*w+pos[i].x-box.l]=1;
        for(int i:groups[B]) if(scratch[(pos[i].y+ty-box.t)*w+pos[i].x+tx-box.l]) return false;
        for(int i:groups[B]) {
            pos[i].x+=tx; pos[i].y+=ty;
            owner[i]=A;
            groups[A].push_back(i);
        }
        Layout{}.swap(groups[B]);
        bounds[A]=box;
        return true;
    }

    // Largest rigid regions first. If no translation fits, release the
    // entire smaller region and assign its members in the gap-filling pass.
    Layout pack(const CostMatrix& c) const {
        Layout order, p(w*h,-1);
        std::vector<bool> used(p.size());
        for(int i=0;i<w*h;++i) if(!groups[i].empty()) order.push_back(i);
        std::stable_sort(order.begin(),order.end(),[&](int a,int b){
            return groups[a].size()>groups[b].size();
        });
        for(int id:order) {
            const auto& members=groups[id];
            if(members.size()<2) break;
            auto box=bounds[id];
            double low=std::numeric_limits<double>::infinity();
            int offset=-1;
            for(int y=0;y<=h-box.height();++y) for(int x=0;x<=w-box.width();++x) {
                bool fits=true;
                double value=0;
                int count=0;
                for(int i:members) {
                    int j=(y+pos[i].y-box.t)*w+x+pos[i].x-box.l;
                    if(p[j]!=-1) { fits=false; break; }
                    for(int d=0;d<4;++d) {
                        int k=neighbor(j,d,h,w);
                        if(k>=0 && p[k]>=0) {value+=edge(c,i,p[k],d); ++count;}
                    }
                }
                if(!fits) continue;
                value=count ? value/count : std::numeric_limits<double>::infinity();
                if(offset==-1 || value<low) {low=value;offset=y*w+x;}
            }
            if(offset<0) continue;
            for(int i:members) {
                p[offset+(pos[i].y-box.t)*w+pos[i].x-box.l]=i;
                used[i]=true;
            }
        }
        for(int j=0;j<w*h;++j) if(p[j]<0) {
            double low=std::numeric_limits<double>::infinity();
            for(int i=0;i<w*h;++i) if(!used[i]) {
                double v=0;
                for(int d=0;d<4;++d) {
                    int k=neighbor(j,d,h,w);
                    if(k>=0 && p[k]>=0) v+=edge(c,i,p[k],d);
                }
                if(v<low || p[j]<0) {low=v;p[j]=i;}
            }
            used[p[j]]=true;
        }
        return p;
    }
};
}

Solution solve_exhaustive(const CostMatrix& c,const SolverConfig& q) {
    Timer timer;
    if(c.size()>9) throw std::invalid_argument("Exhaustive limited to 9 pieces");
    Layout p=identity(c,q);
    Solution best;
    double low=std::numeric_limits<double>::infinity();
    do {
        double v=score(p,c,q);
        if(v<low || best.layout.empty()) {low=v; best.layout=p;}
        if(timer.expired(q)) {best.timed_out=true;break;}
    } while(std::next_permutation(p.begin(),p.end()));
    return best;
}
Solution solve_greedy(const CostMatrix& c,const SolverConfig& q) {
    return solve_greedy_from(c,q,0);
}
Solution solve_greedy_from(const CostMatrix& c,const SolverConfig& q,int start) {
    Timer timer;
    identity(c,q);
    if(start<0 || start>=c.size()) throw std::invalid_argument("Bad greedy start");
    Solution s;
    s.layout=greedy(c,q,start);
    s.timed_out=timer.expired(q);
    return s;
}
Solution solve_multi_greedy(const CostMatrix& c,const SolverConfig& q) {
    Timer timer;
    identity(c,q);
    Solution best;
    double low=std::numeric_limits<double>::infinity();
    for(int start=0;start<c.size();++start) {
        Layout p=greedy(c,q,start);
        double v=score(p,c,q);
        if(v<low || start==0) {low=v;best.layout=std::move(p);}
        if(timer.expired(q)) {best.timed_out=true;break;}
    }
    return best;
}

static Solution basic_graph(const CostMatrix& c,const SolverConfig& q) {
    Timer timer;
    Solution result;
    result.layout=identity(c,q);
    Components parts(result.layout,q.cols,q.rows);
    auto t=nearest(c);
    // Mutual-best edges outrank one-sided ones. The relative nearest-neighbor
    // gap distinguishes reliable links from uniformly cheap, ambiguous edges.
    using Link=std::tuple<int,double,double,int,int,int>;
    std::vector<Link> links;
    for(int a=0;a<c.size();++a) for(int d=0;d<4;++d) {
        auto k=t[a][d];
        if(k.id<0) continue;
        auto reverse=t[k.id][d^1];
        bool mutual=reverse.id==a;
        if(mutual && (d&1)) continue;
        double gap=mutual ? std::min(k.confidence(),reverse.confidence()) : k.confidence();
        links.emplace_back(!mutual,-gap,k.first,a,k.id,d);
    }
    std::sort(links.begin(),links.end());
    for(auto [single,neg_gap,dist,a,b,d]:links) {
        if(timer.expired(q)) break;
        if(parts.join(a,b,d)) result.merges.push_back({a,b,d});
    }
    if(!timer.expired(q)) result.layout=parts.pack(c);
    result.timed_out=timer.expired(q);
    return result;
}

namespace {
// Grow from the largest high-confidence component. An open cell is renewed
// whenever another side becomes known. Queue entries are validated lazily.
Layout grow(const Components& parts,const assembly::Evidence& e,std::vector<Merge>& merges,
            const Timer& timer,const SolverConfig& cfg) {
    const int w=parts.w,h=parts.h,stride=2*w+1,n=w*h;
    const auto& groups=parts.groups;
    auto it=std::max_element(groups.begin(),groups.end(),[](auto& a,auto& b){
        return a.size()<b.size();
    });
    int id=int(it-groups.begin());
    auto box=parts.bounds[id];
    int l=w,r=w+box.width()-1,t=h,bottom=h+box.height()-1;
    Layout space(stride*(2*h+1),-1),version(space.size(),0),placed;
    std::vector<bool> used(n);
    for(int a:*it) {
        auto pt=parts.pos[a];
        int cell=(h+pt.y-box.t)*stride+w+pt.x-box.l;
        used[a]=true;
        space[cell]=a;
        placed.push_back(cell);
    }
    // Only the seed component survives this pass. Do not replay links from
    // discarded components as if they were part of the selected assembly.
    merges.erase(std::remove_if(merges.begin(),merges.end(),[&](Merge m) {
        return parts.owner[m.a]!=id;
    }),merges.end());
    auto fits=[&](int cell) {
        int x=cell%stride,y=cell/stride;
        return space[cell]<0 && std::max(x,r)-std::min(x,l)<w && std::max(y,bottom)-std::min(y,t)<h;
    };
    using Move=std::tuple<double,int,int,int,int,int>;
    std::priority_queue<Move> moves;
    auto offer=[&](int cell) {
        if(!fits(cell)) return;
        int count=0,adj[4],dirs[4];
        for(int d=0;d<4;++d) {
            int a=space[cell-dx[d]-stride*dy[d]];
            if(a>=0) {adj[count]=a;dirs[count++]=d;}
        }
        double high=-std::numeric_limits<double>::infinity();
        int choice=-1;
        for(int b=0;b<n;++b) if(!used[b]) {
            double v=0;
            for(int k=0;k<count;++k) v+=e.at(adj[k],b,dirs[k]);
            if(v>high) {high=v;choice=b;}
        }
        // Average log evidence is the log geometric mean of the known
        // neighbors' support. Favor cells confirmed from more than one side.
        if(choice>=0) moves.emplace(high/count+0.45*(count-1),cell,++version[cell],choice,adj[0],dirs[0]);
    };
    auto update=[&](int cell) {
        for(int d=0;d<4;++d) offer(cell+dx[d]+stride*dy[d]);
    };
    for(int cell:placed) {
        if(timer.expired(cfg)) return {};
        update(cell);
    }
    while(placed.size()<size_t(n)) {
        if(timer.expired(cfg)) return {};
        if(moves.empty()) throw std::logic_error("Initial assembly lost its frontier");
        auto [v,cell,stamp,b,a,d]=moves.top();
        moves.pop();
        if(!fits(cell) || version[cell]!=stamp) continue;
        if(used[b]) {offer(cell);continue;}
        used[b]=true;
        space[cell]=b;
        merges.push_back({a,b,d});
        placed.push_back(cell);
        int x=cell%stride,y=cell/stride;
        l=std::min(l,x);r=std::max(r,x);
        t=std::min(t,y);bottom=std::max(bottom,y);
        update(cell);
    }
    Layout p(n);
    for(int i=0;i<n;++i) p[i]=space[(t+i/w)*stride+l+i%w];
    return p;
}
// A partial region may be coherent but shifted by entire rows or columns.
// Move a candidate seam to the border, without changing order within a strip.
void align(Layout& p,const assembly::Evidence& e,int w,int h) {
    Layout shifted(p.size());
    for(int d:{Right,Down}) {
        int length=d==Right?w:h;
        std::vector<double> seams(length);
        for(int i=0;i<e.n;++i) {
            int j=d==Right?i/w*w+(i%w+1)%w:(i+w)%e.n;
            seams[d==Right?i%w:i/w]+=std::log(1e-5+e.at(p[i],p[j],d));
        }
        int cut=int(std::min_element(seams.begin(),seams.end())-seams.begin());
        if(seams[cut]>=seams.back()-1e-8) continue;
        for(int i=0;i<e.n;++i) {
            int j=d==Right?i/w*w+(i%w+cut+1)%w:(i+(cut+1)*w)%e.n;
            shifted[i]=p[j];
        }
        p.swap(shifted);
    }
}
// Compare complete layouts on a common scale. Damping the log avoids
// letting a single outlier dominate an otherwise coherent region.
double merit(const Layout& p,const assembly::Evidence& e,const SolverConfig& cfg) {
    double sum=0;
    for(int i=0;i<e.n;++i) for(int d:{Right,Down}) {
        int j=neighbor(i,d,cfg.rows,cfg.cols);
        if(j>=0) sum+=std::log(1e-5+e.at(p[i],p[j],d));
    }
    return sum;
}

Solution propose(const CostMatrix& c,const SolverConfig& cfg,const Timer& timer,
                 const assembly::Evidence& e,const assembly::Evidence& support) {
    const int n=c.size();
    assembly::Evidence logs=e;
    for(double& v:logs.weight) v=std::log(1e-12+v);
    using Link=std::tuple<double,int,int,int>;
    std::array<std::vector<Link>,2> orders;
    for(int a=0;a<n;++a) for(int d:{Right,Down}) for(int b=0;b<n;++b) {
        double v=e.at(a,b,d);
        if(v<0.02) continue;
        orders[0].emplace_back(-v,a,b,d);
        orders[1].emplace_back(-v*std::sqrt(.001+support.at(a,b,d)),a,b,d);
    }
    Solution best;
    double high=-std::numeric_limits<double>::infinity();
    // Try both conservative cores and larger seeds. The first order uses
    // balanced affinities; the other favors independently corroborated links.
    for(auto& links:orders) {
        std::sort(links.begin(),links.end());
        for(double threshold:{0.95,0.7,0.4,0.1}) {
            if(timer.expired(cfg)) return best;
            Components parts(identity(c,cfg),cfg.cols,cfg.rows);
            Solution result;
            for(auto [neg,a,b,d]:links) {
                if(-neg<threshold) break;
                if(parts.join(a,b,d)) result.merges.push_back({a,b,d});
            }
            result.layout=grow(parts,logs,result.merges,timer,cfg);
            if(result.layout.empty()) return best;
            align(result.layout,e,cfg.cols,cfg.rows);
            double value=merit(result.layout,e,cfg);
            if(value>high) {high=value;best=std::move(result);}
        }
    }
    return best;
}
}
Solution solve_graph(const CostMatrix& c,const SolverConfig& cfg) {
    Timer timer;
    Solution best=basic_graph(c,cfg);
    const int n=c.size();
    // A single strip has no squares. Limit the extra dense workspaces to
    // 4 * 2 * 1024^2 doubles (64 MiB) on very large inputs.
    if(cfg.rows<2 || cfg.cols<2 || n>1024 || best.timed_out) return best;
    double low=score(best.layout,c,cfg);
    // Broader weights retain alternative neighbors on repeated patterns.
    // Sharper weights retain isolated strong links in less distinctive regions.
    for(bool sharp:{true,false}) {
        if(timer.expired(cfg)) break;
        assembly::Evidence e(n),support(n);
        if(!assembly::refine(e,support,c,cfg,timer,sharp)) break;
        auto result=propose(c,cfg,timer,e,support);
        if(result.layout.empty()) break;
        double value=score(result.layout,c,cfg);
        if(value<low) {low=value;best=std::move(result);}
        if(timer.expired(cfg)) break;
    }
    best.timed_out=timer.expired(cfg);
    return best;
}
}
