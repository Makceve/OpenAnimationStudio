// Native-resolution primary geometry, adaptive low-frequency lighting grid.
// Included after the path renderer and spatial denoiser.
struct TurboStats{uint64_t shadingSamples=0,fallbackPixels=0,cacheHits=0,cacheVisible=0,cacheRefresh=0,cacheShaded=0,aaPixels=0;float guideSeconds=0,coarseSeconds=0,reconstructionSeconds=0,filterSeconds=0;};
struct Projection{V fw,right,up;float sx,sy;int w,h;Projection(Cam c,int W,int H):w(W),h(H){fw=norm(c.at-c.eye);right=norm(cross(fw,{0,0,1}));up=cross(right,fw);sy=tanf(c.fov*PI/360);sx=sy*W/H;}V dir(float x,float y)const{return norm(fw+right*((2*x/w-1)*sx)+up*((1-2*y/h)*sy));}};
struct Guide{Hit hit;V albedo;};
struct Coarse{uint32_t mat=~0u;float x=0,y=0;};
V shadeKnown(const Scene&s,const RayEngine&e,const Guide&g,V dir,RNG&r,bool gi){
 if(!g.hit.valid)return env(s,dir);
 const auto&h=g.hit;const auto&m=s.mats[h.mt];V a=g.albedo;
 V col=direct(s,e,h,-dir,a,r);
 V bn=cosineHemisphere(h.n,r);if(dot(bn,h.ng)<0)bn=h.ng;
 if(gi){auto bounce=e.hit(h.p+h.ng*.0015f,bn,100);V inc;
  if(bounce.valid){V ba=basecolor(s.mats[bounce.mt],bounce.p);inc=direct(s,e,bounce,-bn,ba,r,false)+ba*.055f;}else inc=env(s,bn);
  col+=a*inc*(1-m.metal)*.9f;
 }else{bool occ=e.blocked(h.p+h.ng*.0015f,bn,.8f);col+=a*env(s,bn)*(occ?.13f:.55f);}
 if(s.fog>0)col=lerp(col,env(s,dir),1-expf(-s.fog*h.t));
 return cmin(col,{12,12,12});
}
Pixel shadeMany(const Scene&s,const RayEngine&e,const Guide&g,V dir,int samples,uint32_t seed,bool gi,bool adaptive){
 Pixel p;const auto&h=g.hit;if(!h.valid){p.color=env(s,dir);p.count=0;return p;}
 p.depth=h.t;p.n=h.n;p.albedo=g.albedo;RNG rng(hash32(seed));V sum{};float mean=0,m2=0;
 for(int k=0;k<samples;k++){V c=shadeKnown(s,e,g,dir,rng,gi);sum+=c;p.count=k+1;float l=lum(c),d=l-mean;mean+=d/p.count;m2+=d*(l-mean);
 if(adaptive&&p.count>=4&&p.count%4==0&&sqrtf(max(0.f,m2/(p.count-1))/p.count)<.045f*(.25f+mean))break;}
 p.color=sum/float(p.count);p.variance=p.count>1?m2/(p.count-1):0;return p;
}
vector<Pixel> renderTurbo(const Scene&s,const RayEngine&e,Cam c,const RenderOpts&o,TurboStats&st){
 int W=o.w,H=o.h,B=o.grid,CW=(W+B-1)/B,CH=(H+B-1)/B;
 Projection proj(c,W,H);vector<Guide> guide(size_t(W)*H);auto t=Clock::now();
 // Coherent Embree AVX packet traversal; each full-res pixel gets its own visibility.
 #pragma omp parallel for schedule(static) num_threads(o.threads)
 for(int y=0;y<H;y++)for(int x=0;x<W;x+=8){V dirs[8];Hit hits[8];int n=min(8,W-x);for(int i=0;i<n;i++)dirs[i]=proj.dir(x+i+.5f,y+.5f);e.hit8(c.eye,dirs,hits,n);
 for(int i=0;i<n;i++){auto&g=guide[size_t(y)*W+x+i];g.hit=hits[i];if(g.hit.valid)g.albedo=basecolor(s.mats[g.hit.mt],g.hit.p);}}
 st.guideSeconds=sec(t);t=Clock::now();
 vector<Pixel> coarse(size_t(CW)*CH);vector<Coarse> tags(coarse.size());uint64_t samples=0;
 #pragma omp parallel for schedule(dynamic,2) reduction(+:samples) num_threads(o.threads)
 for(int y=0;y<CH;y++)for(int x=0;x<CW;x++){
 int xx=min(W-1,x*B+B/2),yy=min(H-1,y*B+B/2),idx=yy*W+xx,k=y*CW+x;const auto&g=guide[idx];coarse[k]=shadeMany(s,e,g,proj.dir(xx+.5f,yy+.5f),o.spp,o.seed^uint32_t(idx+1),o.gi,o.adaptive);tags[k]={g.hit.valid?g.hit.mt:~0u,float(xx),float(yy)};samples+=coarse[k].count;
 }
 if(o.denoise)denoise(coarse,CW,CH,o.denoise,o.threads);
 st.coarseSeconds=sec(t);t=Clock::now();vector<Pixel> pixels(size_t(W)*H);uint64_t fallbacks=0,edgeSamples=0;
 #pragma omp parallel for schedule(dynamic,8) reduction(+:fallbacks,edgeSamples) num_threads(o.threads)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
 int i=y*W+x;auto&g=guide[i];auto&p=pixels[i];V dir=proj.dir(x+.5f,y+.5f);if(!g.hit.valid){p.color=env(s,dir);continue;}
 p.depth=g.hit.t;p.n=g.hit.n;p.albedo=g.albedo;
 float fx=(x-B/2.f)/B,fy=(y-B/2.f)/B;int ix=int(floorf(fx)),iy=int(floorf(fy));V sum{};float wsum=0;
 // Filter only compatible surfaces. Material, normals, depth and albedo retain edges.
 for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){
 int cx=clamp(ix+dx,0,CW-1),cy=clamp(iy+dy,0,CH-1),k=cy*CW+cx;auto&q=coarse[k];auto&a=tags[k];
 if(a.mat!=g.hit.mt)continue;
 float n=dot(g.hit.n,q.n);if(n<.78f)continue;float depth=abs(g.hit.t-q.depth);float tol=.022f+.018f*g.hit.t;if(depth>tol*2)continue;
 float wx=max(0.f,1-abs(x-a.x)/B),wy=max(0.f,1-abs(y-a.y)/B),w=wx*wy;float nn=n*n;nn*=nn;nn*=nn;
 w*=nn/(1+depth/tol*2);
 // Reapply fine procedural material modulation at native pixel.
 V corrected=q.color;
 for(int j=0;j<3;j++)if(q.albedo[j]>.025f)corrected[j]*=clamp(g.albedo[j]/q.albedo[j],.8f,1.2f);
 sum+=corrected*w;wsum+=w;
 }
 if(wsum>.035f){p.color=sum/wsum;}
 else{p=shadeMany(s,e,g,dir,max(1,min(o.edgeSpp,o.spp)),o.seed^uint32_t(i+1),o.gi,false);fallbacks++;edgeSamples+=p.count;}
 }
 st.fallbackPixels=fallbacks;st.shadingSamples=samples+edgeSamples;st.reconstructionSeconds=sec(t);return pixels;
}
