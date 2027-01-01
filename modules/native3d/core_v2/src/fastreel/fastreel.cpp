#include <bits/stdc++.h>
namespace se_raster {
using namespace std;
using V=array<double,3>; using M=array<float,16>;
const M I={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
V add(V a,V b){return {a[0]+b[0],a[1]+b[1],a[2]+b[2]};}
V sub(V a,V b){return {a[0]-b[0],a[1]-b[1],a[2]-b[2]};}
V mul(V a,double b){return {a[0]*b,a[1]*b,a[2]*b};}
double dot(V a,V b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
V cross(V a,V b){return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};}
V norm(V a){return mul(a,1./max(0.00001,sqrt(dot(a,a))));}
double length(V a){return sqrt(dot(a,a));}
M mm(M a,M b){M r={};for(int j=0;j<4;j++)for(int i=0;i<4;i++)for(int k=0;k<4;k++)r[j*4+i]+=a[k*4+i]*b[j*4+k];return r;}
M trans(V v){M m=I;m[12]=v[0];m[13]=v[1];m[14]=v[2];return m;}
M scale(V v){M m=I;m[0]=v[0];m[5]=v[1];m[10]=v[2];return m;}
M rx(double t){float c=cos(t),s=sin(t);return {1,0,0,0,0,c,s,0,0,-s,c,0,0,0,0,1};}
M ry(double t){float c=cos(t),s=sin(t);return {c,0,-s,0,0,1,0,0,s,0,c,0,0,0,0,1};}
M rz(double t){float c=cos(t),s=sin(t);return {c,s,0,0,-s,c,0,0,0,0,1,0,0,0,0,1};}
M look(V eye,V at){auto f=norm(sub(at,eye));auto s=norm(cross(f,{0,0,1}));auto u=cross(s,f);return {(float)s[0],(float)u[0],(float)-f[0],0,(float)s[1],(float)u[1],(float)-f[1],0,(float)s[2],(float)u[2],(float)-f[2],0,(float)-dot(s,eye),(float)-dot(u,eye),(float)dot(f,eye),1};}
M persp(double fov,double aspect){float f=1/tan(fov/2),n=.04,z=75;return {(float)(f/aspect),0,0,0,0,f,0,0,0,0,(z+n)/(n-z),-1,0,0,2*z*n/(n-z),0};}
double mix(double a,double b,double t){return a+(b-a)*t;}
double smooth(double x){double u=clamp(x,0.,1.);return u*u*(3-2*u);}
V vlerp(V a,V b,double t){return {mix(a[0],b[0],t),mix(a[1],b[1],t),mix(a[2],b[2],t)};}
V c(int r,int g,int b){return {r/255.,g/255.,b/255.};}
double ease(double t,double a,double b){return smooth((t-a)/(b-a));}
double bump(double t,double a,double b,double c,double d){return ease(t,a,b)*(1-ease(t,c,d));}
V track(double t,vector<pair<double,V>> keys){if(t<=keys[0].first)return keys[0].second; for(size_t k=1;k<keys.size();k++)if(t<=keys[k].first)return vlerp(keys[k-1].second,keys[k].second,ease(t,keys[k-1].first,keys[k].first));return keys.back().second;}
double flash(double t){return .20*bump(t,2.42,2.55,2.69,2.93)+.82*bump(t,6.24,6.26,6.35,6.52);}
extern "C" {
void* eglGetPlatformDisplay(unsigned,void*,const int*); unsigned eglInitialize(void*,int*,int*);unsigned eglChooseConfig(void*,const int*,void**,int,int*); unsigned eglBindAPI(unsigned);void* eglCreatePbufferSurface(void*,void*,const int*);void* eglCreateContext(void*,void*,void*,const int*);unsigned eglMakeCurrent(void*,void*,void*,void*);
const char* glGetString(unsigned);void glViewport(int,int,int,int);void glClearColor(float,float,float,float);void glClear(unsigned);void glEnable(unsigned);void glDisable(unsigned);void glDepthFunc(unsigned);void glBlendFunc(unsigned,unsigned);unsigned glCreateShader(unsigned);void glShaderSource(unsigned,int,const char*const*,const int*);void glCompileShader(unsigned);void glGetShaderiv(unsigned,unsigned,int*);void glGetShaderInfoLog(unsigned,int,int*,char*);unsigned glCreateProgram();void glAttachShader(unsigned,unsigned);void glLinkProgram(unsigned);void glGetProgramiv(unsigned,unsigned,int*);void glGetProgramInfoLog(unsigned,int,int*,char*);void glUseProgram(unsigned);int glGetUniformLocation(unsigned,const char*);void glUniformMatrix4fv(int,int,unsigned char,const float*);void glUniform3f(int,float,float,float);void glUniform1f(int,float);void glGenVertexArrays(int,unsigned*);void glBindVertexArray(unsigned);void glGenBuffers(int,unsigned*);void glBindBuffer(unsigned,unsigned);void glBufferData(unsigned,ptrdiff_t,const void*,unsigned);void glVertexAttribPointer(unsigned,int,unsigned,unsigned char,int,const void*);void glEnableVertexAttribArray(unsigned);void glDrawArrays(unsigned,int,int);void glDrawElements(unsigned,int,unsigned,const void*);void glPixelStorei(unsigned,int);void glReadPixels(int,int,int,int,unsigned,unsigned,void*);void glGenFramebuffers(int,unsigned*);void glBindFramebuffer(unsigned,unsigned);void glFramebufferTexture2D(unsigned,unsigned,unsigned,unsigned,int);unsigned glCheckFramebufferStatus(unsigned);void glGenTextures(int,unsigned*);void glBindTexture(unsigned,unsigned);void glTexImage2D(unsigned,int,int,int,int,int,unsigned,unsigned,const void*);void glTexParameteri(unsigned,unsigned,int);void glGenerateMipmap(unsigned);void glGenRenderbuffers(int,unsigned*);void glBindRenderbuffer(unsigned,unsigned);void glRenderbufferStorage(unsigned,unsigned,int,int);void glFramebufferRenderbuffer(unsigned,unsigned,unsigned,unsigned);void glActiveTexture(unsigned);void glUniform1i(int,int);void glUniform2f(int,float,float);void glBlitFramebuffer(int,int,int,int,int,int,int,int,unsigned,unsigned);void glScissor(int,int,int,int);
}
extern "C" {void glReadBuffer(unsigned);void glDrawBuffer(unsigned);void glPolygonOffset(float,float);}
#include "shaders.h"
static constexpr int SHADOW_RES=448;
static const char* SHADOW_VS=R"GLSL(#version 330 core
layout(location=0) in vec3 pos;uniform mat4 world,lightVP;void main(){gl_Position=lightVP*world*vec4(pos,1);}
)GLSL";
static const char* SHADOW_FS=R"GLSL(#version 330 core
void main(){}
)GLSL";
M ortho_shadow(double r,double n,double f){return {(float)(1/r),0,0,0,0,(float)(1/r),0,0,0,0,(float)(-2/(f-n)),0,0,0,(float)(-(f+n)/(f-n)),1};}

