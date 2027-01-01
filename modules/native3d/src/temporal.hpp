// V4 static-scene temporal lighting cache. Native resolution visibility for every frame.
// Raw, pre-filtered radiance is cached; no previous image or duplicated frames.
struct TemporalEntry {
 V world, n, albedo, color;
 uint32_t mat=~0u;
 float variance=0;
 uint8_t age=0;
};
struct TemporalState {
 vector<TemporalEntry> previous;
 Cam camera{};
 int cw=0,ch=0,grid=0;
 bool valid=false;
 void invalidate(){valid=false;previous.clear();}
};
struct TemporalGrid {
 int i0=0,i1=0;
 float w0=1,w1=0;
};
vector<TemporalGrid> gridWeights(int N,int B,int C){
 vector<TemporalGrid> out(N);
 for(int i=0;i<N;i++){
  float f=float(i-B/2)/B;int l=int(floorf(f));
  int a=clamp(l,0,C-1),b=clamp(l+1,0,C-1);
  float x0=min(N-1,a*B+B/2),x1=min(N-1,b*B+B/2);
  float wa=max(0.f,1-abs(i-x0)/B),wb=max(0.f,1-abs(i-x1)/B);
  if(a==b){wa=1;wb=0;}
  else if(wa+wb>0){float q=1/(wa+wb);wa*=q;wb*=q;}
  out[i]={a,b,wa,wb};
 }
 return out;
}
uint32_t surfaceSeed(V p,uint32_t mat,uint32_t seed){
 // Stable sampling as a surface moves through screen coordinates.
 uint32_t a=(uint32_t)(int32_t)floorf(p.x*160),b=(uint32_t)(int32_t)floorf(p.y*160),c=(uint32_t)(int32_t)floorf(p.z*160);
 return hash32(seed ^ a*73856093u ^ b*19349663u ^ c*83492791u ^ mat*2654435761u);
}
// Reproject current visible surface into previous coarse grid. Reject disocclusion,
// material, normal and world-plane mismatches; refresh age and sharp glossy lobes.
bool temporalLookup(const Scene&s,const TemporalState&hist,const Projection&prevProj,
                    const Guide&g,V eye, V&color,float&variance,int&age){
 if(!hist.valid||!g.hit.valid||s.fog>0)return false;
 auto&h=g.hit;auto&m=s.mats[h.mt];
 if(m.rough<.50f||m.metal>.22f)return false;
 V r=h.p-hist.camera.eye;float z=dot(r,prevProj.fw);
 if(z<=.001f)return false;
 float px=(dot(r,prevProj.right)/(z*prevProj.sx)+1)*.5f*prevProj.w-.5f;
 float py=(1-dot(r,prevProj.up)/(z*prevProj.sy))*.5f*prevProj.h-.5f;
 if(px<0||py<0||px>prevProj.w-1||py>prevProj.h-1)return false;
 if(dot(norm(eye-h.p),norm(hist.camera.eye-h.p))<.9985f)return false;
 float fx=(px-hist.grid/2)/hist.grid, fy=(py-hist.grid/2)/hist.grid;
 int ix=(int)floorf(fx),iy=(int)floorf(fy);
 float scale=max(.003f,z*2*prevProj.sy/prevProj.h*hist.grid);
 V c{};float total=0,var=0;age=0;
 for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){
  int x=clamp(ix+dx,0,hist.cw-1),y=clamp(iy+dy,0,hist.ch-1);
  auto&e=hist.previous[size_t(y)*hist.cw+x];
  if(e.mat!=h.mt||dot(h.n,e.n)<.985f||e.age>=12)continue;
  V d=h.p-e.world;float tangent2=dot(d,d);
  if(abs(dot(d,h.n))>.0025f+scale*.31f||tangent2>scale*scale*8.0f)continue;
  float w=max(0.f,1-abs(fx-(ix+dx)))*max(0.f,1-abs(fy-(iy+dy)));
  if(w<.001f)continue;
  V corrected=e.color;
  for(int i=0;i<3;i++)if(e.albedo[i]>.025f)corrected[i]*=clamp(g.albedo[i]/e.albedo[i],.85f,1.18f);
  c+=corrected*w;var+=e.variance*w;total+=w;age=max(age,(int)e.age);
 }
 if(total<.32f)return false;
 color=c/total;variance=var/total;return true;
}
// Separable, geometry-guided à-trous approximation. Precompute horizontal and
// vertical coefficient lookup: avoids expensive exp/pow at each 25-neighbor tap.
void denoiseTemporal(vector<Pixel>&p,const vector<TemporalEntry>&tags,int W,int H,int passes,int threads){
 if(!passes)return;
 vector<V> a(p.size()),b(p.size());
 #pragma omp parallel for schedule(static) num_threads(threads)
 for(size_t i=0;i<p.size();i++)a[i]=p[i].color;
 for(int pass=0;pass<passes;pass++){
  int step=1<<pass;
  for(int axis=0;axis<2;axis++){
   #pragma omp parallel for schedule(static) num_threads(threads)
   for(int y=0;y<H;y++)for(int x=0;x<W;x++){
    int i=y*W+x;const auto&g=p[i];auto&tag=tags[i];V sum=a[i];float total=1;
    float sigma=.12f+sqrtf(max(0.f,g.variance)/max(1,g.count))*1.5f;
    for(int k:{-2,-1,1,2}){
     int xx=x+(axis==0?k*step:0),yy=y+(axis==1?k*step:0);
     if(xx<0||xx>=W||yy<0||yy>=H)continue;
     int j=yy*W+xx;const auto&q=p[j];if(tags[j].mat!=tag.mat)continue;
     float w=abs(k)==1?.70f:.2466f;
     if(tag.mat!=~0u){
      float n=dot(g.n,q.n);if(n<.75f)continue;
      float n2=n*n,n4=n2*n2,n8=n4*n4,n16=n8*n8;w*=n16*n16;
      float dep=abs(g.depth-q.depth)/(.035f+.018f*g.depth*step);
      if(dep>4)continue;w/=1+dep+dep*dep*.5f;
      V ad=g.albedo-q.albedo;w/=1+35*dot(ad,ad);
      float ld=abs(lum(a[i])-lum(a[j]))/sigma;w/=1+ld+ld*ld*.5f;
     }
     sum+=a[j]*w;total+=w;
    }
    b[i]=sum/total;
   }
   a.swap(b);
  }
 }
 #pragma omp parallel for schedule(static) num_threads(threads)
 for(size_t i=0;i<p.size();i++)p[i].color=a[i];
}

