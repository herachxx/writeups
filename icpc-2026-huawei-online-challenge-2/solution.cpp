// Multi-Agent Collaboration Routing. V31, GNU C++23.
#ifdef __GNUC__
#pragma GCC optimize("O3,unroll-loops")
#endif
#include <bits/stdc++.h>
using namespace std;
using i64=long long;
using Clock=chrono::steady_clock;
constexpr int MAXN=505;
constexpr double NEG=-1e100;
string inputData;
struct Input{
  size_t at=0;
  i64 number(bool real=false){
    const char* s=inputData.c_str(); i64 x=0;
    while(s[at]&&s[at]<=' ')++at;
    while(s[at]>='0'&&s[at]<='9')x=x*10+(s[at++]-'0');
    if(real){
      x*=1000;
      if(s[at]=='.'){
        ++at; int scale=100;
        while(s[at]>='0'&&s[at]<='9'){x+=scale*(s[at++]-'0');scale/=10;}
      }
    }
    return x;
  }
};
struct Route{
  vector<int> p;
  i64 cost=0;
  int gain=0,risk=0;
  double score=NEG;
};
struct Solver{
  int n,quality=0;
  bool rareLinks=false;
  i64 budget,baseCost=0,length[MAXN]{},price[MAXN]{};
  int gain[MAXN][MAXN]{},risk[MAXN][MAXN]{};
  int lo[MAXN]{},hi[MAXN]{},pos[MAXN]{},smithRank[MAXN]{};
  vector<int> pre[MAXN],post[MAXN],topo,smith,incoming[MAXN],outgoing[MAXN];
  bitset<MAXN> anc[MAXN],desc[MAXN];
  Route cur,best,cheapest;
  i64 sumL[MAXN]{},sumP[MAXN]{};
  double arc[MAXN][MAXN]{},cached[MAXN]{},sigma=1,rate=0,costRange=0;
  Clock::time_point start;
  double limit=4.70;
  double elapsed()const{
    return chrono::duration<double>(Clock::now()-start).count();
  }
  unsigned seed=172943,randomNoise=954953321;
  unsigned draw(){unsigned x=seed;x^=x<<13;x^=x>>17;x^=x<<5;return seed=x;}
  int pick(int k){return int((uint64_t(draw())*unsigned(k))>>32);}
  double unit(){return draw()*(1./4294967296.);}
  double gum[4096];
  double thermalNoise(double t){
    randomNoise=randomNoise*1664525u+1013904223u;return t*gum[randomNoise>>20];
  }
  void read(){
    Input f;
    n=int(f.number());i64 L=f.number();budget=f.number();
    for(int u=0;u<n;u++){
      quality+=int(f.number(true));length[u]=f.number();price[u]=f.number();
      baseCost+=L*price[u]+length[u]*f.number();
    }
    for(auto m:{gain,risk}) for(int u=0;u<n;u++)for(int v=0;v<n;v++)m[u][v]=int(f.number(true));
    for(int m=int(f.number());m-->0;){
      int u=int(f.number())-1,v=int(f.number())-1;
      post[u].push_back(v);pre[v].push_back(u);
    }
    for(int i=0;i<n;i++){lo[i]=int(f.number());hi[i]=int(f.number());}
    seed+=unsigned(budget)*11939u+unsigned(quality);
    if(!seed)seed=1;
  }
  void prepare(){
    int d[MAXN];
    for(int i=0;i<n;i++)if(!(d[i]=int(pre[i].size())))topo.push_back(i);
    for(int i=0;i<n;i++){
      int u=topo[i];
      lo[u]=max(lo[u],int(anc[u].count())+1);
      for(int v:post[u]){
        lo[v]=max(lo[v],lo[u]+1);
        anc[v]|=anc[u];anc[v].set(u);
        if(!--d[v])topo.push_back(v);
      }
    }
    for(int i=n-1;i>=0;i--){
      int u=topo[i];
      for(int v:post[u]){
        desc[u]|=desc[v];desc[u].set(v);
        hi[u]=min(hi[u],hi[v]-1);
      }
      hi[u]=min(hi[u],n-int(desc[u].count()));
    }
    smith.resize(n);iota(smith.begin(),smith.end(),0);
    stable_sort(smith.begin(),smith.end(),[&](int a,int b){return length[a]*price[b]<length[b]*price[a];});
    for(int i=0;i<n;i++)smithRank[smith[i]]=i;
  }
  double exact(int g,int r,i64 c) const{
    return log(max(1e-100,double(quality+g)))-double(c)/budget-.000002*r;
  }
  void evaluate(Route& s) const{
    i64 h=0;s.cost=baseCost;s.gain=s.risk=0;
    for(int k=1;k<=n;k++){
      int u=s.p[k-1],v=s.p[k];
      s.cost+=price[v]*h;h+=length[v];
      s.gain+=gain[u][v];s.risk+=risk[u][v];
    }
    s.score=exact(s.gain,s.risk,s.cost);
  }
  bool legal(const Route& s) const{
    if(int(s.p.size())!=n+2||s.p[0]!=n||s.p[n+1]!=n)return false;
    bitset<MAXN> seen;
    for(int k=1;k<=n;k++){
      int v=s.p[k];
      if(v<0||v>=n||seen[v]||k<lo[v]||k>hi[v]||(anc[v]&~seen).any())return false;
      seen.set(v);
    }
    Route r=s;evaluate(r);
    return r.cost==s.cost&&r.gain==s.gain&&r.risk==s.risk;
  }
  bool validate(const Route& s) const{return s.cost<=budget&&legal(s);}
  void record(const Route& s){
    if(cheapest.p.empty()||s.cost<cheapest.cost)cheapest=s;
    if(s.cost<=budget&&(best.p.empty()||s.score>best.score))best=s;
  }
  void syncRange(int l,int r){
    auto& p=cur.p;
    for(int i=l;i<r;i++){
      int v=p[i];pos[v]=i;
      sumL[i]=sumL[i-1]+length[v];sumP[i]=sumP[i-1]+price[v];
      cached[i-1]=arc[p[i-1]][v];
    }
    cached[r-1]=arc[p[r-1]][p[r]];
  }
  void updated(int l,int r){
    syncRange(l,r);
    cur.score=exact(cur.gain,cur.risk,cur.cost);
#ifdef CHECK
    if(!legal(cur))abort();
#endif
    record(cur);
  }
  void refresh(){evaluate(cur);updated(1,n+1);}
  void candidates(){
    double total=max(1.,.001*quality+85.*(n-1)),x=0,x2=0;int cnt=0;
    i64 variation=0;
    for(int u=0;u<n;u++)for(int v=0;v<n;v++){
      if(v<u&&!anc[u][v]&&!anc[v][u]&&hi[u]>lo[v]&&hi[v]>lo[u])
        variation+=abs(length[u]*price[v]-length[v]*price[u]);
      if(u==v||anc[u][v]||lo[u]+1>hi[v]||lo[v]>hi[u]+1||(desc[u]&anc[v]).any())continue;
      double w=.001*gain[u][v]-.000002*total*risk[u][v];
      x+=w;x2+=w*w;cnt++;
      outgoing[u].push_back(v);incoming[v].push_back(u);arc[u][v]=w;
    }
    int small=0;
    for(int i=0;i<n;i++)for(int j=0;j<n;j++)small+=gain[i][j]<5000;
    // Broken high-payoff links are harder to restore when most
    // of the matrix is effectively empty. Keep all cut pairs there.
    rareLinks=small*2>n*n;
    costRange=double(variation)/budget;
    if(cnt)sigma=max(1.,sqrt(max(0.,x2/cnt-(x/cnt)*(x/cnt))));
    for(int i=0;i<n;i++)for(int dir=0;dir<2;dir++){
      auto& a=dir?outgoing[i]:incoming[i];int k=min(48,int(a.size()));
      partial_sort(a.begin(),a.begin()+k,a.end(),[&](int j,int q){
        return dir?arc[i][j]>arc[i][q]:arc[j][i]>arc[q][i];
      });
      a.resize(k);
    }
    for(int i=0;i<4096;i++)gum[i]=-log(-log((i+.5)/4096));
  }
  void weights(double factor,double soft,double cap,bool dual){
    double total=.001*max(1,quality+cur.gain);
    rate=factor*total/budget;
    for(int i=0;i<=n;i++)for(int j=0;j<=n;j++)
      arc[i][j]=.001*gain[i][j]-.000002*total*risk[i][j];
    if(soft>0){
      double rx[MAXN]{},cx[MAXN]{};
      for(int u=0;u<n;u++){
        if(!outgoing[u].empty())rx[u]=arc[u][outgoing[u][0]];
        if(!incoming[u].empty())cx[u]=arc[incoming[u][0]][u];
      }
      for(int i=0;i<n;i++)for(int j=0;j<n;j++)
        arc[i][j]+=soft*max(0.,.5*(rx[i]+cx[j])-arc[i][j]-cap*sigma);
    }
    if(dual)prices();
    syncRange(1,n+1);
  }
  // Potentials change which links to open, but cancel on any closed move.
  void prices(){
    double row[MAXN]{},col[MAXN]{};
    int L[MAXN],H[MAXN];
    for(int u=0;u<n;u++){
      L[u]=lo[u];H[u]=hi[u];
      for(int v:pre[u])L[u]=max(L[u],pos[v]+1);
      for(int v:post[u])H[u]=min(H[u],pos[v]-1);
    }
    for(int it=0;it<4;it++){
      double a[MAXN],b[MAXN];fill_n(a,n,NEG);fill_n(b,n,NEG);
      auto visit=[&](int u,int v){
        int d=abs(pos[v]-pos[u]-1);
        double x=arc[u][v]-.55*sigma*min(2.,4.*d/n+12.*max({0,L[u]+1-H[v],L[v]-H[u]-1})/n);
        a[u]=max(a[u],x-col[v]);b[v]=max(b[v],x-row[u]);
      };
      for(int u=0;u<n;u++){
        for(int v:outgoing[u])visit(u,v);
        for(int v:incoming[u])visit(v,u);
        if(pos[u]<n)visit(u,cur.p[pos[u]+1]);
      }
      for(int u=0;u<n;u++){
        if(a[u]>NEG/2)row[u]+=.52*(a[u]-row[u]);
        if(b[u]>NEG/2)col[u]+=.52*(b[u]-col[u]);
      }
    }
    for(int u=0;u<=n;u++)for(int v=0;v<=n;v++)arc[u][v]-=.8*(row[u]+col[v]);
  }
  // The earliest saturated prefix must receive the next job. With release
  // times and deadlines propagated, an available job in it is always safe.
  int saturated(int k,int* freq){
    int d=k,left=1;
    while((left-=freq[d])>0)++left,++d;
    return d;
  }
  Route construct(bool rev,int mode,double tilt=1,double noise=0){
    auto& small=rev?price:length;
    auto& large=rev?length:price;
    auto& pred=rev?desc:anc;
    auto& succ=rev?anc:desc;
    int due[MAXN],open[MAXN],cnt[MAXN]{},wait[MAXN];
    i64 sx[MAXN],sy[MAXN];
    bitset<MAXN> used;
    Route r;r.p.assign(n+2,n);
    for(int i=0;i<n;i++){
      open[i]=rev?n+1-hi[i]:lo[i];
      due[i]=rev?n+1-lo[i]:hi[i];
      ++cnt[due[i]];
      wait[i]=int(pred[i].count());
      sx[i]=small[i];sy[i]=large[i];
      if(mode==1)for(int j=int(pred[i]._Find_first());j<n;j=int(pred[i]._Find_next(j)))
        sx[i]+=small[j],sy[i]+=large[j];
    }
    double total=.001*quality+84.*(n-1);
    int last=n;
    for(int k=1;k<=n;k++){
      int d=saturated(k,cnt),v=-1,root=-1;
      i64 x=0,y=0;
      double mx=NEG;
      for(int a=0;a<n;a++){
        int i=smith[rev?n-1-a:a];
        if(used[i])continue;
        if(mode==1){
          if(due[i]<=d&&open[i]<=k+wait[i]&&
             (root<0||sx[i]*sy[root]<sy[i]*sx[root]))root=i;
          continue;
        }
        if(!wait[i]&&open[i]<=k&&due[i]<=d){
          if(!mode){v=i;break;}
          int u=rev?i:last,w=rev?last:i;
          double z=.001*gain[u][w]-.000002*total*risk[u][w]
            -tilt*total/budget*(small[i]*y-large[i]*x);
          if(noise)z+=noise*unit();
          if(z>mx)v=i,mx=z;
        }
        x+=small[i];y+=large[i];
      }
      if(mode==1){
        for(int a=0;a<n;a++){
          int i=smith[rev?n-1-a:a];
          if(used[i]||wait[i]||open[i]>k||due[i]>d)continue;
          if(v<0)v=i;
          if(i==root||pred[root][i]){v=i;break;}
        }
      }
      r.p[rev?n+1-k:k]=last=v;
      --cnt[due[v]];used.set(v);
      for(int j=int(succ[v]._Find_first());j<n;j=int(succ[v]._Find_next(j))){
        --wait[j];sx[j]-=small[v];sy[j]-=large[v];
      }
    }
    evaluate(r);record(r);
    return r;
  }
  // Cost-only descent. Try an adjacent exchange of two whole intervals
  // and a swap of the endpoints, in both directions.
  void reduceCost(Route r,double until,bool perturb){
    auto& p=r.p;
    int idx[MAXN],stale=0;
    for(int pass=0;pass<20&&stale<2&&elapsed()<until;pass++){
      bool rev=pass&1;
      auto& x=rev?price:length;
      auto& y=rev?length:price;
      auto& pred=rev?post:pre;
      auto& succ=rev?pre:post;
      if(rev)reverse(p.begin()+1,p.begin()+n+1);
      for(int j=1;j<=n;j++)idx[p[j]]=j;
      ++stale;
      for(int i=1;i<n;i++){
        int mid=0,end=0;
        i64 A=0,B=0;
        double top=0;
        bool kick=perturb&&!pass&&pick(n)<8;
        for(int m=i;m<=min(n-1,i+4);m++){
          A+=x[p[m]];B+=y[p[m]];
          int rmax=n;
          for(int u=i;u<=m;u++){
            int v=p[u];
            rmax=min(rmax,m-u+(rev?n+1-lo[v]:hi[v]));
            for(int t:succ[v])if(idx[t]>m)rmax=min(rmax,idx[t]-1);
          }
          bool can=true;
          i64 X=0,Y=0;
          for(int j=m+1;j<=rmax;j++){
            int b=p[j],l=rev?n+1-hi[b]:lo[b];
            can&=j-l>=(m-i+1);
            if(!can&&m>i)break;
            auto consider=[&](int h,i64 delta){
              double s=kick?-unit():double(delta);
              if(s<top)top=s,mid=h,end=j;
            };
            if(i==m&&l<=i){
              i64 delta=x[b]*B-y[b]*A+X*(B-y[b])+Y*(x[b]-A);
              if(kick||delta<top){
                bool ok=true;
                for(int t:pred[b])if(idx[t]>=i){ok=false;break;}
                if(ok)consider(0,delta);
              }
            }
            X+=x[b];Y+=y[b];
            if(can)consider(m,X*B-Y*A);
          }
        }
        if(end){
          if(mid)rotate(p.begin()+i,p.begin()+mid+1,p.begin()+end+1);
          else swap(p[i],p[end]);
          for(int j=i;j<=end;j++)idx[p[j]]=j;
          stale=0;
        }
      }
      if(rev)reverse(p.begin()+1,p.begin()+n+1);
      evaluate(r);record(r);
    }
  }
  // Called only if no route has met B yet. The length before each set of
  // jobs is independent of their internal order, so a single label suffices.
  void rescueBudget(double deadline){
    Route r=cheapest;
    int last[MAXN]{},suffix[MAXN];
    suffix[n+1]=n+1;
    for(int i=n;i>0;i--){
      int u=r.p[i];
      suffix[i]=min(suffix[i+1],lo[u]);
      for(int j=i+1;j<=n;j++){
        int v=r.p[j];
        if(hi[u]>lo[v]&&!anc[v][u])last[i]=j;
      }
    }
    double until=n<=21?deadline:min(deadline,elapsed()+.24);
    auto slice=[&](int l,int m){
      int need[21]{},job[21];
      for(int i=0;i<m;i++){
        job[i]=r.p[l+i];
        for(int j=0;j<i;j++)if(anc[job[i]][job[j]])need[i]|=1<<j;
      }
      constexpr i64 inf=LLONG_MAX/4;
      int full=(1<<m)-1;
      vector<i64> dp(full+1,inf);
      vector<int> len(full+1);
      vector<unsigned char> prior(full+1);
      dp[0]=0;
      for(int s=0;s<full;s++){
        if(!(s&4095)&&elapsed()>=until)return;
        if(s)len[s]=len[s&(s-1)]+int(length[job[__builtin_ctz(s)]]);
        if(dp[s]==inf)continue;
        int k=l+__builtin_popcount(s);
        for(int a=full^s;a;a&=a-1){
          int j=__builtin_ctz(a),v=job[j],to=s|(1<<j);
          if((need[j]&~s)||k<lo[v]||k>hi[v])continue;
          i64 cost=dp[s]+len[s]*price[v];
          if(cost<dp[to])dp[to]=cost,prior[to]=(unsigned char)j;
        }
      }
      if(dp[full]==inf)return;
      for(int i=m-1,s=full;i>=0;i--){
        int j=prior[s];r.p[l+i]=job[j];s^=1<<j;
      }
    };
    for(int i=1,left=1,reach=0,high=0;i<=n&&elapsed()<until;i++){
      reach=max(reach,last[i]);high=max(high,hi[r.p[i]]);
      if(reach>i&&high>i&&suffix[i+1]<=i)continue;
      for(int a=left;a<i&&elapsed()<until;a+=16){
        int m=i-a+1;
        if(m<=21){slice(a,m);break;}
        slice(a,16);
      }
      left=i+1;
    }
    evaluate(r);record(r);
    if(!best.p.empty()||elapsed()>=deadline)return;
    reduceCost(cheapest,min(deadline,elapsed()+.04),false);
    // Starting from a lower bound per pair, charge the excess exactly
    // when the first job of an unordered pair is committed.
    struct State{
      bitset<MAXN> done;
      array<i64,MAXN> penalty{};
      array<short,MAXN> path{};
      i64 bound=0;
    };
    struct Step{i64 value;int from,v;};
    vector<i64> penalty(size_t(n)*n);
    for(int pass=0;pass<6&&best.p.empty()&&elapsed()<deadline;pass++){
      bool rev=pass&1;
      int width=min({24<<(pass/2+pass/4),1024,115000/n});
      auto& pred=rev?desc:anc;
      int due[MAXN],open[MAXN];
      vector<State> layer(1),next;
      vector<Step> steps;
      layer.reserve(width);next.reserve(width);steps.reserve(size_t(width)*n);
      auto& root=layer[0];
      root.bound=baseCost;
      for(int i=0;i<n;i++){
        due[i]=rev?n+1-lo[i]:hi[i];open[i]=rev?n+1-hi[i]:lo[i];
        for(int j=0;j<i;j++){
          i64 a=length[i]*price[j],b=length[j]*price[i];
          if(anc[j][i]||hi[i]<=lo[j]){root.bound+=a;continue;}
          if(anc[i][j]||hi[j]<=lo[i]){root.bound+=b;continue;}
          if(rev)swap(a,b);
          i64 z=min(a,b);root.bound+=z;
          root.penalty[i]+=penalty[j*n+i]=a-z;
          root.penalty[j]+=penalty[i*n+j]=b-z;
        }
      }
      unordered_set<bitset<MAXN>> seen;
      seen.reserve(width*2);
      for(int k=1;k<=n;k++){
        if(elapsed()>=deadline)return;
        steps.clear();
        for(int a=0;a<int(layer.size());a++){
          const State& s=layer[a];
          int cnt[MAXN]{};
          for(int v=0;v<n;v++)if(!s.done[v])cnt[due[v]]++;
          int d=saturated(k,cnt);
          for(int v=0;v<n;v++)if(!s.done[v]&&open[v]<=k&&due[v]<=d){
            i64 val=s.bound+s.penalty[v];
            if(val<cheapest.cost&&(pred[v]&~s.done).none())steps.push_back({val,a,v});
          }
        }
        if(steps.empty()){layer.clear();break;}
        auto cmp=[](const Step& a,const Step& b){return a.value<b.value;};
        int count=min(3*width,int(steps.size()));
        if(count<int(steps.size()))nth_element(steps.begin(),steps.begin()+count,steps.end(),cmp);
        sort(steps.begin(),steps.begin()+count,cmp);
        next.clear();seen.clear();
        for(int t=0;t<count&&int(next.size())<width;t++){
          auto [val,a,v]=steps[t];
          auto m=layer[a].done;m.set(v);
          if(!seen.insert(m).second)continue;
          next.push_back(layer[a]);
          auto& s=next.back();
          s.bound=val;s.done=m;s.path[rev?n-k:k-1]=short(v);
          for(int u=0;u<n;u++)s.penalty[u]-=penalty[v*n+u];
        }
        layer.swap(next);
      }
      for(auto& s:layer){
        copy_n(s.path.begin(),n,r.p.begin()+1);
        evaluate(r);record(r);
      }
      if(!layer.empty()&&best.p.empty())reduceCost(cheapest,min(deadline,elapsed()+.04),false);
    }
  }
  void budgetRepair(double deadline){
    for(int step=0;best.p.empty()&&elapsed()<deadline;step++){
      Route r=step%4==3?construct(pick(2),2,1+20*unit(),60*unit()):cheapest;
      reduceCost(r,deadline,step%4!=3);
    }
  }
  // When there are few distinct prefixes, build their DAG. A path edge
  // stores the previous job, so the suffix includes every transition.
  bool frontier(double until){
    using Mask=bitset<MAXN>;
    struct Node{Mask done; i64 len;int l,r;};
    struct Edge{i64 cost,minimum;int v,to,next;double f;};
    vector<Node> st(1);
    vector<Edge> e;
    int l=0,h=1;
    for(int k=1;k<=n;k++){
      unordered_map<Mask,int> ids;
      for(int i=l;i<h;i++){
        if(!(i&255)&&(elapsed()>until||e.size()>(n<=17?1250000u:480000u)
           ||st.size()>(n<=17?190000u:59000u)))return false;
        Mask m=st[i].done;
        int cnt[MAXN]{};
        for(int v=0;v<n;v++)if(!m[v])++cnt[hi[v]];
        int d=saturated(k,cnt);
        st[i].l=int(e.size());
        for(int v=0;v<n;v++)if(!m[v]&&lo[v]<=k&&hi[v]<=d&&(anc[v]&~m).none()){
          if(int(e.size())-st[i].l>=17)return false;
          m.set(v);
          auto [it,fresh]=ids.emplace(m,int(st.size()));
          if(fresh)st.push_back({m,st[i].len+length[v],0,0});
          e.push_back({st[i].len*price[v],0,v,it->second,-1,0});
          m.reset(v);
        }
        st[i].r=int(e.size());
      }
      l=h;h=int(st.size());
    }
    st.back().l=st.back().r=int(e.size());
    auto solve=[&](double t){
      int root=-1;
      for(int i=int(e.size())-1;i>=0;i--){
        auto& a=e[i];auto& s=st[a.to];
        a.f=s.l==s.r?0:NEG;
        for(int j=s.l;j<s.r;j++){
          auto& b=e[j];
          double z=b.f;
          if(t)z+=gain[a.v][b.v]-t*.000002*risk[a.v][b.v];
          if(z>a.f)a.f=z,a.next=j;
        }
        if(!t)a.minimum=a.cost+(a.next<0?0:e[a.next].minimum);
        a.f-=t?t*a.cost/budget:double(a.cost);
        if(i<st[0].r&&(root<0||a.f>e[root].f))root=i;
      }
      Route r;r.p.push_back(n);
      for(int i=root;i>=0;i=e[i].next)r.p.push_back(e[i].v);
      r.p.push_back(n);evaluate(r);record(r);
      return r;
    };
    solve(0);
    double t=0;
    for(int j=0;j<4&&elapsed()<until;j++){
      t=max(1,quality+best.gain);
      Route r=solve(t);
      if(r.cost<=budget&&t==quality+r.gain)return true;
      if(t==max(1,quality+best.gain))break;
    }
    if(!t)return false;
    // The tangent to log at t bounds every completion from above.
    int steps=0;
    Route r;r.p.assign(n+2,n);
    auto dfs=[&](auto&& self,int id,int k,int g,int b,i64 c)->bool{
      if((++steps&4095)==0&&elapsed()>until)return false;
      if(k>n){evaluate(r);record(r);return true;}
      int u=r.p[k-1];
      for(int j=st[id].l;j<st[id].r;j++){
        auto& a=e[j];
        if(c+a.minimum>budget)continue;
        int v=a.v,G=g+gain[u][v],R=b+risk[u][v];
        if(log(t)-1+(quality+G+a.f)/t-.000002*R-double(c)/budget<=best.score+1e-13)continue;
        r.p[k]=v;
        if(!self(self,a.to,k+1,G,R,c+a.cost))return false;
      }
      return true;
    };
    return dfs(dfs,0,1,0,0,baseCost);
  }
  bool initialize(){
    double now=elapsed();
    if(frontier(now+(n<=17?.47:.043)))return true;
    for(int m=0;m<2;m++)for(int rev=0;rev<2;rev++)construct(rev,m);
    double until=now+.145;
    reduceCost(cheapest,until,false);
    for(int i=0;i<32&&elapsed()<until;i++)
      construct(i&1,2,i<8?.19*(i/2):1.6*unit(),i<8?0:19*unit());
    if(best.p.empty())rescueBudget(min(limit,now+1.05));
    if(cheapest.cost==budget){
      bool unique=true;
      for(int i=1;i<n&&unique;i++)for(int j=i+1;j<=n;j++){
        int a=cheapest.p[i],b=cheapest.p[j];
        if(!anc[b][a]&&hi[a]>lo[b]&&length[a]*price[b]>=length[b]*price[a]){
          unique=false;break;
        }
      }
      if(unique)return true;
    }
    if(best.p.empty())budgetRepair(min(limit,now+1.6));
    return false;
  }
  void insertBlock(int a, int len, double t) {
    if (len == 1) relocate<true>(a, 1, t);
    else relocate<false>(a, len, t);
  }
  template<bool single>
  void relocate(int a, int len, double t) {
    int *p = cur.p.data(), b = a + len;
    int x = p[a], y = p[b-1], u = p[a-1], v = p[b];
    // Bound the final start position. An internal precedence forbids reversal.
    int l = 1, r = n+1-len;
    bool rev = !single;
    for (int i=a; i<b; ++i) {
      int z = p[i];
      for (int w : pre[z]) {
        if (pos[w] < a) l = max(l, pos[w]+1);
        else rev = false;
      }
      for (int w : post[z])
        if (pos[w] >= b) r = min(r, pos[w]-len);
    }
    int rl = l, rr = r;
    for (int i=a; i<b; ++i) {
      int z = p[i];
      l = max(l, lo[z]-(i-a)); r = min(r, hi[z]-(i-a));
      rl = max(rl, lo[z]-(b-1-i));
      rr = min(rr, hi[z]-(b-1-i));
    }
    rev &= rl <= rr;
    i64 L = sumL[b-1]-sumL[a-1], P = sumP[b-1]-sumP[a-1];
    i64 extra = 0, dc = 0, slack = budget-cur.cost;
    double diff = 0, bestMove = thermalNoise(t);
    int dest = a;
    bool flip = false;
    if (rev) {
      for (int i=a+1; i<b; ++i) {
        int z = p[i];
        extra += length[z]*(sumP[i-1]-sumP[a-1])
             - price[z]*(sumL[i-1]-sumL[a-1]);
        diff += arc[z][p[i-1]]-cached[i-1];
      }
      if (rl<=a && a<=rr && extra<=slack) {
        double s = diff+arc[u][y]+arc[x][v]-cached[a-1]-cached[b-1]
             - rate*extra+thermalNoise(t);
        if (s > bestMove) bestMove=s, flip=true, dc=extra;
      }
    }
    double base = arc[u][v]-cached[a-1]-cached[b-1];
    // Insert after original index i, arriving at position d.
    auto test = [&](int i, int d, i64 cost) {
      int h=p[i], k=p[i+1];
      double common = base-cached[i];
      if ((single || (l<=d && d<=r)) && cost<=slack) {
        double s = common+arc[h][x]+arc[y][k]-rate*cost+thermalNoise(t);
        if (s>bestMove) bestMove=s, dest=d, flip=false, dc=cost;
      }
      if (rev && rl<=d && d<=rr && cost+extra<=slack) {
        double s = common+diff+arc[h][y]+arc[x][k]-rate*(cost+extra)+thermalNoise(t);
        if (s>bestMove) bestMove=s, dest=d, flip=true, dc=cost+extra;
      }
    };
    int first=rev ? min(l,rl) : l, last=rev ? max(r,rr) : r;
    for (int d=a-1; d>=first; --d) {
      if (hi[p[d]] < d+len) break;
      test(d-1,d,L*(sumP[a-1]-sumP[d-1])-P*(sumL[a-1]-sumL[d-1]));
    }
    for (int d=a+1; d<=last; ++d) {
      int i=d+len-1;
      if (lo[p[i]] > i-len) break;
      test(i,d,P*(sumL[i]-sumL[b-1])-L*(sumP[i]-sumP[b-1]));
    }
    if (dest==a && !flip) return;
    auto delta = [&](auto &w) {
      int s = -w[u][x]-w[y][v], f = flip ? y : x, g = flip ? x : y;
      if (flip) {
        for (int i=a+1;i<b;i++) s+=w[p[i]][p[i-1]]-w[p[i-1]][p[i]];
      }
      if (dest==a) return s+w[u][f]+w[g][v];
      int j=dest<a ? dest : dest+len, h=p[j-1], k=p[j];
      return s+w[u][v]+w[h][f]+w[g][k]-w[h][k];
    };
    cur.gain += delta(gain);
    cur.risk += delta(risk);
    cur.cost += dc;
    if (flip) reverse(p+a,p+b);
    if (dest<a) rotate(p+dest,p+a,p+b);
    if (dest>a) rotate(p+a,p+b,p+dest+len);
    updated(min(a,dest),max(b,dest+len));
  }
  void exchangeBlocks(int a, int na, int nb, double t) {
    int *p=cur.p.data(), b=a+na;
    int l=1, r=n+1-na;
    for (int i=a; i<b; ++i) {
      int z=p[i];
      l=max(l,lo[z]-(i-a)); r=min(r,hi[z]-(i-a));
      for (int w:pre[z]) if (pos[w]<a) l=max(l,pos[w]+1);
      for (int w:post[z]) if (pos[w]>=b) r=min(r,pos[w]-na);
    }
    i64 L=sumL[b-1]-sumL[a-1], P=sumP[b-1]-sumP[a-1], dc=0;
    double bestMove=thermalNoise(t);
    int dest=0;
    auto delta = [&](auto &w,int c) {
      int d=c+nb;
      return w[p[a-1]][p[c]]+w[p[d-1]][p[b]]+w[p[c-1]][p[a]]+w[p[b-1]][p[d]]
         - w[p[a-1]][p[a]]-w[p[b-1]][p[b]]-w[p[c-1]][p[c]]-w[p[d-1]][p[d]];
    };
    auto test = [&](int c,bool right) {
      int d=c+nb, target=right ? a : b-nb;
      for (int j=0; j<nb; ++j) {
        int z=p[c+j];
        if (lo[z]>target+j || hi[z]<target+j) return;
        if (right) {
          for (int w:pre[z]) if (pos[w]<c && pos[w]>=a) return;
        } else {
          for (int w:post[z]) if (pos[w]>=d && pos[w]<b) return;
        }
      }
      int i=right ? b-1 : d-1, j=right ? c-1 : a-1;
      i64 LB=sumL[d-1]-sumL[c-1], PB=sumP[d-1]-sumP[c-1];
      i64 cost=LB*P-L*PB+(LB-L)*(sumP[j]-sumP[i])+(P-PB)*(sumL[j]-sumL[i]);
      if (!right) cost=-cost;
      if (cost+cur.cost>budget) return;
      double s=delta(arc,c)-rate*cost+thermalNoise(t);
      if (s>bestMove) bestMove=s, dest=c, dc=cost;
    };
    // Add one position to the shifted middle at each step.
    for (int c=a-nb-1; c>=l; --c) {
      int i=c+nb, j=i+na-nb;
      if (lo[p[i]]>j || hi[p[i]]<j) break;
      test(c,false);
    }
    for (int c=b+1; c<=r+na-nb; ++c) {
      int i=c-1, j=i+nb-na;
      if (lo[p[i]]>j || hi[p[i]]<j) break;
      test(c,true);
    }
    if (!dest) return;
    cur.cost += dc;
    cur.gain += delta(gain,dest);
    cur.risk += delta(risk,dest);
    if (dest<a) swap(a,dest), swap(na,nb);
    if (na==nb) swap_ranges(p+a,p+a+na,p+dest);
    else {
      rotate(p+a,p+dest,p+dest+nb);
      rotate(p+a+nb,p+a+nb+na,p+dest+nb);
    }
    updated(a,dest+nb);
  }
  // Resample the starting region by how much of the tour's current
  // reduced cost it contributes. The chain may cross the region boundary.
  int focus=0,span=0;
  int pivot(int l,int r){
    if(focus){
      int a=max(l,focus),b=min(r,focus+span-1);
      if(a<=b)return a+pick(b-a+1);
    }
    return l+pick(r-l+1);
  }
  void focusArea(){
    span=min(n-1,25+pick(40)+pick(65));
    double minval=1e100;
    for(int k=0;k<12;++k){
      int at=2+pick(n-span);
      double v=0;
      for(int i=at;i<at+span;i++)
        v+=cached[i-1];
      v+=thermalNoise(.92*sqrt(double(span))*sigma);
      if(v<minval)focus=at,minval=v;
    }
  }
  // Estimate how many legal rotations compete at a typical cut.
  // A chain with many exits needs less noise at each step. Acceptance
  // of the entire path uses a separate temperature.
  double competition=230.;
  Route origin,winner;
  // Variable-depth exchange. A rotation replaces three links. Keep the
  // least promising of them open and follow both of its endpoints.
  void routeChain(int steps,int reach,double t,int choices,double accept){
    int* p=cur.p.data();
    int k=pivot(2,n),lastA=-1,lastC=-1;
    for(int j=1;j<choices;j++){
      int i=pivot(2,n);if(cached[i-1]<cached[k-1])k=i;
    }
    int banned[MAXN],until[MAXN]{},first=n+1,past=0;
    double peak=NEG,initial=cur.score,scale=.001*(quality+cur.gain);
    int slack[MAXN],good[MAXN],boundX[MAXN];
    double gainR[MAXN],after[MAXN];i64 mass[MAXN],fees[MAXN];
    int trials=0, depth=0;
    uint32_t key=0,chosen=0;
    auto id=[](int i,int j){
      unsigned a=(i+1)*0x8da6b343u+(j+1)*0xd8163841u;
      return (a^(a>>16))*0x27d4eb2du;
    };
    for(int j=0;j<steps;j++){
      if((j&7)==0&&elapsed()>=limit)break;
      ++depth;
      // An open move retains at least two links. Most candidates
      // with both endpoint links degraded cannot compete. Keep
      // short transfers, every favorable end and periodic full sweeps.
      bool sparse=competition>900&&costRange>.08&&!rareLinks&&pick(24)!=0;
      double cutoff=-sigma*.34;
      int A=0,B=0,C=0,mark=0;
      double f=double(j)/(steps-1),temp=t*(1.22-.72*f);
      double rebate=min(1.,1.04-.33*f*f),high=NEG;
      i64 dc=0,margin=budget-cur.cost;
      auto test=[&](int a,int b,int c,double x,double y,double z,double value,i64 cost){
        double low=y;
        if(a>1)low=min(x,low);
        if(c<=n)low=min(z,low);
        double w=value-rebate*low-rate*cost+thermalNoise(temp);
        if(w>high&&cost<=margin&&(a!=lastA||c!=lastC)){
          auto tabu=[&](int u,int v){return until[u]>j&&banned[u]==v;};
          if(tabu(p[a-1],p[b])||tabu(p[c-1],p[a])||tabu(p[b-1],p[c])){
            w-=.6*sigma;
            if(w<=high)return;
          }
          unsigned h=key^id(p[a-1],p[a])^id(p[b-1],p[b])^id(p[c-1],p[c])
            ^id(p[a-1],p[b])^id(p[b-1],p[c])^id(p[c-1],p[a]);
          if(!h)return;
          A=a;B=b;C=c;high=w;dc=cost;chosen=h;
          mark=low==y?a+c-b:(a>1&&low==x?a:c);
        }
      };
      // Middle cut fixed. Valid end positions form a shrinking prefix.
      {
        int b=k,u=p[b-1],v=p[b],last=b,room=n;
        for(int i=b;i<=min(b+reach-1,n);i++){
          room=min(room,i-lo[p[i]]);if(!room)break;
          last=i+1;slack[last]=room;
          after[last]=arc[u][p[last]];gainR[last]=after[last]-cached[i];
          mass[last]=sumL[i]-sumL[b-1];fees[last]=sumP[i]-sumP[b-1];
        }
        int ng=0;
        if(sparse)for(int c=b+1;c<=last;c++)
          if(gainR[c]>cutoff||c<=b+2)good[ng++]=c;
        for(int a=b-1;a>=max(1,b-reach)&&last>b;a--){
          int q=p[a];last=min(last,b+hi[q]-a);
          for(int z:post[q])if(pos[z]>=b)last=min(last,pos[z]);
          while(last>b&&slack[last]<b-a)--last;
          if(last==b)break;
          double x=arc[p[a-1]][v],base=x-cached[a-1];
          i64 l=sumL[b-1]-sumL[a-1],w=sumP[b-1]-sumP[a-1];
          trials+=last-b;
          auto visit=[&](int c){
            double y=arc[p[c-1]][q];
            test(a,b,c,x,y,after[c],base+gainR[c]+y,mass[c]*w-fees[c]*l);
          };
          if(sparse&&base<cutoff&&b-a>2){
            for(int i=0;i<ng&&good[i]<=last;i++)visit(good[i]);
          }else for(int c=b+1;c<=last;c++)visit(c);
        }
      }
      // Either outer cut fixed. Relative offsets work in both directions.
      auto sweep=[&]<int dir>(){
        int cnt=min(reach,dir>0?n-k+1:k-1);
        auto at=[&](int i){return p[dir>0?k+i:k-1-i];};
        auto weight=[&](int x,int y){return dir>0?arc[x][y]:arc[y][x];};
        auto old=[&](int i){return cached[dir>0?k+i:k-2-i];};
        auto sum=[&](const i64* a,int i){return a[k-1+dir*i]-a[k-1];};
        int l=at(-1),r=at(0),room=n,seen=0;
        if(!sparse){
          for(int x=1;x<cnt;x++){
            int h=at(x-1);
            room=min(room,dir>0?hi[h]-(k+x-1):k-x-lo[h]);
            if(!room)break;
            double a=weight(l,at(x)),base=a-old(x-1);
            i64 L=sum(sumL,x),P=sum(sumP,x);
            int z=x;
            for(;z<min(cnt,x+room);z++){
              if(z>seen){
                int v=at(z);
                int bound=dir>0?k+z-lo[v]:hi[v]-(k-1-z);
                for(int w:dir>0?pre[v]:post[v]){
                  int i=dir>0?pos[w]-k:k-1-pos[w];
                  if(i>=0)bound=min(bound,i);
                }
                slack[z]=bound;after[z]=weight(v,r);gainR[z]=after[z]-old(z);
                mass[z]=sum(sumL,z+1);fees[z]=sum(sumP,z+1);seen=z;
              }
              if(slack[z]<x)break;
              double c=weight(h,at(z+1)),d=base+gainR[z]+c;
              i64 cost=mass[z]*P-fees[z]*L;
              if(dir>0)test(k,k+x,k+z+1,a,after[z],c,d,cost);
              else test(k-z-1,k-x,k,c,after[z],a,d,-cost);
            }
            trials+=z-x;
          }
          return;
        }
        int next=cnt;
        for(int z=cnt-1;z>0;z--){
          int v=at(z);
          int bound=dir>0?k+z-lo[v]:hi[v]-(k-1-z);
          for(int w:dir>0?pre[v]:post[v]){
            int i=dir>0?pos[w]-k:k-1-pos[w];
            if(i>=0)bound=min(bound,i);
          }
          slack[z]=bound;after[z]=weight(v,r);gainR[z]=after[z]-old(z);
          mass[z]=sum(sumL,z+1);fees[z]=sum(sumP,z+1);
          if(gainR[z]>cutoff)next=z;
          good[z]=next;
          // First illegal end starting at z. Previously certified
          // intervals remain feasible when the required shift shrinks.
          int t=z;
          while(t<cnt&&slack[t]>=z)t=t+1<cnt?boundX[t+1]:cnt;
          boundX[z]=t;
        }
        for(int x=1;x<cnt;x++){
          int h=at(x-1);
          room=min(room,dir>0?hi[h]-(k+x-1):k-x-lo[h]);
          if(!room)break;
          double a=weight(l,at(x)),base=a-old(x-1);
          i64 L=sum(sumL,x),P=sum(sumP,x);
          auto visit=[&](int z){
            double c=weight(h,at(z+1)),d=base+gainR[z]+c;
            i64 cost=mass[z]*P-fees[z]*L;
            if(dir>0)test(k,k+x,k+z+1,a,after[z],c,d,cost);
            else test(k-z-1,k-x,k,c,after[z],a,d,-cost);
          };
          int end=min(boundX[x],x+room);
          trials+=end-x;
          if(x>2&&base<cutoff){
            int z=x;
            for(;z<min(x+2,end);z++)visit(z);
            while(z<end){
              z=good[z];if(z>=end)break;
              visit(z++);
            }
          }else for(int z=x;z<end;z++)visit(z);
        }
      };
      sweep.template operator()<1>();sweep.template operator()<-1>();
      int D=0;
      if(pick(4)==0){
        int R=49;
        double bestPair=NEG;
        int left=0,right=0;
        for(int q=max(2,k-R);q<=min(n,k+R);q++){
          int a=min(k,q),c=max(k,q);
          if(c-a<2||lo[p[c]]>a||hi[p[a]]<a+2)continue;
          double x=arc[p[a-1]][p[c]],y=arc[p[c-1]][p[a]];
          double score=x+y-cached[q-1]-.56*min(x,y)+thermalNoise(temp);
          if(score<=bestPair)continue;
          bool ok=true;
          for(int v:pre[p[c]])if(pos[v]>=a){ok=false;break;}
          if(ok)bestPair=score,left=a,right=c;
        }
        if(left){
          int a=left,c=right,last=c,dist=c-a;
          int back[MAXN],forth[MAXN],room=n,far=0;
          for(int d=c;d<=min(n,c+R);d++){
            if(d-lo[p[d]]<dist)break;
            bool ok=true;
            for(int v:pre[p[d]])if(pos[v]>=a&&pos[v]<c){ok=false;break;}
            if(!ok)break;
            last=d+1;
          }
          back[c]=forth[c]=n;
          for(int i=c-1;i>a;i--){
            back[i]=min(back[i+1],i-lo[p[i]]);
            forth[i]=min(forth[i+1],hi[p[i]]-i);
          }
          i64 L=sumL[c-1]-sumL[a-1],P=sumP[c-1]-sumP[a-1];
          double x=arc[p[a-1]][p[c]],y=arc[p[c-1]][p[a]];
          double base=x+y-cached[a-1]-cached[c-1]+cached[k-1];
          for(int b=a+1;b<c&&last>c;++b){
            int u=p[b-1];room=min(room,hi[u]-b+1);
            for(int v:post[u]){
              if(pos[v]>=c)last=min(last,pos[v]);else far=max(far,pos[v]);
            }
            if(far>=b)continue;
            int hiD=min({last,room+b,dist+b+forth[b]});
            for(int d=max(c+1,dist+b-back[b]);d<=hiD;d++){
              i64 cost=(sumL[d-1]-sumL[b-1])*P-(sumP[d-1]-sumP[b-1])*L;
              if(cost>margin||(a==lastA&&d==lastC))continue;
              double z=arc[p[b-1]][p[d]],w=arc[p[d-1]][p[b]];
              double weak=min({x,y,w,d<=n?z:1e9});
              double val=base+z+w-cached[b-1]-cached[d-1]-rate*cost-rebate*weak+thermalNoise(temp);
              if(val<=high)continue;
              auto delta=[&](int s,int t){return id(p[s-1],p[t])^id(p[s-1],p[s]);};
              unsigned h=key^delta(a,c)^delta(b,d)^delta(c,a)^delta(d,b);
              if(!h)continue;
              high=val;chosen=h;A=a;B=b;C=c;D=d;dc=cost;
              mark=weak==x?a:weak==y?a+d-b:weak==w?a+d-c:d;
            }
          }
        }
      }
      if(D){
        if(!past)origin=cur;
        first=min(first,A);past=max(past,D);
        for(int i:{A,B,C,D}){until[p[i-1]]=j+6;banned[p[i-1]]=p[i];}
        auto diff=[&](auto& m){
          auto d=[&](int a,int c){return m[p[a-1]][p[c]]-m[p[a-1]][p[a]];};
          return d(A,C)+d(B,D)+d(C,A)+d(D,B);
        };
        cur.gain+=diff(gain);cur.risk+=diff(risk);cur.cost+=dc;
        rotate(p+A,p+C,p+D);
        rotate(p+A+D-C,p+B+D-C,p+D);updated(A,D);
        C=D;
      }else{
        if(!A)break;
        if(!past)origin=cur;
        first=min(first,A);past=max(past,C);
        for(int i:{A,B,C}){until[p[i-1]]=j+6;banned[p[i-1]]=p[i];}
        auto delta=[&](auto& m){
          return m[p[A-1]][p[B]]+m[p[B-1]][p[C]]+m[p[C-1]][p[A]]
             -m[p[A-1]][p[A]]-m[p[B-1]][p[B]]-m[p[C-1]][p[C]];
        };
        cur.cost+=dc;cur.gain+=delta(gain);cur.risk+=delta(risk);
        rotate(p+A,p+B,p+C);updated(A,C);
      }
      k=mark;key=chosen;lastA=A;lastC=C;
      double merit=(cur.score-initial)*scale;
      if(merit>peak){peak=merit;winner=cur;}
      if(merit<peak-2.9*sigma||merit<-4*sigma)break;
    }
    if(depth)competition+=.035*(double(trials)/depth-competition);
    if(!past)return;
    bool reject=peak<0&&-peak>-log(unit()+1e-10)*accept;
    if(!reject&&winner.score<=cur.score)return;
    cur=reject?origin:winner;
    syncRange(first,past);
  }
  // Dynamic programming on the union of recent orders. Each layer stores
  // distinct (visited set, last vertex) labels. Verify the full result in case
  // of a collision. Only a true improvement is allowed into the archive.
  static constexpr int W=16;
  int paths[W+1][MAXN],snap=0;
  uint64_t code[MAXN]{};
  void recombine(const Route &sample,bool force=false){
    if(best.p.empty()||sample.p.empty()||elapsed()>=limit)return;
    if(!snap){
      uint64_t x=3219;
      for(int i=0;i<n;i++){x^=x<<13;x^=x>>7;x^=x<<17;code[i]=x;}
    }
    copy_n(sample.p.data(),n+2,paths[snap%W]);++snap;
    if(!force&&snap%12)return;
    int b=min(W,snap);copy_n(best.p.data(),n+2,paths[b++]);
    uint64_t keys[W+1]{};
    i64 prefix[W+1]{};
    double val[2][W+1]{};
    unsigned char back[MAXN][W+1];
    double total=.001*(quality+best.gain),w=total/budget,r=total*.000002;
    for(int i=1;i<=n;i++){
      int heads[64]{},next[W+1],head[W+1];
      int s=i&1,f=1-s;
      for(int a=0;a<b;a++){
        int h=keys[a]&63,z=heads[h]-1;
        while(z>=0&&(keys[z]!=keys[a]||paths[z][i-1]!=paths[a][i-1]))z=next[z];
        if(z>=0){if(val[f][head[z]]<val[f][a])head[z]=a;continue;}
        next[a]=heads[h]-1;heads[h]=a+1;head[a]=a;
      }
      for(int a=0;a<b;a++){
        int v=paths[a][i];
        double high=NEG;
        for(int z=heads[keys[a]&63]-1;z>=0;z=next[z])if(keys[z]==keys[a]){
          int u=paths[z][i-1];
          double e=val[f][head[z]]+.001*gain[u][v]-r*risk[u][v];
          if(e>high){high=e;back[i][a]=head[z];}
        }
        val[s][a]=high-w*(prefix[a]*price[v]);prefix[a]+=length[v];
      }
      for(int a=0;a<b;a++)keys[a]^=code[paths[a][i]];
    }
    Route x=best;double* row=val[n&1];int a=max_element(row,row+b)-row;
    for(int i=n;i>0;--i){x.p[i]=paths[a][i];a=back[i][a];}
    evaluate(x);
    if(x.score>best.score+1e-12&&validate(x))record(x);
  }
  // Balas-Simonetti restricted ordering, optionally contracting strong arcs.
  // b is the first block not yet placed. We may pick any of the first k
  // blocks from b, and mask records which ones have already been placed.
  void interleave(int k,int blockCount,double temp){
    if(n<2||elapsed()>=limit)return;
    int m=clamp(blockCount,2,n);
    k=clamp(k,2,min(m,10));
    const int masks=1<<(k-1),stride=2*k,ring=(k+1)*masks;
    int at[MAXN],owner[MAXN],low[MAXN],high[MAXN],need[MAXN]{};
    at[0]=1;at[m]=n+1;
    if(m==n){
      for(int i=1;i<m;i++)at[i]=i+1;
    }else{
      pair<double,int> cuts[MAXN];
      double jitter=(.09+.34*unit())*sigma;
      for(int i=1;i<n;i++)cuts[i-1]={cached[i]+thermalNoise(jitter),i+1};
      nth_element(cuts,cuts+m-1,cuts+n-1);
      for(int i=1;i<m;i++)at[i]=cuts[i-1].second;
      sort(at+1,at+m);
    }
    auto& p=cur.p;
    for(int j=0;j<m;j++){
      low[j]=1;high[j]=n;
      for(int i=at[j];i<at[j+1];i++){
        int v=p[i];owner[v]=j;
        low[j]=max(low[j],lo[v]-(i-at[j]));
        high[j]=min(high[j],hi[v]-(i-at[j]));
        for(int u:pre[v]){
          int d=j-owner[u];
          if(d>0&&d<k)need[j]|=1<<(k-1-d);
        }
      }
    }
    // The order within a block is fixed, so all its internal costs
    // are constant. Sample each perturbed link once per pass.
    struct Storage{
      vector<unsigned char> parent;
      vector<unsigned> open;
      vector<double> dp;
      double edges[MAXN][30];
    };
    static Storage buf;
    buf.parent.resize((m+1)*masks*stride);
    buf.open.assign(ring,0);
    buf.dp.resize(ring*stride);
    for(int j=0;j<m;j++){
      for(int i=max(-1,j-stride);i<min(m,j+k);i++){
        int u=p[at[i+1]-1],v=p[at[j]];
        buf.edges[j][stride+i-j]=arc[u][v]+(temp>0?thermalNoise(temp):0.);
      }
    }
    auto* dp=buf.dp.data();
    auto* open=buf.open.data();
    auto* parent=buf.parent.data();
    open[0]=1u<<(k-1);dp[k-1]=0.;
    int starts[512];i64 tokens[512];
    for(int b=0;b<m;b++){
      if((b&31)==0&&elapsed()>=limit)return;
      int row=(b%(k+1))*masks;
      int width=1<<min(k-1,m-b-1);
      starts[0]=at[b];tokens[0]=sumL[at[b]-1];
      for(int sub=0;sub<width;sub++){
        if(sub){
          int j=b+1+__builtin_ctz(sub),prev=sub&(sub-1);
          starts[sub]=starts[prev]+at[j+1]-at[j];
          tokens[sub]=tokens[prev]+sumL[at[j+1]-1]-sumL[at[j]-1];
        }
        unsigned lasts=open[row+sub];
        if(!lasts)continue;
        open[row+sub]=0;
        double* from=dp+(row+sub)*stride;
        int mask=sub*2;
        for(int avail=(width*2-1)^mask;avail;avail&=avail-1){
          int d=__builtin_ctz(avail),j=b+d;
          if(starts[sub]<low[j]||starts[sub]>high[j]||
             ((need[j]>>(k-1-d))&~mask))continue;
          double* e=buf.edges[j]+k-d;
          int prev=__builtin_ctz(lasts);
          double value=from[prev]+e[prev];
          for(unsigned rest=lasts&(lasts-1);rest;rest&=rest-1){
            int u=__builtin_ctz(rest);
            double x=from[u]+e[u];
            if(x>value){prev=u;value=x;}
          }
          value-=rate*double(tokens[sub])*(sumP[at[j+1]-1]-sumP[at[j]-1]);
          int marked=mask|(1<<d),step=__builtin_ctz(~marked);
          int nb=b+step,ns=marked>>(step+1),last=k+d-step;
          int slot=(nb%(k+1))*masks+ns;
          // Removing the last block uniquely identifies the
          // preceding (b, mask), so no other write can compete.
          open[slot]|=1u<<last;
          dp[slot*stride+last]=value;
          parent[(nb*masks+ns)*stride+last]=(unsigned char)prev;
        }
      }
    }
    int end=(m%(k+1))*masks,last=-1;
    double value=NEG;
    for(unsigned a=open[end];a;a&=a-1){
      int u=__builtin_ctz(a),j=m+u-k;
      double x=dp[end*stride+u]+arc[p[at[j+1]-1]][p[n+1]];
      if(x>value){last=u;value=x;}
    }
    if(last<0)return;
    Route trial;trial.p.resize(n+2);trial.p[0]=p[0];trial.p[n+1]=p[n+1];
    int b=m,mask=0,out=n+1;
    for(int i=m;i>0;--i){
      int j=b+last-k;
      out-=at[j+1]-at[j];
      copy(p.begin()+at[j],p.begin()+at[j+1],trial.p.begin()+out);
      last=parent[(b*masks+(mask>>1))*stride+last];
      if(j<b){
        int step=b-j;
        mask=(mask<<step)|((1<<step)-2);
        b=j;
      }else mask^=1<<(j-b);
    }
    if(trial.p==p)return;
    evaluate(trial);
    if(trial.cost<=budget||trial.cost<cur.cost){
      cur=move(trial);
      updated(1,n+1);
    }
  }
  // Minimum-cost assignment, returning the row of each column.
  vector<int> match(const vector<double>& cost,int m){
    vector<double> u(m+1),v(m+1),d(m+1);
    vector<int> got(m+1),prev(m+1),mark(m+1);
    for(int i=1;i<=m;i++){
      got[0]=i;
      int j=0;
      fill_n(d.data(),m+1,1e50);
      do{
        mark[j]=i;
        int a=got[j],h=0;
        double delta=1e50;
        for(int b=1;b<=m;b++)if(mark[b]!=i){
          double x=cost[(a-1)*m+b-1]-u[a]-v[b];
          if(x<d[b])d[b]=x,prev[b]=j;
          if(d[b]<delta||(d[b]==delta&&!got[b]))h=b,delta=d[b];
        }
        for(int b=0;b<=m;b++){
          if(mark[b]==i)u[got[b]]+=delta,v[b]-=delta;
          else d[b]-=delta;
        }
        j=h;
      }while(got[j]);
      do{got[j]=got[prev[j]];j=prev[j];}while(j);
    }
    for(int i=0;i<m;i++)got[i]=got[i+1]-1;
    got.pop_back();return got;
  }
  // A cycle cover can solve nearly unconstrained, cost-insensitive cases
  // after joining the cycles by exchanging their outgoing links.
  void cover(){
    int m=n+1;
    vector<double> c(m*m,1e7);
    for(int i=0;i<m;i++)for(int j=0;j<m;j++){
      if(i==j)continue;
      bool ok=i==n?lo[j]==1:j==n?hi[i]==n:
        lo[i]<hi[j]&&lo[j]<=hi[i]+1&&!anc[i][j]&&(desc[i]&anc[j]).none();
      if(ok)c[i*m+j]=-arc[i][j];
    }
    auto a=match(c,m);
    int next[MAXN],id[MAXN];
    for(int j=0;j<m;j++)next[a[j]]=j;
    for(;;){
      fill_n(id,m,-1);
      int count=0;
      for(int i=0;i<m;i++)if(id[i]<0){
        int j=i;do{id[j]=count;j=next[j];}while(j!=i);
        ++count;
      }
      if(count==1)break;
      if(elapsed()>=limit)return;
      double low=1e50;int x=0,y=0;
      for(int i=0;i<m;i++)for(int j=0;j<i;j++)if(id[i]!=id[j]){
        int p=next[i],q=next[j];
        double d=c[i*m+q]+c[j*m+p]-c[i*m+p]-c[j*m+q];
        if(d<low)low=d,x=i,y=j;
      }
      swap(next[x],next[y]);
    }
    Route v;v.p.assign(n+2,n);
    for(int i=1;i<=n;i++)v.p[i]=next[v.p[i-1]];
    evaluate(v);
    if(validate(v))record(v);
  }
  void slotMatch(){
    auto& p=cur.p;
    vector<int> s;
    for(int i=1;i<=n;i++)if(lo[p[i]]<hi[p[i]]){
      s.push_back(i);++i;
    }
    int m=int(s.size());if(m<2)return;
    vector<double> c(m*m,1e9);
    for(int i=0;i<m;i++){
      int u=p[s[i]],l=lo[u],r=hi[u];
      for(int v:pre[u])l=max(l,pos[v]+1);
      for(int v:post[u])r=min(r,pos[v]-1);
      for(int j=0;j<m;j++){
        int t=s[j];
        if(t<l||t>r)continue;
        c[i*m+j]=rate*(sumL[t-1]*price[u]+(sumP[n]-sumP[t])*length[u])
              -arc[p[t-1]][u]-arc[u][p[t+1]];
      }
    }
    auto order=match(c,m);
    Route v=cur;
    for(int j=0;j<m;j++)v.p[s[j]]=p[s[order[j]]];
    evaluate(v);
    if(validate(v))record(v);
  }
  bool pins=false;
  int chunk(){
    int k=pick(100);return k<50?1:k<73?2:k<88?3:min(n,4+pick(10));
  }
  void local(double temp){
    int size=chunk(),at=pivot(1,n-size+1);
    auto value=[&](int a,int len){
      return arc[cur.p[a-1]][cur.p[a+len]]-cached[a-1]-cached[a+len-1];
    };
    double high=value(at,size);
    for(int j=1;j<(pins?2:9);j++){
      int len=j==1?size:chunk(),a=pivot(1,n-len+1);
      double g=value(a,len);
      if(g>high){high=g;at=a;size=len;}
    }
    double t=pins?temp:temp*1.135;
    if(pick(100)<(pins?57:75))insertBlock(at,size,t);
    else exchangeBlocks(at,size,pick(100)<65?size:chunk(),t);
  }
  // Measure both edge turnover and loss to the best feasible order.
  double walk(double end,double temp,double f){
    int links[MAXN];
    auto mark=[&](){for(int i=1;i<=n;i++)links[cur.p[i]]=cur.p[i-1];};
    double from=elapsed(),tick=from+.010,init=temp;
    mark();
    for(int j=0,jump=0;;j++){
      if((j&63)==0){
        double now=elapsed();if(now>=end)break;
        if(f<0)temp=init*exp(-1.4*(now-from)/(end-from));
        else{
          if(j&&!(j&2047)){
            recombine(cur);
            if(!(j&8191)){
              int blocks=n*(1+pick(3))/4;
              interleave(5,blocks,.48*temp*sigma);
            }
          }
          if(now>=tick){
            int diff=0;
            for(int i=1;i<=n;i++)diff+=links[cur.p[i]]!=cur.p[i-1];
            double wish=(.34)*exp(-1.7*f);
            double err=clamp(1.-diff/(n*wish),-1.5,1.);
            double gap=(best.score-cur.score)*.001*(quality+best.gain)/(n*sigma);
            double target=.045*exp(-f*3.55);
            double e=clamp(1.-gap/target,-2.,1.);
            err=.5*(err+e);
            temp=clamp(temp*exp(.027*err),costRange<.035?.028:.079,.46);
            mark();tick=now+.010;
          }
        }
      }
      if(j==jump){
        if(elapsed()>=end)break;
        double w=clamp((competition-55.)/(competition+470.),0.,1.);
        jump+=pins?72:int(27-23*w);
        double select=.340-.192*w;
        double accept=.72+.47*w;
        routeChain(21+pick(34),160,temp*sigma*select,11,temp*sigma*accept);
      }else local(temp*sigma);
    }
    return temp;
  }
  // Optimize an interval as a path on variable-size blocks. A fixed
  // pair contributes max(0,L_i P_j-L_j P_i) above Smith's lower bound.
  // Charge all future inversions of i when i enters the prefix.
  void runBeam(){
    int mode=pick(8);
    static constexpr int M=64,W=256,H=8192;
    using U=uint64_t;
    int wanted=(mode&1)?32:16;
    int m=min(n,wanted+pick(wanted));
    int size=min(n,m+((mode&2)?pick(2*m+1):pick(1+m/4)));
    int l=1+pick(n-size+1),r=l+size;
    auto &p=best.p;
    int cut[M+1],owner[MAXN],a[M],b[M],len[M],head[M],tail[M];
    i64 L[M]{},P[M]{},raw[M][M],spent=0;
    U need[M]{};
    double scale=max(1.,.001*(quality+best.gain)),rate=scale/budget;
    auto w=[&](int u,int v){return .001*gain[u][v]-.000002*scale*risk[u][v];};
    pair<double,int> gaps[MAXN];
    double jitter=(.10+.50*unit())*sigma;
    for(int k=l+1;k<r;k++)gaps[k-l-1]={w(p[k-1],p[k])+thermalNoise(jitter),k};
    if(m<size)nth_element(gaps,gaps+m-1,gaps+size-1);
    cut[0]=l;cut[m]=r;
    for(int i=1;i<m;i++)cut[i]=gaps[i-1].second;
    sort(cut+1,cut+m);
    head[m]=p[r];tail[m]=p[l-1];
    fill_n(owner,n,-1);
    for(int i=0;i<m;i++){
      int k=cut[i];
      a[i]=l;b[i]=r-1;len[i]=cut[i+1]-k;
      head[i]=p[k];tail[i]=p[cut[i+1]-1];
      for(int j=k;j<cut[i+1];j++){
        int v=p[j];L[i]+=length[v];P[i]+=price[v];
        a[i]=max(a[i],lo[v]+k-j);b[i]=min(b[i],hi[v]+k-j);
        for(int u:pre[v])if(owner[u]>=0&&owner[u]!=i)need[i]|=U(1)<<owner[u];
        owner[v]=i;
      }
    }
    int width=(mode&4)?256:48;
    float pen[M][M]{},edge[M][M],row[M]{},col[M]{};
    for(int i=0;i<m;i++)for(int j=0;j<m;j++){
      raw[i][j]=max<i64>(0,L[i]*P[j]-P[i]*L[j]);
      pen[j][i]=float(rate*raw[i][j]);
      if(i<j)spent+=raw[i][j];
    }
    for(int i=0;i<=m;i++)for(int j=0;j<=m;j++){
      bool ok=i==m?j<m&&a[j]<=l:j==m?b[i]+len[i]>=r:
        i!=j&&a[i]+len[i]<=b[j]&&b[i]+len[i]>=a[j]&&!(need[i]>>j&1);
      edge[i][j]=ok?float(w(tail[i],head[j])):-1.e10f;
    }
    // Row/column reductions bias the beam toward rare links. All full
    // paths use every row and column once, so their order is preserved.
    for(int it=0;it<4;it++){
      float y[M];fill_n(y,m+1,-1.e15f);
      for(int i=0;i<=m;i++){
        float x=-1.e15f;
        for(int j=0;j<=m;j++){
          x=max(x,edge[i][j]-col[j]);y[j]=max(y[j],edge[i][j]-row[i]);
        }
        row[i]+=.58f*(x-row[i]);
      }
      for(int j=0;j<=m;j++)col[j]+=.55f*(y[j]-col[j]);
    }
    for(int i=0;i<=m;i++)for(int j=0;j<=m;j++)edge[i][j]-=row[i]+col[j];
    struct Node{U left;int last,t;float score;float rem[M];};
    struct Move{float score;int par,v;U mask;};
    struct Parent{short id,v;};
    struct Space{Node states[2][W];Parent prev[M][W];Move pool[3*W+2];int stamp[H],idx[H],epoch;};
    static Space mem{};
    Node *from=mem.states[0],*to=mem.states[1];Move* pool=mem.pool;
    U full=(U(1)<<m)-1;
    from[0]={full,m,l,0,{}};
    for(int j=0;j<m;j++)for(int i=0;i<m;i++)from[0].rem[i]+=pen[j][i];
    int count=1;
    U open[MAXN]{},late[MAXN]{};
    for(int t=l;t<r;t++)for(int i=0;i<m;i++){
      if(a[i]<=t)open[t]|=U(1)<<i;
      if(b[i]<t)late[t]|=U(1)<<i;
    }
    auto cmp=[](const Move& x,const Move& y){return x.score>y.score;};
    for(int d=0;d<m;d++){
      if((d&7)==0&&elapsed()>=limit)return;
      int used=0;
      ++mem.epoch;
      float threshold=-1.e9f;
      for(int z=0;z<count;z++){
        auto &s=from[z];
        if(late[s.t]&s.left)continue;
        U todo=s.left&open[s.t];
        for(;todo;todo&=todo-1){
          int v=__builtin_ctzll(todo);
          float score=s.score+edge[s.last][v]-s.rem[v];
          if(d==m-1)score+=edge[v][m];
          if(score<=threshold||(need[v]&s.left))continue;
          U left=s.left^(U(1)<<v);
          if(left&&(late[s.t+len[v]]&left))continue;
          int slot=((left*0x9e3779b185ebca87ULL)>>51)^(v*131);
          slot&=H-1;
          if(mem.stamp[slot]==mem.epoch){
            Move& x=pool[mem.idx[slot]];
            if(x.mask==left&&x.v==v){
              if(x.score<score){x.score=score;x.par=z;}
              continue;
            }
          }
          mem.stamp[slot]=mem.epoch;mem.idx[slot]=used;
          pool[used++]={score,z,v,left};
          if(used==3*width){
            nth_element(pool,pool+width,pool+used,cmp);
            used=width;threshold=pool[width].score;++mem.epoch;
          }
        }
      }
      if(!used)return;
      if(used>width)nth_element(pool,pool+width,pool+used,cmp);
      count=min(width,used);
      for(int z=0;z<count;z++){
        auto x=pool[z];auto& s=from[x.par];auto& q=to[z];
        q.left=x.mask;q.last=x.v;q.t=s.t+len[x.v];q.score=x.score;
        mem.prev[d][z]={short(x.par),short(x.v)};
        for(int i=0;i<m;i++)q.rem[i]=s.rem[i]-pen[x.v][i];
      }
      swap(from,to);
    }
    double target=edge[m][0]+edge[m-1][m]-rate*spent;
    for(int i=1;i<m;i++)target+=edge[i-1][i];
    Route win;
    for(int z=0;z<count;z++)if(from[z].score>=target-.03){
      int t=r,h=z;
      Route y=best;
      for(int j=m-1;j>=0;j--){
        auto q=mem.prev[j][h];h=q.id;t-=len[q.v];
        copy_n(p.data()+cut[q.v],len[q.v],y.p.data()+t);
      }
      evaluate(y);
      if(y.score>best.score&&y.score>win.score&&validate(y))win=move(y);
    }
    if(!win.p.empty())record(win);
  }
  // Build a complete order in either direction. The cost of each
  // unordered pair is split into its unavoidable part and a surcharge
  // paid as soon as its less economical member is chosen first.
  void rebuild(bool rev,int W,double tilt,double deadline,int variant){
    using B=bitset<MAXN>;
    struct Label{
      B seen,ready;
      uint64_t hash;
      float value,loss,rem[MAXN];
      int last;
    };
    struct Move{float key,value,loss;int parent,u;};
    const auto &earlier=rev?desc:anc;
    int start[MAXN],due[MAXN],line[MAXN],next[MAXN][13];
    int idx[MAXN];uint64_t z[MAXN];
    B open[MAXN],expire[MAXN],initial;
    double scale=.001*max(quality+best.gain,1);
    double coeff=scale/budget;
    i64 floor=baseCost;
    struct Mat{float a[MAXN][MAXN],pen[MAXN][MAXN];};
    static Mat M;
    float row[MAXN]{},col[MAXN]{};
    for(int i=0;i<n;i++){
      start[i]=rev?n+1-hi[i]:lo[i];
      due[i]=rev?n+1-lo[i]:hi[i];
      if(earlier[i].none())initial[i]=true;
      open[start[i]].set(i);
      expire[due[i]].set(i);
      line[i]=best.p[rev?n-i:i+1];idx[line[i]]=i;
      z[i]=(uint64_t(draw())<<32)|draw();
    }
    for(int k=1;k<=n;k++)open[k]|=open[k-1];
    for(int i=0;i<n;i++)for(int j=0;j<i;j++){
      i64 x=length[i]*price[j],y=length[j]*price[i];
      if(rev)swap(x,y);
      i64 low=earlier[j][i]||due[i]<=start[j]?x:earlier[i][j]||due[j]<=start[i]?y:min(x,y);
      floor+=low;
      M.pen[j][i]=coeff*max<i64>(0,x-low);
      M.pen[i][j]=coeff*max<i64>(0,y-low);
    }
    float allowed=coeff*(budget-floor);
    float rg=.000002*scale;
    for(int i=0;i<=n;i++)for(int j=0;j<=n;j++){
      bool ok=i==n?j<n&&start[j]==1:j==n?due[i]==n:i!=j&&start[i]<due[j]&&start[j]<=due[i]+1
        &&!earlier[i][j]&&(earlier[j]&(rev?anc[i]:desc[i])).none();
      int u=rev?j:i,v=rev?i:j;
      M.a[i][j]=ok?.001f*gain[u][v]-rg*risk[u][v]:-1e8f;
    }
    for(int it=0;it<6;it++){
      float y[MAXN];fill_n(y,n+1,-1e10f);
      for(int i=0;i<=n;i++){
        float x=-1e10f;
        for(int j=0;j<=n;j++){
          float w=M.a[i][j];
          if(i<n&&j<n)w-=float(sigma*.006)*abs(idx[i]-idx[j]);
          x=max(x,w-col[j]);y[j]=max(y[j],w-row[i]);
        }
        row[i]+=.55f*(x-row[i]);
      }
      for(int i=0;i<=n;i++)col[i]+=.55f*(y[i]-col[i]);
    }
    for(int i=0;i<=n;i++){
      int order[MAXN];iota(order,order+n,0);
      for(int j=0;j<=n;j++)M.a[i][j]-=row[i]+col[j];
      partial_sort(order,order+12,order+n,[&](int u,int v){return M.a[i][u]>M.a[i][v];});
      copy_n(order,12,next[i]);
    }
    struct Parent{short p,v;};
    vector<Parent> prev((n+1)*W);
    vector<Label> layer(W),out(W);
    vector<Move> pool(3*W+1);
    vector<int> ids(65536,-1);
    auto &root=layer[0];root.last=n;root.ready=initial;
    for(int j=0;j<n;j++)for(int i=0;i<n;i++)root.rem[i]+=M.pen[j][i];
    auto cmp=[](const Move&a,const Move&b){return a.key>b.key;};
    int count=1;
    for(int k=1;k<=n;k++){
      if(elapsed()>=deadline)return;
      int cnt=0;
      float threshold=-1e7;
      for(int t=0;t<count;t++){
        auto& s=layer[t];
        B cand=open[k]&s.ready;
        B must=expire[k]&~s.seen;
        if(must.any()){
          if(must.count()>1)continue;
          cand&=must;
        }
        for(int u=int(cand._Find_first());u<n;u=int(cand._Find_next(u))){
          float loss=s.loss+s.rem[u];
          if(loss>allowed+.2f)continue;
          float value=s.value+M.a[s.last][u]-float(tilt)*s.rem[u];
          float key=value;
          if(k==n)key+=M.a[u][n];
          else{
            if(variant&1){
              float f=-sigma*1.5;
              for(int q=0;q<12;q++){
                int v=next[u][q];
                if(!s.seen[v]&&start[v]<=k+1){
                  f=max(f,M.a[u][v]-.3f*(s.rem[v]-M.pen[u][v]));
                  if(f>=M.a[u][v]-.05f)break;
                }
              }
              key+=.45f*f;
            }
            if(variant&2)key+=float(sigma)*.48f/(1+due[u]-k);
          }
          if(key<=threshold)continue;
          uint64_t h=s.hash+z[u]+z[u]*77659;
          int b=int(h>>48),i=ids[b];
          if(i>=0&&i<cnt&&pool[i].u==u&&layer[pool[i].parent].hash==s.hash){
            if(key>pool[i].key)pool[i]={key,value,loss,t,u};
            continue;
          }
          ids[b]=cnt;pool[cnt++]={key,value,loss,t,u};
          if(cnt==3*W){
            nth_element(pool.begin(),pool.begin()+W,pool.begin()+cnt,cmp);
            threshold=pool[W].key;cnt=W;
          }
        }
      }
      if(!cnt)return;
      if(cnt>W)nth_element(pool.begin(),pool.begin()+W,pool.begin()+cnt,cmp);
      count=min(W,cnt);
      for(int t=0;t<count;t++){
        auto [key,value,loss,j,u]=pool[t];
        auto &a=layer[j],&b=out[t];
        b.hash=a.hash+z[u];b.seen=a.seen;b.seen.set(u);
        b.ready=a.ready;b.ready.reset(u);b.value=value;b.loss=loss;b.last=u;
        for(int v:rev?pre[u]:post[u])if((earlier[v]&~b.seen).none())b.ready.set(v);
        for(int i=0;i<n;i++)b.rem[i]=a.rem[i]-M.pen[u][i];
        prev[k*W+t]={short(j),short(u)};
      }
      swap(layer,out);
    }
    Route v;v.p.assign(n+2,n);
    for(int t=0;t<count;t++){
      int i=t;
      for(int k=n;k;k--){
        auto a=prev[k*W+i];v.p[rev?n+1-k:k]=a.v;i=a.p;
      }
      evaluate(v);if(v.score>best.score&&validate(v))record(v);
    }
  }
  void solve(){
    prepare();
    if(initialize())return;
    if(best.p.empty())budgetRepair(limit);
    if(best.p.empty())return;
    cur=best;refresh();candidates();
    int fixed=0;for(int i=0;i<n;i++)fixed+=lo[i]==hi[i];
    pins=fixed*24>=n;
    bool flat=costRange<.035;
    if(costRange<.085&&n>17&&elapsed()<.12*limit){
      weights(1,0,0,false);cover();cur=best;refresh();
    }
    if(!flat&&n>17&&elapsed()<.2*limit){
      cur=cheapest;refresh();weights(2.6,0,0,false);
      walk(min(limit,elapsed()+limit*.043),.46,-1);
      cur=best;refresh();
    }
    double begin=elapsed(),duration=(limit-begin)*(n>=165?.82:.93);
    int phases=24;
    double temp=flat?.135:.315;
    for(int z=0;z<phases&&elapsed()<limit;z++){
      double f=double(z)/(phases-1),g=.13+.87*f;
      bool dual=!flat;
      if(flat&&n>=150)weights(1,.91-.20*g,.26+.49*g,dual);
      else weights(1,.78*(1-g),.40+1.2*g,dual);
      double stop=min(limit,begin+duration*(z+1)/phases);
      temp=walk(stop,temp,f);
      double gap=(best.score-cur.score)*.001*(quality+best.gain)/(n*sigma);
      double goal=.04*exp(-3.5*f);
      bool checkpoint=z==phases/2-1||z==phases-1;
      if(checkpoint){if(pins&&elapsed()+.030<limit)slotMatch();}
      if(checkpoint||(gap>5*goal&&f>.32)){cur=best;refresh();}
    }
    int dependencies=0;
    for(int i=0;i<n;i++)dependencies+=pre[i].size();
    if(n>=40&&dependencies>=6*n){
      if(elapsed()+.30<limit){
        double stop=limit-.22;
        rebuild(false,1152,1.,stop,1);
        if(elapsed()+.09<stop)rebuild(true,950,1.,stop,1);
      }
      while(elapsed()<limit)runBeam();
      return;
    }
    while(elapsed()<limit){
      cur=best;refresh();weights(1,0,0,true);
      if(n>=165&&elapsed()+.055<limit){
        focusArea();
        double spanTime=limit*(.005+.014*span/90.);
        walk(min(limit,elapsed()+spanTime),(.245+.16*unit())*(flat?.63:1.),-1);
        focus=0;
      }else{
        if(n>17&&elapsed()+.02<limit)interleave(7,n,0);
        walk(min(limit,elapsed()+.16+.1*unit()),.17+.09*unit(),-1);
      }
    }
  }
};
int main(){
  auto begin=Clock::now();
  char buf[65536];size_t got;
  while((got=fread(buf,1,sizeof(buf),stdin))>0)inputData.append(buf,got);
  if(inputData.empty())return 0;
  auto s=make_unique<Solver>();
  s->start=begin;s->read();s->solve();
  const auto& result=s->validate(s->best)?s->best:s->cheapest;
  if(!result.p.empty())for(int i=1;i<=s->n;i++)printf("%d%c",result.p[i]+1,i==s->n?'\n':' ');
}