#define VS VS_REF
#define FS FS_REF
#define POST_VS POST_VS_REF
#define POST_FS POST_FS_REF
#include "shaders_v1.h"
#undef VS
#undef FS
#undef POST_VS
#undef POST_FS
unsigned shader(unsigned type,const char*src){unsigned s=glCreateShader(type);glShaderSource(s,1,&src,nullptr);glCompileShader(s);int ok;glGetShaderiv(s,0x8B81,&ok);if(!ok){char b[4096]={};glGetShaderInfoLog(s,sizeof(b),nullptr,b);throw runtime_error(b);}return s;}
unsigned program(const char* vs,const char* fs){auto p=glCreateProgram();glAttachShader(p,shader(0x8B31,vs));glAttachShader(p,shader(0x8B30,fs));glLinkProgram(p);int ok;glGetProgramiv(p,0x8B82,&ok);if(!ok){char b[4096]={};glGetProgramInfoLog(p,sizeof(b),nullptr,b);throw runtime_error(b);}return p;}
struct Mesh{unsigned vao;int n;V lo,hi;bool indexed=false;};
unordered_map<string,Mesh> load_obj(const char*file){
 ifstream in(file);if(!in)throw runtime_error(string("Cannot open OBJ: ")+file);vector<V> v;unordered_map<string,vector<array<int,3>>> fs;string line,name="mesh";
 while(getline(in,line)){
  istringstream s(line);string k;s>>k;
  if(k=="o"||k=="g"){if(!(s>>name))name="mesh";}
  else if(k=="v"){V x{};if(!(s>>x[0]>>x[1]>>x[2])||!isfinite(x[0])||!isfinite(x[1])||!isfinite(x[2]))throw runtime_error("Invalid OBJ vertex");v.push_back(x);}
  else if(k=="f"){
   vector<int> ids;string a;while(s>>a){if(a[0]=='#')break;int idx=stoi(a.substr(0,a.find('/')));long long i=idx>0?idx-1:((long long)v.size()+idx);if(idx==0||i<0||i>=(long long)v.size())throw runtime_error("Invalid OBJ face vertex index");ids.push_back(int(i));}
   if(ids.size()<3)throw runtime_error("OBJ face must have at least 3 vertices");
   for(size_t i=1;i+1<ids.size();i++)fs[name].push_back({ids[0],ids[i],ids[i+1]});
  }
 }
 unordered_map<string,Mesh> result;
 // Shared scratch arrays, sparse resets, indexed vertex buffers. Preserve triangle order,
 // original smooth normal summation order and the flat block-normal exception exactly.
 vector<V> normals(v.size());vector<int> local(v.size(),-1);
 for(auto &[name,tris]:fs){
  vector<int> touched;touched.reserve(tris.size());
  for(auto t:tris){V n=norm(cross(sub(v[t[1]],v[t[0]]),sub(v[t[2]],v[t[0]])));for(int i:t){if(local[i]<0){local[i]=0;touched.push_back(i);normals[i]={};}normals[i]=add(normals[i],n);}}
  vector<float> data;vector<uint32_t> ids;bool indexed=name!="block";
  if(indexed){data.reserve(touched.size()*6);ids.reserve(tris.size()*3);for(int i:touched){local[i]=int(data.size()/6);for(double x:v[i])data.push_back(x);for(double x:norm(normals[i]))data.push_back(x);}for(auto t:tris)for(int i:t)ids.push_back(local[i]);}
  else{data.reserve(tris.size()*18);for(auto t:tris){V n=norm(cross(sub(v[t[1]],v[t[0]]),sub(v[t[2]],v[t[0]])));for(int i:t){for(double x:v[i])data.push_back(x);for(double x:n)data.push_back(x);}}}
  V lo{1e30,1e30,1e30},hi{-1e30,-1e30,-1e30};for(int i:touched){for(int k=0;k<3;k++){lo[k]=min(lo[k],v[i][k]);hi[k]=max(hi[k],v[i][k]);}local[i]=-1;}
  unsigned vao,vbo;glGenVertexArrays(1,&vao);glBindVertexArray(vao);glGenBuffers(1,&vbo);glBindBuffer(0x8892,vbo);glBufferData(0x8892,data.size()*4,data.data(),0x88E4);glVertexAttribPointer(0,3,0x1406,0,24,nullptr);glEnableVertexAttribArray(0);glVertexAttribPointer(1,3,0x1406,0,24,(void*)12);glEnableVertexAttribArray(1);
  if(indexed){unsigned ebo;glGenBuffers(1,&ebo);glBindBuffer(0x8893,ebo);glBufferData(0x8893,ids.size()*4,ids.data(),0x88E4);}
  result[name]={vao,indexed?int(ids.size()):int(data.size()/6),lo,hi,indexed};
 }
 return result;
}