struct TemporalReconstruct {
 const Scene&s;const RayEngine&e;const RenderOpts&o;const vector<Pixel>&coarse;
 const vector<TemporalEntry>&tags;const vector<TemporalGrid>&wx,&wy;int CW;
 V eval(const Hit&h,V dir,int x,int y,uint64_t&fallbacks,uint64_t&samples)const{
  if(!h.valid)return env(s,dir);
  V albedo=basecolor(s.mats[h.mt],h.p);auto X=wx[x],Y=wy[y];
  int xids[2]={X.i0,X.i1},yids[2]={Y.i0,Y.i1};
  float xs[2]={X.w0,X.w1},ys[2]={Y.w0,Y.w1};
  V sum{};float wsum=0,tol=.022f+.018f*h.t;
  for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){
   float w=xs[dx]*ys[dy];if(w<=0)continue;int i=yids[dy]*CW+xids[dx];
   auto&q=coarse[i];if(tags[i].mat!=h.mt)continue;
   float nn=dot(h.n,q.n);if(nn<.78f)continue;
   float depth=abs(h.t-q.depth);if(depth>tol*2)continue;
   float n2=nn*nn,n4=n2*n2;w*=n4*n4/(1+depth/tol*2);
   V corrected=q.color;
   if(s.mats[h.mt].pattern)for(int j=0;j<3;j++)if(q.albedo[j]>.025f)corrected[j]*=clamp(albedo[j]/q.albedo[j],.8f,1.2f);
   sum+=corrected*w;wsum+=w;
  }
  if(wsum>.035f)return sum/wsum;
  auto p=shadeMany(s,e,{h,albedo},dir,max(1,min(o.edgeSpp,o.spp)),surfaceSeed(h.p,h.mt,o.seed),o.gi,false);
  fallbacks++;samples+=p.count;return p.color;
 }
};
// Fused tone mapping, no full-resolution Pixel buffer.
const vector<uint8_t>& toneLut(){
 constexpr int N=262144;
 static const vector<uint8_t> a=[](){vector<uint8_t> t(N+1);for(int i=0;i<=N;i++){float x=12.f*i/N;float y=sat(x*(2.51f*x+.03f)/(x*(2.43f*x+.59f)+.14f));t[i]=uint8_t(255*srgb(y)+.5f);}return t;}();
 return a;
}
vector<uint8_t> renderTemporal(const Scene&s,const RayEngine&e,Cam c,const RenderOpts&o,
                            TurboStats&st,TemporalState&hist,int frame){
 int W=o.w,H=o.h,B=o.grid,CW=(W+B-1)/B,CH=(H+B-1)/B;
 Projection proj(c,W,H),prev(hist.valid?hist.camera:c,W,H);
 if(hist.cw!=CW||hist.ch!=CH||hist.grid!=B)hist.invalidate();
 auto t=Clock::now();
 vector<Pixel> coarse(size_t(CW)*CH);
 vector<TemporalEntry> now(coarse.size());
 uint64_t samples=0,hits=0,refresh=0,shaded=0,visible=0;
 // Coarse pass traces only its own primary rays. Full-res visibility is produced
 // and immediately reconstructed below, so there is no giant intermediate G-buffer.
 #pragma omp parallel for schedule(dynamic,2) reduction(+:samples,hits,refresh,shaded,visible) num_threads(o.threads)
 for(int y=0;y<CH;y++)for(int x=0;x<CW;x+=8){
  V dirs[8];Hit hs[8];int n=min(8,CW-x);
  int yy=min(H-1,y*B+B/2);
  for(int k=0;k<n;k++)dirs[k]=proj.dir(min(W-1,(x+k)*B+B/2)+.5f,yy+.5f);
  e.hit8(c.eye,dirs,hs,n);
  for(int k=0;k<n;k++){
   int i=y*CW+x+k;auto&h=hs[k];auto&p=coarse[i];auto&entry=now[i];
   if(!h.valid){p.color=env(s,dirs[k]);continue;}
   visible++;
   V albedo=basecolor(s.mats[h.mt],h.p);
   Guide g{h,albedo};V saved;float var=0;int age=0;
   bool accepted=o.cache&&temporalLookup(s,hist,prev,g,c.eye,saved,var,age);
   // Periodic spatially distributed refresh, never a full-screen refresh spike.
   uint32_t seed=surfaceSeed(h.p,h.mt,o.seed);
   bool update=accepted&&hash32(seed+uint32_t(frame)*0x9e3779b9u)%uint32_t(o.refresh)==0;
   if(accepted&&!update){
    hits++;p.color=saved;p.variance=var;p.count=max(1,o.spp);p.depth=h.t;p.n=h.n;p.albedo=albedo;
    entry={h.p,h.n,albedo,p.color,h.mt,p.variance,(uint8_t)min(12,age+1)};
   }else{
    p=shadeMany(s,e,g,dirs[k],o.spp,o.seed^uint32_t(seed+frame*19u),o.gi,o.adaptive);
    shaded++;samples+=p.count;
    if(update){refresh++;p.color=lerp(saved,p.color,.45f);p.variance=lerp(V{var,var,var},V{p.variance,p.variance,p.variance},.45f).x;}
    entry={h.p,h.n,albedo,p.color,h.mt,p.variance,0};
   }
  }
 }
 st.coarseSeconds=sec(t);st.cacheHits=hits;st.cacheVisible=visible;st.cacheRefresh=refresh;st.cacheShaded=shaded;
 t=Clock::now();
 denoiseTemporal(coarse,now,CW,CH,o.denoise,o.threads);
 st.filterSeconds=sec(t);
 t=Clock::now();auto wx=gridWeights(W,B,CW),wy=gridWeights(H,B,CH);
 vector<uint8_t> pixels(size_t(W)*H*3);const auto&lut=toneLut();uint64_t fallbacks=0,edgeSamples=0,aaPixels=0;
 TemporalReconstruct recon{s,e,o,coarse,now,wx,wy,CW};
 #pragma omp parallel for schedule(static) reduction(+:fallbacks,edgeSamples,aaPixels) num_threads(o.threads)
 for(int y=0;y<H;y++)for(int x=0;x<W;x+=8){
  V dirs[8];Hit hs[8];int n=min(8,W-x);
  for(int k=0;k<n;k++)dirs[k]=proj.dir(x+k+.5f,y+.5f);
  e.hit8(c.eye,dirs,hs,n);
  for(int k=0;k<n;k++){
   int xx=x+k;auto&h=hs[k];V col=recon.eval(h,dirs[k],xx,y,fallbacks,edgeSamples);
   // Local subpixel supersampling at candidate boundaries only. This is a
   // spatial AA option, not full-resolution multi-sample TAA.
   if(o.aa){
    auto X=wx[xx],Y=wy[y];uint32_t mat=h.valid?h.mt:~0u;
    bool boundary=false;
    for(int yy:{Y.i0,Y.i1})for(int xx2:{X.i0,X.i1}){
     int q=yy*CW+xx2;
     if(now[q].mat!=mat||(h.valid&&dot(h.n,coarse[q].n)<.84f))boundary=true;
    }
    if(boundary){
     V d1=proj.dir(xx+.22f,y+.24f),d2=proj.dir(xx+.78f,y+.76f);
     auto h1=e.hit(c.eye,d1),h2=e.hit(c.eye,d2);
     col=(col+recon.eval(h1,d1,xx,y,fallbacks,edgeSamples)+recon.eval(h2,d2,xx,y,fallbacks,edgeSamples))/3.f;aaPixels++;
    }
   }
   size_t offset=(size_t(y)*W+xx)*3;for(int j=0;j<3;j++)pixels[offset+j]=lut[clamp(int(col[j]*(262144/12.f)+.5f),0,262144)];
  }
 }
 st.reconstructionSeconds=sec(t);st.fallbackPixels=fallbacks;st.shadingSamples=samples+edgeSamples;st.aaPixels=aaPixels;
 hist.previous.swap(now);hist.camera=c;hist.cw=CW;hist.ch=CH;hist.grid=B;hist.valid=true;
 return pixels;
}
