#include <bits/stdc++.h>
#include <filesystem>
#include <omp.h>
namespace se_castlight {
using namespace std;
namespace fs=std::filesystem;
using V=array<double,3>; using M=array<float,16>;
V operator+(V a,V b){return {a[0]+b[0],a[1]+b[1],a[2]+b[2]};}
V operator-(V a,V b){return {a[0]-b[0],a[1]-b[1],a[2]-b[2]};}
V operator*(V a,double b){return {a[0]*b,a[1]*b,a[2]*b};}
double dot(V a,V b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
V cross(V a,V b){return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};}
V norm(V a){return a*(1/max(1e-12,sqrt(dot(a,a))));}
M mm(M a,M b){M r={};for(int j=0;j<4;j++)for(int i=0;i<4;i++)for(int k=0;k<4;k++)r[j*4+i]+=a[k*4+i]*b[j*4+k];return r;}
M look(V eye,V at){auto f=norm(at-eye),s=norm(cross(f,{0,0,1})),u=cross(s,f);return {(float)s[0],(float)u[0],(float)-f[0],0,(float)s[1],(float)u[1],(float)-f[1],0,(float)s[2],(float)u[2],(float)-f[2],0,(float)-dot(s,eye),(float)-dot(u,eye),(float)dot(f,eye),1};}
M ortho(double l,double r,double b,double t,double n,double f){return {(float)(2/(r-l)),0,0,0,0,(float)(2/(t-b)),0,0,0,0,(float)(-2/(f-n)),0,(float)(-(r+l)/(r-l)),(float)(-(t+b)/(t-b)),(float)(-(f+n)/(f-n)),1};}
extern "C" {
void* eglGetPlatformDisplay(unsigned,void*,const int*); unsigned eglInitialize(void*,int*,int*);unsigned eglChooseConfig(void*,const int*,void**,int,int*); unsigned eglBindAPI(unsigned);void* eglCreatePbufferSurface(void*,void*,const int*);void* eglCreateContext(void*,void*,void*,const int*);unsigned eglMakeCurrent(void*,void*,void*,void*);
const char* glGetString(unsigned);void glViewport(int,int,int,int);void glClearColor(float,float,float,float);void glClear(unsigned);void glEnable(unsigned);void glDisable(unsigned);void glDepthFunc(unsigned);void glBlendFunc(unsigned,unsigned);unsigned glCreateShader(unsigned);void glShaderSource(unsigned,int,const char*const*,const int*);void glCompileShader(unsigned);void glGetShaderiv(unsigned,unsigned,int*);void glGetShaderInfoLog(unsigned,int,int*,char*);unsigned glCreateProgram();void glAttachShader(unsigned,unsigned);void glLinkProgram(unsigned);void glGetProgramiv(unsigned,unsigned,int*);void glGetProgramInfoLog(unsigned,int,int*,char*);void glUseProgram(unsigned);int glGetUniformLocation(unsigned,const char*);void glUniformMatrix4fv(int,int,unsigned char,const float*);void glUniform3f(int,float,float,float);void glUniform1f(int,float);void glGenVertexArrays(int,unsigned*);void glBindVertexArray(unsigned);void glGenBuffers(int,unsigned*);void glBindBuffer(unsigned,unsigned);void glBufferData(unsigned,ptrdiff_t,const void*,unsigned);void glVertexAttribPointer(unsigned,int,unsigned,unsigned char,int,const void*);void glEnableVertexAttribArray(unsigned);void glDrawArrays(unsigned,int,int);void glPixelStorei(unsigned,int);void glReadPixels(int,int,int,int,unsigned,unsigned,void*);void glGenFramebuffers(int,unsigned*);void glBindFramebuffer(unsigned,unsigned);void glFramebufferTexture2D(unsigned,unsigned,unsigned,unsigned,int);unsigned glCheckFramebufferStatus(unsigned);void glGenTextures(int,unsigned*);void glBindTexture(unsigned,unsigned);void glTexImage2D(unsigned,int,int,int,int,int,unsigned,unsigned,const void*);void glTexParameteri(unsigned,unsigned,int);void glGenerateMipmap(unsigned);void glGenRenderbuffers(int,unsigned*);void glBindRenderbuffer(unsigned,unsigned);void glRenderbufferStorage(unsigned,unsigned,int,int);void glFramebufferRenderbuffer(unsigned,unsigned,unsigned,unsigned);void glActiveTexture(unsigned);void glUniform1i(int,int);void glUniform2f(int,float,float);void glBlitFramebuffer(int,int,int,int,int,int,int,int,unsigned,unsigned);void glScissor(int,int,int,int);
}
extern "C" {void glDrawBuffer(unsigned);void glReadBuffer(unsigned);void glDeleteBuffers(int,const unsigned*);void glDeleteVertexArrays(int,const unsigned*);void glDeleteTextures(int,const unsigned*);void glDeleteShader(unsigned);void glPolygonOffset(float,float);unsigned glGetError();}
unsigned shader(unsigned type,const char*src){unsigned s=glCreateShader(type);glShaderSource(s,1,&src,nullptr);glCompileShader(s);int ok;glGetShaderiv(s,0x8B81,&ok);if(!ok){char b[8192]={};glGetShaderInfoLog(s,sizeof(b),nullptr,b);throw runtime_error(b);}return s;}
unsigned program(const char* vs,const char* fs){auto p=glCreateProgram();auto a=shader(0x8B31,vs),b=shader(0x8B30,fs);glAttachShader(p,a);glAttachShader(p,b);glLinkProgram(p);glDeleteShader(a);glDeleteShader(b);int ok;glGetProgramiv(p,0x8B82,&ok);if(!ok){char b[8192]={};glGetProgramInfoLog(p,sizeof(b),nullptr,b);throw runtime_error(b);}return p;}
struct Box{V lo{1e30,1e30,1e30},hi{-1e30,-1e30,-1e30};void grow(V p){for(int k=0;k<3;k++){lo[k]=min(lo[k],p[k]);hi[k]=max(hi[k],p[k]);}}void grow(Box b){grow(b.lo);grow(b.hi);}};
struct Tri{array<int,3> ids;V color;float rough;int skin;Box box;V center;};
struct Model{vector<V> p,n;vector<Tri> tri;vector<float> ao;bool clay=false,shortSleeves=false;V faceC{},faceR{};};
bool containsAny(const string&s,initializer_list<const char*> a){for(auto k:a)if(s.find(k)!=string::npos)return true;return false;}
Model load(const fs::path&d){
 map<string,V> mats;ifstream mi(d/"character.mtl");string line,mat;
 if(!mi)throw runtime_error("Missing MTL "+d.string());
 while(getline(mi,line)){istringstream s(line);string k;s>>k;if(k=="newmtl")s>>mat;else if(k=="Kd"){V c;s>>c[0]>>c[1]>>c[2];mats[mat]=c;}}
 ifstream in(d/"character.obj");if(!in)throw runtime_error("Missing OBJ");Model m;{ifstream pf(d/"profile.json");string str((istreambuf_iterator<char>(pf)),{});m.clay=str.find("\"pea_revision\":3")!=string::npos;m.shortSleeves=str.find("\"short_sleeves\":true")!=string::npos;}string name;V c{.7,.7,.7};Box box,faceBox;
 while(getline(in,line)){istringstream s(line);string k;s>>k;if(k=="v"){V p;s>>p[0]>>p[1]>>p[2];m.p.push_back(p);box.grow(p);if(name=="head")faceBox.grow(p);}else if(k=="o"||k=="g")s>>name;else if(k=="usemtl"){s>>mat;c=mats.at(mat);}else if(k=="f"){
 vector<int> ids;string a;while(s>>a){if(a[0]=='#')break;int q=stoi(a.substr(0,a.find('/')));q=q>0?q-1:int(m.p.size())+q;if(q<0||q>=int(m.p.size()))throw runtime_error("Invalid OBJ index");ids.push_back(q);}
 bool skin=containsAny(name,{"head","neck","ear","nose","palm","finger","thumb","skin","leg","hand","arm","lid"});
 bool hair=containsAny(name,{"hair","lock","brow","beard","bun","braid","fringe","mustache","moustache","curl"});if(m.clay&&m.shortSleeves&&name.rfind("cuff_",0)==0)skin=true;
 bool eye=containsAny(name,{"pupil","eye_white"});float rough=eye?.30f:hair?.65f:skin?.64f:containsAny(name,{"shoe","sneaker","sole"})?.73f:.87f;
 for(size_t j=1;j+1<ids.size();j++)m.tri.push_back({{ids[0],ids[j],ids[j+1]},c,rough,(m.clay?(eye?4:hair?2:skin?1:3):int(skin&&!hair&&!eye)),{},{}});
 }}
 double h=box.hi[2]-box.lo[2];if(h<=0||m.tri.empty())throw runtime_error("Invalid model");V center{(box.lo[0]+box.hi[0])/2,(box.lo[1]+box.hi[1])/2,box.lo[2]};
 m.faceC=((faceBox.lo+faceBox.hi)*.5-center)*(1/h);m.faceR=(faceBox.hi-faceBox.lo)*(.5/h);for(auto &p:m.p){p=(p-center)*(1/h);}m.n.resize(m.p.size());
 for(auto &t:m.tri){V a=m.p[t.ids[0]],b=m.p[t.ids[1]],c0=m.p[t.ids[2]];auto n=norm(cross(b-a,c0-a));for(int i:t.ids){m.n[i]=m.n[i]+n;t.box.grow(m.p[i]);}t.center=(a+b+c0)*(1./3);}
 for(auto &n:m.n){n=norm(n);}return m;
}
struct Node{Box b;int left=-1,right=-1,begin=0,end=0;};
struct BVH {const Model&m;vector<int> ids;vector<Node> nodes;
 BVH(const Model&x):m(x){ids.resize(x.tri.size());iota(ids.begin(),ids.end(),0);nodes.reserve(ids.size()*2);build(0,ids.size());}
 int build(int a,int b){int q=nodes.size();nodes.emplace_back();Box bb,cb;for(int i=a;i<b;i++){bb.grow(m.tri[ids[i]].box);cb.grow(m.tri[ids[i]].center);}nodes[q].b=bb;
 if(b-a<=8){nodes[q].begin=a;nodes[q].end=b;return q;}V ext=cb.hi-cb.lo;int k=max_element(ext.begin(),ext.end())-ext.begin();int mid=(a+b)/2;nth_element(ids.begin()+a,ids.begin()+mid,ids.begin()+b,[&](int i,int j){return m.tri[i].center[k]<m.tri[j].center[k];});int l=build(a,mid),r=build(mid,b);nodes[q].left=l;nodes[q].right=r;return q;}
 bool bounds(const Box&b,V o,V inv,double tmax)const{double a=0,z=tmax;for(int k=0;k<3;k++){double l=(b.lo[k]-o[k])*inv[k],h=(b.hi[k]-o[k])*inv[k];if(l>h)swap(l,h);a=max(a,l);z=min(z,h);if(a>z)return false;}return true;}
 double ray(V o,V d,double tmax)const{V inv;for(int k=0;k<3;k++)inv[k]=1/(abs(d[k])>1e-12?d[k]:copysign(1e-12,d[k]));int stack[96],n=0;stack[n++]=0;double best=tmax;
 while(n){const auto &x=nodes[stack[--n]];if(!bounds(x.b,o,inv,best))continue;if(x.left>=0){stack[n++]=x.left;stack[n++]=x.right;continue;}for(int j=x.begin;j<x.end;j++){auto&t=m.tri[ids[j]];V a=m.p[t.ids[0]],e=m.p[t.ids[1]]-a,f=m.p[t.ids[2]]-a,h=cross(d,f);double det=dot(e,h);if(abs(det)<1e-12)continue;double invdet=1/det;V s=o-a;double u=dot(s,h)*invdet;if(u<0||u>1)continue;V q=cross(s,e);double v=dot(d,q)*invdet;if(v<0||u+v>1)continue;double r=dot(f,q)*invdet;if(r>0.0004&&r<best)best=r;}}
 if(d[2]<-1e-8){double g=-o[2]/d[2];if(g>.0004&&g<best)best=g;}return best;}
};
void bakeAO(Model&m,int rays){BVH b(m);m.ao.resize(m.p.size());const double radius=.16;
 #pragma omp parallel for schedule(dynamic,128)
 for(int i=0;i<(int)m.p.size();i++){V n=m.n[i],t=norm(cross(abs(n[2])>.95?V{0,1,0}:V{0,0,1},n)),s=cross(n,t),o=m.p[i]+n*.0018;double occ=0;for(int j=0;j<rays;j++){double a=(j+.5)/rays,phi=2.399963229728653*j;V d=t*(sqrt(a)*cos(phi))+s*(sqrt(a)*sin(phi))+n*sqrt(1-a);double hit=b.ray(o,d,radius);occ+=pow(max(0.,1-hit/radius),1.35);}m.ao[i]=clamp(1.0-.88*occ/rays,.20,1.0);}
 // Smooth only mesh-connected vertices; disconnected parts remain separate.
 vector<float> sum(m.ao.size());vector<int> cnt(m.ao.size());for(auto&t:m.tri)for(int j=0;j<3;j++){int a=t.ids[j],b=t.ids[(j+1)%3];sum[a]+=m.ao[b];sum[b]+=m.ao[a];cnt[a]++;cnt[b]++;}
 for(size_t i=0;i<m.ao.size();i++)if(cnt[i])m.ao[i]=.65f*m.ao[i]+.35f*sum[i]/cnt[i];
}
const char* depthVS=R"(#version 330 core
layout(location=0)in vec3 P;uniform mat4 VP;void main(){gl_Position=VP*vec4(P,1);})";
const char* depthFS=R"(#version 330 core
void main(){})";
const char* VS=R"(#version 330 core
layout(location=0)in vec3 P;layout(location=1)in vec3 N;layout(location=2)in vec3 C;layout(location=3)in vec3 info;
uniform mat4 VP;out vec3 p;out vec3 n;out vec3 col;out vec3 props;
void main(){p=P;n=N;col=C;props=info;gl_Position=VP*vec4(P,1);})";
const char* FS=R"(#version 330 core
in vec3 p;in vec3 n;in vec3 col;in vec3 props;out vec4 frag;
uniform vec3 camera;uniform mat4 L0,L1,L2,L3,L4;
uniform sampler2D S0,S1,S2,S3,S4;
uniform vec3 D0,D1,D2,D3,D4;uniform int flatMode,clayMode;uniform vec3 faceC,faceR;
const vec2 taps[9]=vec2[9](vec2(0),vec2(-.91,-.41),vec2(.94,-.28),vec2(-.33,.86),vec2(.42,.82),vec2(-.18,-.76),vec2(.76,.33),vec2(-.78,.31),vec2(.37,-.62));
float shadow(sampler2D map,mat4 m,vec3 N,vec3 L,float spread){
 vec4 q=m*vec4(p+N*.0008,1);vec3 uv=q.xyz/q.w*.5+.5;
 if(uv.x<0||uv.x>1||uv.y<0||uv.y>1||uv.z>1)return 1.;
 float bias=.00042+.00068*(1.-max(dot(N,L),0.));float v=0.;
 vec2 st=1./vec2(textureSize(map,0));
 // PCSS: estimate receiver-blocker separation, then widen the area-light filter.
 float blocker=0.,number=0.;
 for(int i=0;i<16;i++){float fi=float(i);float r=sqrt((fi+.5)/16.);float phi=fi*2.39996323;float z=texture(map,uv.xy+vec2(cos(phi),sin(phi))*r*st*22.).r;if(z<uv.z-bias){blocker+=z;number+=1.;}}
 if(number<.5)return 1.;
 float radius=clamp(spread+(uv.z-blocker/number)*850.,spread,72.);
 for(int i=0;i<40;i++){float fi=float(i);float r=sqrt((fi+.5)/40.);float phi=fi*2.39996323;v+=step(uv.z-bias,texture(map,uv.xy+vec2(cos(phi),sin(phi))*r*st*radius).r);}
 return v/40.;
}
vec3 lin(vec3 c){return pow(max(c,vec3(0)),vec3(2.2));}
vec3 encode(vec3 c){return pow(max(c,vec3(0)),vec3(1./2.2));}
vec3 lighting(vec3 N,vec3 V,vec3 L,vec3 base,vec3 tint,float energy,float visibility,float rough,float skin){
 float nl=max(dot(N,L),0.);float wrap=mix(nl,max((dot(N,L)+.24)/1.24,0.),skin*.18);
 vec3 H=normalize(L+V);float gloss=pow(max(dot(N,H),0.),mix(85.,12.,rough));
 float spec=gloss*(1.-rough*.7)*.12*nl;
 return tint*energy*visibility*(base*wrap+vec3(spec));
}
float hash3(vec3 q){return fract(sin(dot(q,vec3(127.1,311.7,74.7)))*43758.5453);}
float noise3(vec3 x){vec3 i=floor(x),f=fract(x);f=f*f*(3.-2.*f);return mix(mix(mix(hash3(i),hash3(i+vec3(1,0,0)),f.x),mix(hash3(i+vec3(0,1,0)),hash3(i+vec3(1,1,0)),f.x),f.y),mix(mix(hash3(i+vec3(0,0,1)),hash3(i+vec3(1,0,1)),f.x),mix(hash3(i+vec3(0,1,1)),hash3(i+vec3(1,1,1)),f.x),f.y),f.z);}
void main(){
 vec3 N=normalize(n),V=normalize(camera-p);bool floor=props.z<-.5;
 if(flatMode==1){frag=vec4(floor?vec3(.80,.78,.74):col*(.69+.30*max(dot(N,D0),0.)),1);return;}
 float a=shadow(S0,L0,N,D0,3.5),b=shadow(S1,L1,N,D1,4.5),c=shadow(S2,L2,N,D2,4.5);
 float fill=shadow(S3,L3,N,D3,5.),rim=shadow(S4,L4,N,D4,5.);
 if(floor){
   float vis=(a+b+c)/3.;float distant=exp(-1.8*dot(p.xy,p.xy));float contact=1.-distant*(.39*(1.-vis)+.035*(1.-fill)+.025*(1.-rim));
   // Warm seamless studio background with a restrained falloff, independent of material.
   float grad=.935+.065*smoothstep(-.8,2.5,p.y);
   vec3 beige=vec3(.827,.811,.774)*grad;frag=vec4(beige*pow(max(contact,.1),.68),1);return;
 }
 float rough=props.x,ao=props.y,skin=props.z;
 vec3 c0=col;
 if(clayMode==1){
   float id=skin;skin=id==1.?1.:0.;
   float fine=noise3(p*620.),mid=noise3(p*170.),large=noise3(p*35.);
   float tex=(fine-.5)*.048+(mid-.5)*.045;
   if(id==1.){
    vec3 q=(p-faceC)/max(faceR,vec3(.01));
    float cheek=exp(-pow((abs(q.x)-.55)/.32,2.)-pow((q.z+.24)/.39,2.))*smoothstep(-.1,.8,-q.y);
    float warmth=clamp(cheek*.38+(large-.5)*.06,0.,.38);
    c0=mix(c0,c0*vec3(1.13,.74,.68),warmth);
    tex+=(large-.5)*.065;rough=.72;
   }else if(id==2.){
    float groove=sin(p.x*390.+p.z*65.+noise3(p*vec3(20.,18.,11.))*17.);
    tex+=(groove*.5+(mid-.5))*.055;rough=.78;
   }else if(id==3.){
    float weave=sin(p.x*1800.)*sin(p.z*2100.);tex+=weave*.026;rough=.88;
   }else if(id==4.){tex*=.2;rough=.59;}
   c0*=1.+tex;
   if(id!=4.){vec3 t=vec3(noise3(p*310.+vec3(3,0,0)),noise3(p*310.+vec3(0,5,0)),noise3(p*310.+vec3(0,0,7)))-.5;N=normalize(N+.075*(t-N*dot(N,t)));}
 }
 vec3 base=lin(c0);float hemi=.50+.50*N.z;
 vec3 ambient=base*mix(vec3(.34,.35,.38),vec3(.51,.50,.47),hemi)*mix(.38,1.,ao);
 vec3 C=ambient;
 C+=lighting(N,V,D0,base,vec3(1.0,.94,.85),.42,a,rough,skin);
 C+=lighting(N,V,D1,base,vec3(1.0,.96,.90),.42,b,rough,skin);
 C+=lighting(N,V,D2,base,vec3(1.0,.93,.84),.42,c,rough,skin);
 C+=lighting(N,V,D3,base,vec3(.79,.89,1.0),.39,fill,rough,skin);
 C+=lighting(N,V,D4,base,vec3(1.0,.94,.83),.50,rim,rough,skin);
 C*=mix(.72,1.,ao);
 // Gentle shoulder avoids clipping pale clothing, while keeping dark skin distinct.
 C=C/(vec3(1.)+.19*C);frag=vec4(clamp(encode(C),0.,1.),1);
})";
struct GLMesh{unsigned vao=0,vbo=0;int count=0;};
void append(vector<float>&v,V p,V n,V c,float rough,float ao,float skin){for(auto a:p)v.push_back(a);for(auto a:n)v.push_back(a);for(auto a:c)v.push_back(a);v.insert(v.end(),{rough,ao,skin});}
GLMesh upload(const vector<float>&data){GLMesh m;m.count=data.size()/12;glGenVertexArrays(1,&m.vao);glBindVertexArray(m.vao);glGenBuffers(1,&m.vbo);glBindBuffer(0x8892,m.vbo);glBufferData(0x8892,data.size()*sizeof(float),data.data(),0x88E4);for(int i=0;i<4;i++){glEnableVertexAttribArray(i);glVertexAttribPointer(i,3,0x1406,0,12*sizeof(float),(const void*)(uintptr_t)(i*3*sizeof(float)));}return m;}
void draw(GLMesh m){glBindVertexArray(m.vao);glDrawArrays(4,0,m.count);}
void release(GLMesh m){glDeleteBuffers(1,&m.vbo);glDeleteVertexArrays(1,&m.vao);}
void matrix(unsigned p,const string&n,const M&m){glUniformMatrix4fv(glGetUniformLocation(p,n.c_str()),1,0,m.data());}
void uvec(unsigned p,const string&n,V v){glUniform3f(glGetUniformLocation(p,n.c_str()),v[0],v[1],v[2]);}
int run(int argc,char**argv){try{
 if(argc<3){cerr<<"Usage: castlight models_dir out_dir [width=768] [height=1152] [only=all] [AO rays=32] [supersample=1] [flat=0/1]\n";return 2;}
 fs::path input=argv[1],out=argv[2];int w=argc>3?stoi(argv[3]):768,h=argc>4?stoi(argv[4]):1152;string only=argc>5?argv[5]:"all";int rays=argc>6?stoi(argv[6]):32,ss=argc>7?stoi(argv[7]):1,flat=argc>8?stoi(argv[8]):0;
 if(w<64||h<64||w>2160||h>3240||rays<1||rays>128||ss<1||ss>2)throw runtime_error("Bad settings");
 fs::create_directories(out);int W=w*ss,H=h*ss,SM=1024;
 void* d=eglGetPlatformDisplay(0x31DD,nullptr,nullptr);int ma=0,mi=0; if(!d||!eglInitialize(d,&ma,&mi))throw runtime_error("EGL initialize failed");void* cfg=nullptr;int count=0;
 int attrs[]={0x3033,1,0x3040,8,0x3024,8,0x3023,8,0x3022,8,0x3025,24,0x3038};if(!eglChooseConfig(d,attrs,&cfg,1,&count)||!count)throw runtime_error("EGL config failed");
 eglBindAPI(0x30A2);int pa[]={0x3057,W,0x3056,H,0x3038};auto surf=eglCreatePbufferSurface(d,cfg,pa);int ca[]={0x3098,3,0x30FB,3,0x30FD,1,0x3038};auto ctx=eglCreateContext(d,cfg,nullptr,ca);if(!ctx||!surf||!eglMakeCurrent(d,surf,surf,ctx))throw runtime_error("EGL GL3.3 failed");
 cerr<<"Renderer: "<<glGetString(0x1F01)<<" | "<<glGetString(0x1F02)<<"\n";glEnable(0x0B71);glDepthFunc(0x0203);
 auto dp=program(depthVS,depthFS),sp=program(VS,FS);
 unsigned fbo,tex[5];glGenFramebuffers(1,&fbo);glGenTextures(5,tex);
 for(int i=0;i<5;i++){glBindTexture(0x0DE1,tex[i]);glTexImage2D(0x0DE1,0,0x81A6,SM,SM,0,0x1902,0x1406,nullptr);glTexParameteri(0x0DE1,0x2801,0x2600);glTexParameteri(0x0DE1,0x2800,0x2600);glTexParameteri(0x0DE1,0x2802,0x812F);glTexParameteri(0x0DE1,0x2803,0x812F);}
 vector<float> fd;for(V p:{V{-20,-20,-.0008},V{20,-20,-.0008},V{20,20,-.0008},V{-20,-20,-.0008},V{20,20,-.0008},V{-20,20,-.0008}})append(fd,p,{0,0,1},{.8,.8,.8},1,1,-1);auto floor=upload(fd);
 // Three spatially separated key-light samples, independent soft fill and rim.
 array<V,5> lights={V{-2.5,-4,5.1},V{-2.85,-3.85,5.3},V{-2.15,-4.15,4.9},V{4.3,-2.3,3.1},V{1.6,3.7,4.8}};V target{0,0,.45};
 array<M,5> shadowVP;array<V,5> dirs;
 for(int i=0;i<5;i++){dirs[i]=norm(lights[i]-target);shadowVP[i]=mm(ortho(-1.20,1.20,-1.20,1.20,.1,12),look(lights[i],target));}
 V eye{1.15,-3.55,1.03},at{0,0,.49};double vh=1.18,hw=vh*w/h/2;M cam=mm(ortho(-hw,hw,-vh/2,vh/2,.1,40),look(eye,at));
 vector<fs::path> folders;for(auto &e:fs::directory_iterator(input))if(e.is_directory()&&fs::exists(e.path()/"character.obj")&&(only=="all"||e.path().filename()==only))folders.push_back(e.path());sort(folders.begin(),folders.end());if(folders.empty())throw runtime_error("No matching characters");
 ofstream log(out/"render_metrics.csv");log<<"character,vertices,triangles,ao_seconds,render_seconds,total_seconds,ao_mean\n";auto all=chrono::steady_clock::now();auto elapsed=[](auto a){return chrono::duration<double>(chrono::steady_clock::now()-a).count();};
 for(auto&dir:folders){auto start=chrono::steady_clock::now();auto m=load(dir);auto aoStart=chrono::steady_clock::now();if(flat)m.ao.assign(m.p.size(),1);else bakeAO(m,rays);double aoTime=elapsed(aoStart);auto renderStart=chrono::steady_clock::now();vector<float> data;data.reserve(m.tri.size()*36);for(auto&t:m.tri)for(int i:t.ids)append(data,m.p[i],m.n[i],t.color,t.rough,m.ao[i],t.skin);auto mesh=upload(data);
 glBindFramebuffer(0x8D40,fbo);glDrawBuffer(0);glReadBuffer(0);glViewport(0,0,SM,SM);glUseProgram(dp);glEnable(0x8037);glPolygonOffset(1.5,1.5);
 if(!flat)for(int i=0;i<5;i++){glFramebufferTexture2D(0x8D40,0x8D00,0x0DE1,tex[i],0);if(glCheckFramebufferStatus(0x8D40)!=0x8CD5)throw runtime_error("Shadow FBO incomplete");glClear(0x0100);matrix(dp,"VP",shadowVP[i]);draw(mesh);}
 glDisable(0x8037);glBindFramebuffer(0x8D40,0);glViewport(0,0,W,H);glClearColor(.83,.81,.77,1);glClear(0x4100);glUseProgram(sp);V ve=m.clay?V{.55,-3.65,.94}:eye;M view=m.clay?mm(ortho(-hw,hw,-vh/2,vh/2,.1,40),look(ve,at)):cam;matrix(sp,"VP",view);uvec(sp,"camera",ve);glUniform1i(glGetUniformLocation(sp,"flatMode"),flat);glUniform1i(glGetUniformLocation(sp,"clayMode"),m.clay);uvec(sp,"faceC",m.faceC);uvec(sp,"faceR",m.faceR);
 for(int i=0;i<5;i++){string j=to_string(i);matrix(sp,"L"+j,shadowVP[i]);uvec(sp,"D"+j,dirs[i]);glActiveTexture(0x84C0+i);glBindTexture(0x0DE1,tex[i]);glUniform1i(glGetUniformLocation(sp,("S"+j).c_str()),i);}
 draw(floor);draw(mesh);glPixelStorei(0x0D05,1);vector<unsigned char> buf(size_t(W)*H*3),small(size_t(w)*h*3);glReadPixels(0,0,W,H,0x1907,0x1401,buf.data());if(glGetError())throw runtime_error("GL error after readback");
 #pragma omp parallel for
 for(int y=0;y<h;y++)for(int x=0;x<w;x++)for(int c=0;c<3;c++){int sum=0;for(int yy=0;yy<ss;yy++)for(int xx=0;xx<ss;xx++)sum+=buf[((H-1-y*ss-yy)*W+x*ss+xx)*3+c];small[(y*w+x)*3+c]=(sum+ss*ss/2)/(ss*ss);}
 fs::path path=out/(dir.filename().string()+".ppm");ofstream f(path,ios::binary);f<<"P6\n"<<w<<" "<<h<<"\n255\n";f.write((const char*)small.data(),small.size());f.close();release(mesh);double rt=elapsed(renderStart),tt=elapsed(start),mean=accumulate(m.ao.begin(),m.ao.end(),0.)/m.ao.size();log<<dir.filename().string()<<","<<m.p.size()<<","<<m.tri.size()<<","<<aoTime<<","<<rt<<","<<tt<<","<<mean<<"\n";log.flush();cout<<dir.filename().string()<<" "<<fixed<<setprecision(3)<<tt<<" s (AO "<<aoTime<<", render "<<rt<<")\n"<<flush;}
 release(floor);glDeleteTextures(5,tex);cout<<"TOTAL "<<folders.size()<<" characters: "<<elapsed(all)<<" seconds\n";
 return 0;
 }catch(const exception&e){cerr<<"ERROR: "<<e.what()<<"\n";return 1;}}

} // namespace se_castlight