// Conservative clip-space AABB calculation. If a bound intersects the near plane,
// do not estimate a tight screen rectangle: a full render is always safe.
struct Rect{
 int x0=0,y0=0,x1=0,y1=0;
 bool empty()const{return x0>=x1||y0>=y1;}
 long long area()const{return empty()?0:1LL*(x1-x0)*(y1-y0);}
};
bool intersects(Rect a,Rect b){return a.x0<b.x1&&a.x1>b.x0&&a.y0<b.y1&&a.y1>b.y0;}
Rect merge(Rect a,Rect b){if(a.empty())return b;if(b.empty())return a;return {min(a.x0,b.x0),min(a.y0,b.y0),max(a.x1,b.x1),max(a.y1,b.y1)};}
struct Draw{
 const Mesh* mesh=nullptr;M model{};V col{};float kind=0,emission=0;bool blend=false;Rect rect{};
 bool operator==(const Draw& b)const{return mesh==b.mesh&&model==b.model&&col==b.col&&kind==b.kind&&emission==b.emission&&blend==b.blend;}
};
struct State{
 V eye{},at{},light{};double fov=0;float led=0;
 bool operator==(const State& b)const{return eye==b.eye&&at==b.at&&light==b.light&&fov==b.fov&&led==b.led;}
};
size_t prefix(const vector<Draw>& a,const vector<Draw>&b){size_t i=0,n=min(a.size(),b.size());while(i<n&&a[i]==b[i])++i;return i;}
Rect projected(const Mesh&mesh,const M&model,const M&vp,int w,int h){
 M T=mm(vp,model); array<array<double,4>,8> pts{};
 for(int n=0;n<8;n++){double v[4]={(n&1)?mesh.hi[0]:mesh.lo[0],(n&2)?mesh.hi[1]:mesh.lo[1],(n&4)?mesh.hi[2]:mesh.lo[2],1};for(int k=0;k<4;k++)for(int j=0;j<4;j++)pts[n][k]+=T[j*4+k]*v[j];}
 // Homogeneous clip planes x±w, y±w, z±w; epsilon avoids boundary false negatives.
 for(int k=0;k<3;k++)for(int sign:{-1,1}){bool out=true;for(auto p:pts){double e=1e-5*(1+abs(p[3]));if(sign*p[k]<=p[3]+e){out=false;break;}}if(out)return {};}
 double minx=1e30,miny=1e30,maxx=-1e30,maxy=-1e30;
 for(auto p:pts){if(p[3]<=1e-4||p[2]<-p[3])return {0,0,w,h};double x=(p[0]/p[3]*.5+.5)*w,y=(p[1]/p[3]*.5+.5)*h;minx=min(minx,x);miny=min(miny,y);maxx=max(maxx,x);maxy=max(maxy,y);}
 constexpr double pad=4;return {(int)clamp(floor(minx-pad),0.,double(w)),(int)clamp(floor(miny-pad),0.,double(h)),(int)clamp(ceil(maxx+pad),0.,double(w)),(int)clamp(ceil(maxy+pad),0.,double(h))};
}
// Exact temporal tile lists. No probabilistic fingerprint: equality includes the ordered
// mesh, model matrix, material, color, emission and alpha flags of every intersecting draw.
vector<Rect> dirty_tiles(const vector<Draw>&a,const vector<Draw>&b,int w,int h,bool precise=false){
 if(precise&&a.size()==b.size()){
  vector<Rect> changed;int count=0;
  for(size_t i=0;i<a.size();i++)if(!(a[i]==b[i])){count++;changed.push_back(a[i].rect);changed.push_back(b[i].rect);}
  if(count<=8){
   // Same-index substitution gives a conservative symmetric difference of
   // ordered command streams. Unchanged commands remain in exactly the same order.
   vector<Rect> coalesced;
   for(auto r:changed){
    if(r.empty())continue;for(size_t i=0;i<coalesced.size();){
     Rect q=coalesced[i],m=merge(q,r);
     if(intersects(q,r)||m.area()<=q.area()+r.area()+512){r=m;coalesced.erase(coalesced.begin()+i);i=0;}else i++;
    }
    coalesced.push_back(r);
   }
   if(coalesced.size()<=4)return coalesced;
  }
 }

 const int tile=64,nx=(w+tile-1)/tile,ny=(h+tile-1)/tile;
 vector<vector<int>> x(nx*ny),y(nx*ny);
 auto bin=[&](const vector<Draw>&ls,vector<vector<int>>&bins){
  for(int j=0;j<(int)ls.size();j++){
   auto r=ls[j].rect;if(r.empty())continue;
   for(int v=r.y0/tile;v<=(r.y1-1)/tile;v++)for(int u=r.x0/tile;u<=(r.x1-1)/tile;u++)bins[v*nx+u].push_back(j);
  }
 };
 bin(a,x);bin(b,y);
 vector<unsigned char> changed(nx*ny);
 for(int i=0;i<nx*ny;i++){
  if(x[i].size()!=y[i].size()){changed[i]=1;continue;}
  for(size_t j=0;j<x[i].size();j++)if(!(a[x[i][j]]==b[y[i][j]])){changed[i]=1;break;}
 }
 // Coalesce row runs and extend equal runs vertically. Rectangles are disjoint.
 vector<Rect> out;
 for(int v=0;v<ny;v++)for(int u=0;u<nx;){
  if(!changed[v*nx+u]){u++;continue;}
  int x0=u;while(u<nx&&changed[v*nx+u])u++;
  Rect r{x0*tile,v*tile,min(u*tile,w),min((v+1)*tile,h)};
  bool extended=false;for(auto &q:out)if(q.x0==r.x0&&q.x1==r.x1&&q.y1==r.y0){q.y1=r.y1;extended=true;break;}
  if(!extended)out.push_back(r);
 }
 Rect all{};long long area=0;for(auto r:out){all=merge(all,r);area+=r.area();}
 // CPU draw submission costs matter. Merge fragmented regions if their bounding
 // rectangle is inexpensive; constrain multipass overhead with a small region cap.
 if(out.size()>4||(!all.empty()&&all.area()*0.85<=area))out={all};
 if(!out.empty()&&all.area()>=1LL*w*h*0.9&&area>=1LL*w*h*0.8)out={{0,0,w,h}};
 return out;
}
struct FB{unsigned fbo=0,tex=0,depth=0;};
struct Metrics{
 long long region_frames=0,dirty_pixels=0,tile_rectangles=0,total=0,rendered=0,reused=0,culled=0,draws=0,submitted=0,cache_hits=0,cache_rebuilds=0,cache_pixels=0,full_restore_pixels=0,mipmaps=0,read_pixels=0,partial_reads=0;
 double ms_prepare=0,ms_render=0,ms_read=0,ms_output=0;
};
struct Rend{
 int w,h;bool fast=true,dirty=true,tile_mode=true,precise=false,blit_no_glow=false;
 unsigned p,post,postvao,shadow_program,shadow_fbo,shadow_tex; FB main_fb,cache_fb; int shModel,shVP,shMainVP,shMainTex,shKeyDir,shKeyColor; V studioKey{-.80,-.84,1.30},studioTint{1.27,1.12,.97};bool boardMode=false; M shadowVP; vector<Draw> casters,prior_casters; M priorShadowVP{}; bool shadow_ready=false;
 unordered_map<string,Mesh> meshes;
 int model,vp,base,eye,kind,led,emissive,lightPos,phdr,pres,psource,pray,pled,pgain;
 vector<Draw> commands,previous,cache_prefix;State current,prev_key,cache_key;
 bool has_previous=false,has_cache=false,main_has_cache=false,blend=false;
 float emission_value=0;Rect previous_damage{},output_damage{};vector<Rect> output_regions;M viewproj=I;
 Metrics stats;string device;bool report=false;
 Rend(int w_,int h_,const char*obj,bool optimized,bool damage,bool tiles,bool shader_opt):w(w_),h(h_),fast(optimized),dirty(damage),tile_mode(tiles){
  void* d=eglGetPlatformDisplay(0x31DD,nullptr,nullptr);int ma=0,mi=0;
  if(!eglInitialize(d,&ma,&mi)||!eglBindAPI(0x30A2))throw runtime_error("Could not initialize headless EGL/OpenGL. Use Mesa llvmpipe or a compatible GPU driver.");
  int attrs[]={0x3024,8,0x3023,8,0x3022,8,0x3025,24,0x3033,1,0x3040,8,0x3038};void* cfg=nullptr;int n=0;
  if(!eglChooseConfig(d,attrs,&cfg,1,&n)||n<=0)throw runtime_error("EGL configuration failed.");
  int sa[]={0x3057,w,0x3056,h,0x3038};void* surf=eglCreatePbufferSurface(d,cfg,sa);
  int ca[]={0x3098,3,0x30FB,3,0x30FD,1,0x3038};auto ctx=eglCreateContext(d,cfg,nullptr,ca);
  if(!ctx||!surf||!eglMakeCurrent(d,surf,surf,ctx))throw runtime_error("OpenGL 3.3 context creation failed.");
  device=glGetString(0x1F01);cerr<<"DEVICE "<<device<<endl;
  glViewport(0,0,w,h);glEnable(0x0B71);glDepthFunc(0x0203);glPixelStorei(0x0D05,1);
  const char* preset=getenv("SE_STUDIO_PRESET");if(preset&&string(preset)=="car"){studioKey={-.52,-1.25,.72};studioTint={1.03,.96,.87};}boardMode=preset&&string(preset)=="board";
  p=program(VS,FS);glUseProgram(p);auto loc=[&](const char*s){return glGetUniformLocation(p,s);};
  model=loc("model");vp=loc("vp");base=loc("base");eye=loc("eye");kind=loc("matkind");led=loc("led");emissive=loc("emissive");lightPos=loc("lightPos");
  meshes=load_obj(obj);if(meshes.empty())throw runtime_error("OBJ contains no mesh faces");
  main_fb=create_fb();if(fast)cache_fb=create_fb();
  post=program(POST_VS,POST_FS);glGenVertexArrays(1,&postvao);auto pl=[&](const char*s){return glGetUniformLocation(post,s);};
  phdr=pl("hdr");pres=pl("res");psource=pl("source");pray=pl("scaleRay");pled=pl("led");pgain=pl("rayGain");
  shadow_program=program(SHADOW_VS,SHADOW_FS);shModel=glGetUniformLocation(shadow_program,"world");shVP=glGetUniformLocation(shadow_program,"lightVP");shMainVP=glGetUniformLocation(p,"shadowVP");shMainTex=glGetUniformLocation(p,"shadowTex");shKeyDir=glGetUniformLocation(p,"keyDir");shKeyColor=glGetUniformLocation(p,"keyColor");
  glGenFramebuffers(1,&shadow_fbo);glBindFramebuffer(0x8D40,shadow_fbo);glGenTextures(1,&shadow_tex);glBindTexture(0x0DE1,shadow_tex);glTexImage2D(0x0DE1,0,0x81A6,SHADOW_RES,SHADOW_RES,0,0x1902,0x1406,nullptr);glTexParameteri(0x0DE1,0x2801,0x2601);glTexParameteri(0x0DE1,0x2800,0x2601);glTexParameteri(0x0DE1,0x2802,0x812F);glTexParameteri(0x0DE1,0x2803,0x812F);glTexParameteri(0x0DE1,0x884C,0x884E);glTexParameteri(0x0DE1,0x884D,0x0203);glFramebufferTexture2D(0x8D40,0x8D00,0x0DE1,shadow_tex,0);glDrawBuffer(0);glReadBuffer(0);if(glCheckFramebufferStatus(0x8D40)!=0x8CD5)throw runtime_error("Shadow depth framebuffer incomplete");glBindFramebuffer(0x8D40,0);glUseProgram(p);
 }
 FB create_fb(){FB a;
  glGenFramebuffers(1,&a.fbo);glBindFramebuffer(0x8D40,a.fbo);
  glGenTextures(1,&a.tex);glBindTexture(0x0DE1,a.tex);glTexImage2D(0x0DE1,0,0x881A,w,h,0,0x1908,0x1406,nullptr);
  glTexParameteri(0x0DE1,0x2801,0x2601);glTexParameteri(0x0DE1,0x2800,0x2601);glTexParameteri(0x0DE1,0x2802,0x812F);glTexParameteri(0x0DE1,0x2803,0x812F);glFramebufferTexture2D(0x8D40,0x8CE0,0x0DE1,a.tex,0);
  glGenRenderbuffers(1,&a.depth);glBindRenderbuffer(0x8D41,a.depth);glRenderbufferStorage(0x8D41,0x81A6,w,h);glFramebufferRenderbuffer(0x8D40,0x8D00,0x8D41,a.depth);
  if(glCheckFramebufferStatus(0x8D40)!=0x8CD5)throw runtime_error("Framebuffer incomplete");return a;
 }
 void start(V e,V at,double fov,double l){current={e,at,{0,0,0},fov,float(l)};commands.clear();casters.clear(); V anchor{round(at[0]/5.0)*5.0,round(at[1]/5.0)*5.0,1.3};V key=norm(studioKey);shadowVP=mm(ortho_shadow(5.4,.1,32),look(add(anchor,mul(key,14)),anchor));emission_value=0;blend=false;viewproj=mm(persp(fov,double(w)/h),look(e,at));}
 void light_pos(V q){current.light=q;}
 void emission(double x){emission_value=float(x);}
 void draw_matrix(const string &mesh,const M&m,V col,double k,bool alpha=false){
  auto it=meshes.find(mesh);if(it==meshes.end())throw runtime_error("Missing mesh: "+mesh);stats.submitted++;
  Rect b=fast?projected(it->second,m,viewproj,w,h):Rect{0,0,w,h};
  // Include nearby off-camera cast geometry; skip enormous studio shell and micro-parts.
  V ext{}; for(int k0=0;k0<3;k0++)for(int j=0;j<3;j++)ext[k0]+=abs(m[j*4+k0])*(it->second.hi[j]-it->second.lo[j]);V sorted=ext;sort(sorted.begin(),sorted.end());
  bool detail=mesh.find("_mouth_")!=string::npos||mesh.find("_teeth_")!=string::npos||mesh.find("_eye_white_")!=string::npos||mesh.find("_pupil_")!=string::npos||mesh.find("_lid_")!=string::npos||mesh.find("_brow_")!=string::npos;
  if(!detail&&!alpha&&k<15.5&&sorted[2]>.105&&!(boardMode&&sorted[0]<.16&&sorted[1]>1.2&&sorted[2]>2.0)&&!(sorted[2]>5.5&&sorted[0]<.38)&&!(sorted[1]>5.5)&&!projected(it->second,m,shadowVP,SHADOW_RES,SHADOW_RES).empty())
    casters.push_back({&it->second,m,col,float(k),emission_value,false,{0,0,1,1}});
  if(fast&&b.empty()){stats.culled++;return;}
  commands.push_back({&it->second,m,col,float(k),emission_value,alpha,b});
 }
 void draw(const string &mesh,M parent,V pos,V s,M rot,V col,double k){draw_matrix(mesh,mm(parent,mm(trans(pos),mm(rot,scale(s)))),col,k,blend);}
 void b(V p,V s,V col){draw("rounded_box",I,p,s,I,col,0);}
 void sphere(M pa,V p,V s,V col){draw("ball",pa,p,s,I,col,0);}
 void shadow(V p,V s){blend=true;draw("ball",I,p,s,I,c(51,50,49),4);blend=false;}
 void limb(M pa,V a,V b,double w,double dep,V col){auto d=sub(b,a);auto z=norm(d);auto x=norm(cross({0,1,0},z));auto y=cross(z,x);M rot={(float)x[0],(float)x[1],(float)x[2],0,(float)y[0],(float)y[1],(float)y[2],0,(float)z[0],(float)z[1],(float)z[2],0,0,0,0,1};draw("capsule",pa,mul(add(a,b),.5),{w,dep,length(d)+w*.55},rot,col,0);}
 void target(const FB&fb,bool clear){
  glBindFramebuffer(0x8D40,fb.fbo);glUseProgram(p);glEnable(0x0B71);glDisable(0x0BE2);glViewport(0,0,w,h);
  glActiveTexture(0x84C1);glBindTexture(0x0DE1,shadow_tex);glUniform1i(shMainTex,1);glUniform3f(shKeyDir,studioKey[0],studioKey[1],studioKey[2]);glUniform3f(shKeyColor,studioTint[0],studioTint[1],studioTint[2]);glUniformMatrix4fv(shMainVP,1,0,shadowVP.data());glActiveTexture(0x84C0);
  glUniform1f(led,current.led);glUniform1f(emissive,0);glUniform3f(lightPos,current.light[0],current.light[1],current.light[2]);glUniformMatrix4fv(vp,1,0,viewproj.data());glUniform3f(eye,current.eye[0],current.eye[1],current.eye[2]);
  if(clear){glClearColor(.78,.77,.73,1);glClear(0x4100);}
 }
 void draw_range(size_t a,size_t b,const Rect* region=nullptr){
  for(size_t i=a;i<b;i++){auto &d=commands[i];if(region&&!intersects(d.rect,*region))continue;if(d.blend){glEnable(0x0BE2);glBlendFunc(0x0302,0x0303);}else glDisable(0x0BE2);
   glUniformMatrix4fv(model,1,0,d.model.data());glUniform3f(base,d.col[0],d.col[1],d.col[2]);glUniform1f(kind,d.kind);glUniform1f(emissive,d.emission);glBindVertexArray(d.mesh->vao);if(d.mesh->indexed)glDrawElements(4,d.mesh->n,0x1405,nullptr);else glDrawArrays(4,0,d.mesh->n);stats.draws++;}
  glDisable(0x0BE2);
 }
 void restore(Rect r){
  if(r.empty())return;glBindFramebuffer(0x8CA8,cache_fb.fbo);glBindFramebuffer(0x8CA9,main_fb.fbo);
  glBlitFramebuffer(r.x0,r.y0,r.x1,r.y1,r.x0,r.y0,r.x1,r.y1,0x4100,0x2600);stats.cache_pixels+=r.area();if(r.area()==1LL*w*h)stats.full_restore_pixels+=r.area();
 }
 void postprocess(const vector<Rect>* regions=nullptr){
  if(blit_no_glow&&current.led<.001f){
   glDisable(0x0C11);glBindFramebuffer(0x8CA8,main_fb.fbo);glBindFramebuffer(0x8CA9,0);
   auto copy=[&](Rect d){if(!d.empty())glBlitFramebuffer(d.x0,d.y0,d.x1,d.y1,d.x0,d.y0,d.x1,d.y1,0x4000,0x2600);};
   if(regions)for(auto d:*regions)copy(d);else copy(output_damage);
   glBindFramebuffer(0x8D40,0);return;
  }
  glBindFramebuffer(0x8D40,0);glDisable(0x0B71);glUseProgram(post);glBindVertexArray(postvao);glActiveTexture(0x84C0);glBindTexture(0x0DE1,main_fb.tex);
  // Level-zero texture sampling uses a complete GL_LINEAR texture; glow alone requires a pyramid.
  if(!fast||current.led>=.001f){glTexParameteri(0x0DE1,0x2801,0x2703);glGenerateMipmap(0x0DE1);stats.mipmaps++;}
  else glTexParameteri(0x0DE1,0x2801,0x2601);
  glUniform1i(phdr,0);glUniform2f(pres,w,h);auto f=norm(sub(current.at,current.eye));auto right=norm(cross(f,{0,0,1}));auto up=cross(right,f);auto delta=sub({0,-.65,.10},current.eye);double z=max(.1,dot(delta,f)),cot=1/tan(current.fov/2),asp=double(w)/h;glUniform2f(psource,.5+.5*dot(delta,right)*cot/(z*asp),.5+.5*dot(delta,up)*cot/z);glUniform1f(pray,min(.55,.5*cot/z*1.02));glUniform1f(pled,current.led);glUniform1f(pgain,0); if(regions){glEnable(0x0C11);for(auto d:*regions){glScissor(d.x0,d.y0,d.x1-d.x0,d.y1-d.y0);glDrawArrays(4,0,3);}}
  else{if(output_damage.area()<1LL*w*h){glEnable(0x0C11);glScissor(output_damage.x0,output_damage.y0,output_damage.x1-output_damage.x0,output_damage.y1-output_damage.y0);}glDrawArrays(4,0,3);}glDisable(0x0C11);
 }
 bool composite_v2(){
  stats.total++;output_damage={0,0,w,h};output_regions.clear();
  const Rect full{0,0,w,h};bool same=has_previous&&current==prev_key;
  size_t common=same?prefix(commands,previous):0;
  if(same&&common==commands.size()&&common==previous.size()){stats.reused++;return false;}
  vector<Rect> regions=same?dirty_tiles(previous,commands,w,h,precise):vector<Rect>{full};
  if(regions.empty()){stats.reused++;previous=commands;prev_key=current;return false;}
  bool reusable=has_cache&&current==cache_key&&prefix(commands,cache_prefix)==cache_prefix.size();
  size_t cached=reusable?cache_prefix.size():0;
  if(common>=4&&(!reusable||common>=cached+4)){
    target(cache_fb,true);draw_range(0,common);cache_prefix.assign(commands.begin(),commands.begin()+common);
    cache_key=current;has_cache=true;cached=common;reusable=true;stats.cache_rebuilds++;
  }
  if(reusable)stats.cache_hits++;
  for(auto region:regions){
   if(reusable){restore(region);target(main_fb,false);}
   else target(main_fb,false);
   glEnable(0x0C11);glScissor(region.x0,region.y0,region.x1-region.x0,region.y1-region.y0);
   if(!reusable){glClearColor(.78,.77,.73,1);glClear(0x4100);}
   draw_range(cached,commands.size(),&region);
   glDisable(0x0C11);stats.dirty_pixels+=region.area();stats.tile_rectangles++;
  }
  if(same&&current.led<.001f){output_regions=regions;stats.region_frames++;}
  else output_regions={full};
  postprocess(&output_regions);previous=commands;prev_key=current;has_previous=true;stats.rendered++;return true;
 }
 bool update_shadows(){
  if(shadow_ready&&shadowVP==priorShadowVP&&casters.size()==prior_casters.size()){
   bool stable=true;for(size_t i=0;i<casters.size()&&stable;i++){auto &a=casters[i],&b=prior_casters[i];if(a.mesh!=b.mesh){stable=false;break;}
    // Displacement bound over the entire transformed box, from the last actual
    // shadow render; update when displacement exceeds two shadow texels.
    for(int k=0;k<3;k++){double delta=abs(a.model[12+k]-b.model[12+k]);for(int j=0;j<3;j++)delta+=abs(a.model[j*4+k]-b.model[j*4+k])*max(abs(a.mesh->lo[j]),abs(a.mesh->hi[j]));if(delta>.045){stable=false;break;}}
   }
   if(stable)return false;
  }
  glBindFramebuffer(0x8D40,shadow_fbo);glViewport(0,0,SHADOW_RES,SHADOW_RES);glDisable(0x0C11);glEnable(0x0B71);glDisable(0x0BE2);glEnable(0x8037);glPolygonOffset(1.3f,1.8f);glClear(0x0100);glUseProgram(shadow_program);glUniformMatrix4fv(shVP,1,0,shadowVP.data());
  for(auto &d:casters){glUniformMatrix4fv(shModel,1,0,d.model.data());glBindVertexArray(d.mesh->vao);if(d.mesh->indexed)glDrawElements(4,d.mesh->n,0x1405,nullptr);else glDrawArrays(4,0,d.mesh->n);}
  glDisable(0x8037);glViewport(0,0,w,h);priorShadowVP=shadowVP;prior_casters=casters;shadow_ready=true;return true;
 }
 bool composite(V,V,double,double){
  // A shadow map is shared by all scene receivers. Invalidate the dirty-tile cache
  // on map change, otherwise original exact frame and partial tile reuse are safe.
  bool changed=update_shadows();
  if(changed){has_previous=false;has_cache=false;main_has_cache=false;}
  return composite_v2();
 }

};
void hand(Rend&r,M p,V wrist,V dir,V skin){V dv=norm(dir),end=add(wrist,mul(dv,.085));r.limb(p,wrist,end,.115,.095,skin);for(int j=0;j<4;j++){double x=(j-1.5)*.025;V a=add(end,{x,-.012,0});r.limb(p,a,add(a,mul(dv,.075+.009*(1.5-abs(j-1.5)))),.031,.037,skin);}r.sphere(p,add(wrist,{.058,-.028,-.03}),{.063,.062,.102},skin);}
#include "scene.inc"
#include "sparse264.h"
#include "tracks.h"

static double seconds(chrono::steady_clock::time_point t){return chrono::duration<double>(chrono::steady_clock::now()-t).count();}
static string json_escape(string s){string r;for(char c:s){if(c=='"'||c=='\\')r+='\\';if((unsigned char)c>=32)r+=c;}return r;}
void stats_out(const Rend&r,double total,const string&path){
 auto &s=r.stats;ostream* os=&cerr;ofstream f;if(!path.empty()){f.open(path);if(!f)throw runtime_error("Cannot write metrics");os=&f;}
 *os<<"{\n"
 <<" \"device\":\""<<json_escape(r.device)<<"\",\n \"mode\":\""<<(r.fast?(r.tile_mode?"tile-v2":"exact-v1"):"baseline")<<"\",\n \"width\":"<<r.w<<", \"height\":"<<r.h<<",\n"
 <<" \"frames\":"<<s.total<<", \"rendered\":"<<s.rendered<<", \"reused\":"<<s.reused<<",\n"
 <<" \"submitted\":"<<s.submitted<<", \"culled\":"<<s.culled<<", \"actual_draw_calls\":"<<s.draws<<",\n"
 <<" \"cache_hits\":"<<s.cache_hits<<", \"cache_rebuilds\":"<<s.cache_rebuilds<<", \"restored_pixels\":"<<s.cache_pixels<<", \"full_restore_pixels\":"<<s.full_restore_pixels<<",\n"
 <<" \"mipmap_generations\":"<<s.mipmaps<<", \"read_pixels\":"<<s.read_pixels<<", \"partial_reads\":"<<s.partial_reads<<",\n \"elapsed_seconds\":"<<total<<", \"fps\":"<<(s.total/max(total,.000001))<<",\n"
 <<" \"region_frames\":"<<s.region_frames<<", \"dirty_pixels\":"<<s.dirty_pixels<<", \"tile_rectangles\":"<<s.tile_rectangles<<",\n"
 <<" \"prepare_seconds\":"<<s.ms_prepare<<", \"submit_seconds\":"<<s.ms_render<<", \"readback_seconds\":"<<s.ms_read<<", \"output_seconds\":"<<s.ms_output<<"\n}\n";
}
bool read_frame(istream&in,Rend&r){
 string cmd; if(!(in>>cmd))return false;if(cmd!="frame")throw runtime_error("Scene stream: expected frame"); V e,a,l;double fov,g;
 if(!(in>>e[0]>>e[1]>>e[2]>>a[0]>>a[1]>>a[2]>>fov>>g>>l[0]>>l[1]>>l[2]))throw runtime_error("Invalid frame header");
 if(!isfinite(fov)||fov<=1||fov>=175||!isfinite(g))throw runtime_error("Invalid camera/lighting");
 r.start(e,a,fov*M_PI/180,g);r.light_pos(l);
 while(in>>cmd){if(cmd=="end")return true;if(cmd!="draw")throw runtime_error("Expected draw or end, got "+cmd);string mesh;double k,em;int blend;V col;M mat;in>>mesh>>k>>em>>blend>>col[0]>>col[1]>>col[2];for(float &v:mat)in>>v;if(!in)throw runtime_error("Invalid draw record");r.emission(em);r.draw_matrix(mesh,mat,col,k,blend!=0);}
 throw runtime_error("Scene stream ended without end marker");
}
int run(int argc,char**argv){
 try{
 if(argc<5||string(argv[1])=="--help"){cerr<<"FastReel 2.0 | fastreel WIDTH HEIGHT START COUNT [--baseline] [--v1] [--no-dirty] [--obj FILE] [--scene STREAM] [--stats JSON]\nOutput: raw RGB24, top-down, 60fps for demo; generic scene stream fps owned by exporter.\n";return argc<5?1:0;}
 int w=stoi(argv[1]),h=stoi(argv[2]),start=stoi(argv[3]),n=stoi(argv[4]);if(w<16||h<16||w>8192||h>8192||start<0||n<=0||n>1000000)throw runtime_error("Invalid dimensions/range");
 bool fast=true,dirty=true,tiles=true,sparse=false,tiny=false,precise=false,shader_opt=false,blit=false;int fps=60,keyint=1800;uint64_t maxbytes=4000000000ULL;string obj="assets.obj",scene,stats,reference,trackfile,framefile;
 for(int i=5;i<argc;i++){string a=argv[i];if(a=="--baseline")fast=false;else if(a=="--v1")tiles=false;else if(a=="--no-dirty"){dirty=false;tiles=false;}else if(a=="--sparse-h264")sparse=true;else if(a=="--tiny-demo")tiny=true;else if(a=="--precise-delta")precise=true;else if(a=="--fast-shader")shader_opt=true;else if(a=="--blit-no-glow")blit=true;else if(a=="--obj"||a=="--scene"||a=="--tracks"||a=="--stats"||a=="--fps"||a=="--keyint"||a=="--max-bytes"||a=="--reference-yuv"||a=="--frame-list"){if(i+1>=argc)throw runtime_error("Missing arg: "+a);string val=argv[++i];if(a=="--obj")obj=val;else if(a=="--scene")scene=val;else if(a=="--tracks")trackfile=val;else if(a=="--stats")stats=val;else if(a=="--fps")fps=stoi(val);else if(a=="--keyint")keyint=stoi(val);else if(a=="--max-bytes")maxbytes=stoull(val);else if(a=="--frame-list")framefile=val;else reference=val;}else throw runtime_error("Unknown option: "+a);}
 Rend r(w,h,obj.c_str(),fast,dirty,tiles,shader_opt);r.precise=precise;r.blit_no_glow=blit;V eye{.03,-3.4,1.35},at{0,0,.54};double fov=43*M_PI/180.;
 vector<unsigned char> raw(size_t(w)*h*3),flipped(raw.size());ifstream input;if(!scene.empty()){input.open(scene);if(!input)throw runtime_error("Cannot open scene stream");if(start!=0)throw runtime_error("Scene stream start must be 0");}
 unique_ptr<Animation> animation;if(!trackfile.empty())animation=make_unique<Animation>(trackfile);
 unique_ptr<Sparse264> encoder;if(sparse)encoder=make_unique<Sparse264>(w,h,fps,keyint,maxbytes,reference);
 vector<int> selected;if(!framefile.empty()){if(!animation)throw runtime_error("--frame-list requires --tracks");ifstream f(framefile);int q;while(f>>q){if(q<0)throw runtime_error("Invalid frame list");selected.push_back(q);}if((int)selected.size()!=n)throw runtime_error("Frame list size mismatch");}else{selected.resize(n);iota(selected.begin(),selected.end(),start);}
 auto all=chrono::steady_clock::now();for(int seq=0;seq<n;seq++){int i=selected[seq];
  auto tm=chrono::steady_clock::now();
  if(animation)animation->frame(r,i);else if(tiny){
   double t=i/60.;r.start({0,-6,2.9},{0,0,1.2},45*M_PI/180,0);r.light_pos({0,0,0});
   r.draw("block",I,{0,2.8,1.4},{9,.15,8},I,c(190,203,205),17);
   r.draw("block",I,{0,0,-.08},{9,9,.15},I,c(215,210,196),17);
   r.draw("rounded_box",I,{0,.5,.12},{2.9,1.8,.24},I,c(50,103,112),0);
   r.draw("rounded_box",I,{0,.45,.26},{2.75,1.67,.05},I,c(246,219,156),0);
   r.draw("ball",I,{.75*sin(t*1.741)+.13*sin(t*.381),.4+.25*sin(t*1.219),.37},{.092,.092,.092},I,c(218,89,65),0);
  }else if(scene.empty()){double t=i/60.;r.start(eye,at,fov,flash(t));r.light_pos(t<6.1?V{0,-.65,.09}:V{0,1.85,.14});garage(r);bowl(r,t);launch_fx(r,t);person(r,t);}else if(!read_frame(input,r))throw runtime_error("Scene stream ended too early");
  r.stats.ms_prepare+=seconds(tm);tm=chrono::steady_clock::now();
  bool updated=r.composite(eye,at,fov,0);r.stats.ms_render+=seconds(tm);tm=chrono::steady_clock::now();
  if(updated){vector<Rect> regions=r.output_regions.empty()?vector<Rect>{r.output_damage}:r.output_regions;for(Rect d:regions){int rw=d.x1-d.x0,rh=d.y1-d.y0;glReadPixels(d.x0,d.y0,rw,rh,0x1907,0x1401,raw.data());for(int j=0;j<rh;j++)memcpy(flipped.data()+(size_t(h-1-(d.y0+j))*w+d.x0)*3,raw.data()+size_t(j)*rw*3,size_t(rw)*3);r.stats.read_pixels+=d.area();if(d.area()<1LL*w*h)r.stats.partial_reads++;}}
  r.stats.ms_read+=seconds(tm);tm=chrono::steady_clock::now();
  if(encoder){encoder->encode(flipped,r.output_regions.empty()?vector<Rect>{r.output_damage}:r.output_regions,updated);}else if(fwrite(flipped.data(),1,flipped.size(),stdout)!=flipped.size())throw runtime_error("Output write failed");r.stats.ms_output+=seconds(tm);
  if((seq+1)%max(60,n/30)==0)cerr<<"Rendered "<<seq+1<<"/"<<n<<" in "<<seconds(all)<<"s, reused "<<r.stats.reused<<"\n";
 }
 fflush(stdout);if(encoder)cerr<<"SPARSE264 frames="<<encoder->frames<<" pcm="<<encoder->pcm<<" skipped="<<encoder->skipped<<" bytes="<<encoder->bytes<<"\n";stats_out(r,seconds(all),stats);return 0;
 }catch(const exception&e){cerr<<"FastReel error: "<<e.what()<<endl;return 1;}
}

} // namespace se_raster
