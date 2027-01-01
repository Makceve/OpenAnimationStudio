// SquareEyes low-dimensional, rig-preserving parametric reconstruction.
// Original model assets are never modified. No Python or network at runtime.
#include "json.hpp"
#include <filesystem>
#include <atomic>
#include <thread>
#include <charconv>
#include <random>
using namespace std;
namespace fs=std::filesystem;
namespace se_recon {
using se::Json;using se::load_json;using se::decode;using se::read_text;using se::quote;
using V=array<double,3>; using RGB=array<int,3>;using Clock=chrono::steady_clock;
void ck(bool b,const string&s){if(!b)throw runtime_error(s);}
double elapsed(Clock::time_point t){return chrono::duration<double>(Clock::now()-t).count();}
Json obj(){Json j;j.tag=Json::OBJ;return j;}Json arr(){Json j;j.tag=Json::ARR;return j;}
Json jv(V a){return {Json(a[0]),Json(a[1]),Json(a[2])};}
Json jr(RGB a){return jv({double(a[0]),double(a[1]),double(a[2])});}
V vec(const Json&j){ck(j.array().size()==3,"Expected vec3");return{j.a[0].number(),j.a[1].number(),j.a[2].number()};}
RGB rgb(const Json&j){auto a=vec(j);RGB r{};for(int i=0;i<3;i++){ck(a[i]>=0&&a[i]<=255,"RGB range");r[i]=lround(a[i]);}return r;}
void emit(ostream&o,const Json&j){switch(j.tag){case Json::NUL:o<<"null";break;case Json::BOOL:o<<(j.b?"true":"false");break;case Json::NUM:ck(isfinite(j.num),"Non-finite value");o<<setprecision(17)<<j.num;break;case Json::STR:o<<quote(j.s);break;case Json::ARR:o<<"[";for(size_t i=0;i<j.a.size();i++){if(i)o<<",";emit(o,j.a[i]);}o<<"]";break;case Json::OBJ:o<<"{";{bool first=true;for(auto&[k,v]:j.o){if(!first)o<<",";first=false;o<<quote(k)<<":";emit(o,v);}}o<<"}";break;}}
string json(const Json&j){ostringstream s;s.imbue(locale::classic());emit(s,j);return s.str();}
void save(const fs::path&p,const Json&j){ofstream o(p);ck(bool(o),"Cannot write "+p.string());o<<json(j)<<"\n";ck(bool(o),"JSON write failure");}
V add(V a,V b){return{a[0]+b[0],a[1]+b[1],a[2]+b[2]};}V sub(V a,V b){return{a[0]-b[0],a[1]-b[1],a[2]-b[2]};}V mul(V a,double x){return{a[0]*x,a[1]*x,a[2]*x};}double dot(V a,V b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}V cross(V a,V b){return{a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};}double norm(V a){return sqrt(dot(a,a));}
V unit(V a){double n=norm(a);return n>1e-12?mul(a,1/n):V{0,1,0};}
V to_obj(V p){return{p[0],-p[2],p[1]};}V to_glb(V p){return{p[0],p[2],-p[1]};}
struct Shape {
 double height=1,body_width=1,body_depth=1,head_width=1,head_depth=1,head_height=1,neck=.7,transition=.14;
 double mix(double y)const{double t=clamp((y-neck)/transition,0.,1.);return t*t*(3-2*t);}
 double deriv(double y)const{double t=clamp((y-neck)/transition,0.,1.);return 6*t*(1-t)/transition;}
 double lift(double y)const{return max(0.,y-neck)*mix(y);}
 V warp(V p)const{double s=mix(p[1]);return {p[0]*(body_width+(head_width-body_width)*s),height*p[1]+(head_height-1)*lift(p[1]),p[2]*(body_depth+(head_depth-body_depth)*s)};}
 V normal(V p,V n)const{double s=mix(p[1]),ds=deriv(p[1]);double a=body_width+(head_width-body_width)*s,b=body_depth+(head_depth-body_depth)*s,c=height+(head_height-1)*(s+max(0.,p[1]-neck)*ds),u=p[0]*(head_width-body_width)*ds,v=p[2]*(head_depth-body_depth)*ds;ck(c>0.4&&a>0.4&&b>0.4,"Non-invertible deformation");return unit({n[0]/a,(n[1]-u*n[0]/a-v*n[2]/b)/c,n[2]/b});}
};
Shape read_shape(const Json&j,const Json&rig){
 Shape s;auto&par=rig.req("parameters");s.transition=par.req("height").number()*.09;
 for(auto&k:rig.req("joints").array())if(k.req("name").str()=="neck")s.neck=vec(k.req("position_z_up"))[2];
 auto get=[&](const char*k,double lo,double hi){double x=j.get(k).number(1);ck(isfinite(x)&&x>=lo&&x<=hi,string("Unsafe shape: ")+k);return x;};
 s.height=get("height",.90,1.10);s.body_width=get("body_width",.82,1.18);s.body_depth=get("body_depth",.85,1.15);s.head_width=get("head_width",.88,1.12);s.head_depth=get("head_depth",.88,1.12);s.head_height=get("head_height",.89,1.11);return s;
}
Json shape_json(Shape s){auto j=obj();j.o={{"height",s.height},{"body_width",s.body_width},{"body_depth",s.body_depth},{"head_width",s.head_width},{"head_depth",s.head_depth},{"head_height",s.head_height}};return j;}
uint32_t u32(string_view b,size_t p){ck(p+4<=b.size(),"Binary bounds");uint32_t x;memcpy(&x,b.data()+p,4);return x;}
void put32(ostream&o,uint32_t x){o.write(reinterpret_cast<const char*>(&x),4);}
struct Access{size_t pos,count,stride,dim;int type;};
struct GLB {
 Json j;string bin;
 GLB(const fs::path&p){string d=read_text(p);ck(d.size()>=28&&u32(d,0)==0x46546c67&&u32(d,4)==2&&u32(d,8)==d.size(),"Invalid GLB");size_t l=u32(d,12);ck(u32(d,16)==0x4e4f534a&&20+l+8<=d.size(),"Invalid JSON chunk");j=decode(d.substr(20,l));size_t k=20+l,m=u32(d,k);ck(u32(d,k+4)==0x004e4942&&k+8+m==d.size(),"Invalid BIN");bin=d.substr(k+8,m);}
 Access ac(int i,int typ=0,size_t dim=0)const{
  auto&a=j.req("accessors").array().at(i);auto&v=j.req("bufferViews").array().at(a.req("bufferView").integer());ck(v.req("buffer").integer()==0&&!a.has("sparse"),"Unsupported nonlocal/sparse accessor");
  int type=a.req("componentType").integer();string t=a.req("type").str();size_t d=t=="SCALAR"?1:t=="VEC2"?2:t=="VEC3"?3:t=="VEC4"?4:t=="MAT4"?16:0;
  size_t width=type==5126||type==5125?4:type==5123?2:type==5121?1:0;ck(d&&width&&(!typ||type==typ)&&(!dim||d==dim),"Accessor type mismatch");
  size_t base=v.get("byteOffset").integer(),rel=a.get("byteOffset").integer(),n=a.req("count").integer(),stride=v.get("byteStride").integer(d*width),length=v.req("byteLength").integer();
  ck(n>0&&stride>=d*width&&rel+(n-1)*stride+d*width<=length&&base+length<=bin.size(),"Accessor bounds");return {base+rel,n,stride,d,type};
 }
 float f(Access a,size_t k,size_t c)const{float v;memcpy(&v,bin.data()+a.pos+k*a.stride+c*4,4);ck(isfinite(v),"Invalid float");return v;}
 void fset(Access a,size_t k,size_t c,double x){float v=x;ck(isfinite(v),"Non-finite output");memcpy(bin.data()+a.pos+k*a.stride+c*4,&v,4);}
 V p(Access a,size_t k)const{return {f(a,k,0),f(a,k,1),f(a,k,2)};}
 void pset(Access a,size_t k,V p){for(int c=0;c<3;c++)fset(a,k,c,p[c]);}
 uint32_t iv(Access a,size_t k,size_t c=0)const{uint32_t u=0;size_t w=a.type==5125?4:a.type==5123?2:1;memcpy(&u,bin.data()+a.pos+k*a.stride+c*w,w);return u;}
 void bbox(int i,V lo,V hi){auto&a=j.o.at("accessors").a.at(i);a.o["min"]=jv(lo);a.o["max"]=jv(hi);}
 void write(const fs::path&p){auto s=json(j);while(s.size()%4)s+=' ';while(bin.size()%4)bin+='\0';ofstream o(p,ios::binary);ck(bool(o),"GLB output");put32(o,0x46546c67);put32(o,2);put32(o,28+s.size()+bin.size());put32(o,s.size());put32(o,0x4e4f534a);o.write(s.data(),s.size());put32(o,bin.size());put32(o,0x004e4942);o.write(bin.data(),bin.size());ck(bool(o),"GLB write");}
};
bool has(const string&s,initializer_list<const char*>k){for(auto a:k)if(s.find(a)!=string::npos)return true;return false;}
string category(const string&s){
 if(has(s,{"eye_white","pupil","mouth","teeth","tongue","lace","drawstring","button","zipper","sole","glass","frame"}))return "keep";
 if(has(s,{"hair","lock","brow","beard","bun","braid","fringe","mustache","moustache","ponytail","bang","stubble","sideburn","whisker"}))return "hair_color";
 if(has(s,{"neck","head","ear","nose","palm","finger","thumb","skin","lid","bare","hand"}))return "skin";
 if(has(s,{"trouser","pants","hip","skirt","shorts","jeans","leg_"}))return "pants";
 if(has(s,{"shoe","sneaker","boot","slipper"}))return "keep";
 return "top";
}
RGB recolor(RGB c,const string&cat,const Json&orig,const Json&newp){
 if(cat=="keep"||!newp.has(cat)||!orig.has(cat))return c;auto a=rgb(orig.req(cat)),b=rgb(newp.req(cat));RGB out{};for(int i=0;i<3;i++)out[i]=clamp(int(lround(b[i]+(c[i]-a[i])*.82)),0,255);return out;
}
double linear(double x){return x<=.04045?x/12.92:pow((x+.055)/1.055,2.4);}
RGB pea_recolor(RGB c,const string&cat,const Json&orig,const Json&newp){if(cat=="keep"||!newp.has(cat)||!orig.has(cat))return c;auto a=rgb(orig.req(cat)),b=rgb(newp.req(cat));double d=.2126*(c[0]-a[0])+.7152*(c[1]-a[1])+.0722*(c[2]-a[2]);for(int i=0;i<3;i++)b[i]=clamp(int(lround(b[i]+d*.74)),0,255);return b;}
bool valid_id(string s){return !s.empty()&&s.size()<120&&all_of(s.begin(),s.end(),[](char c){return isalnum((unsigned char)c)||c=='_'||c=='-';});}
struct Result{string id,base,error;size_t vertices=0,triangles=0,joints=0,morphs=0,degenerate=0;double seconds=0,bind_error=0,min_normal=1e9,max_normal=0,height=0;};
void append_int(string&b,int x){char s[24];auto r=to_chars(s,s+24,x);b.append(s,r.ptr);}
void append_f(string&b,double x){char s[64];auto r=to_chars(s,s+64,x,chars_format::fixed,7);ck(r.ec==errc(),"Formatting");b.append(s,r.ptr);}
void xyz(string&out,const char*prefix,V p){out+=prefix;for(int i=0;i<3;i++){if(i)out+=' ';append_f(out,p[i]);}out+='\n';}
#include "pea_face.hpp"
#include "clay_body.hpp"
Result generate_one(const fs::path&base,const fs::path&out,Json profile){
 auto t=Clock::now();Result r;r.id=profile.req("id").str();r.base=profile.req("base").str();ck(valid_id(r.id)&&valid_id(r.base),"Invalid ID/path");
 auto dir=base/r.base;auto rig=load_json(dir/"rig.json"),scene=load_json(dir/"scene.json");auto oldp=rig.req("parameters");auto shape=read_shape(profile.get("shape"),rig);GLB g(dir/"character.glb");auto&j=g.j;PeaFace face(g,profile);face.sculpt(g);ClayBody body(profile,rig);body.sculpt_arms(g,face);auto warp=[&](V p,const string&name=""){return shape.warp(body.warp(face.warp(p),name));};
 fs::path target=out/r.id,temp=out/(".tmp_"+r.id);ck(!fs::exists(target)&&!fs::exists(temp),"Output already exists");fs::create_directory(temp);
 try{
  // Rig: transform absolute joint translations, preserve hierarchy and animation rotation channels.
  auto&nodes=j.o.at("nodes").a;auto&skin=j.o.at("skins").a.at(0);auto&joints=skin.req("joints").array();auto ib=g.ac(skin.req("inverseBindMatrices").integer(),5126,16);ck(ib.count==joints.size(),"Skin count");
  vector<int> parent(nodes.size(),-1);for(size_t i=0;i<nodes.size();i++)if(nodes[i].has("children"))for(auto&c:nodes[i].req("children").array()){int k=c.integer();ck(k>=0&&k<int(nodes.size())&&parent[k]<0,"Invalid node tree");parent[k]=i;}
  vector<V> globals(nodes.size());vector<int> done(nodes.size());function<V(int)> visit=[&](int i){if(done[i]==1)return globals[i];ck(done[i]!=2,"Cycle");done[i]=2;auto&n=nodes[i];ck(!n.has("rotation")&&!n.has("scale")&&!n.has("matrix"),"Template must use translation-only rest skeleton");V local=n.has("translation")?vec(n.req("translation")):V{0,0,0};globals[i]=parent[i]<0?local:add(visit(parent[i]),local);done[i]=1;return globals[i];};
  for(auto&n:joints)visit(n.integer());for(size_t k=0;k<joints.size();k++){int ni=joints[k].integer();V p=warp(globals[ni],nodes[ni].req("name").str());V pp=parent[ni]<0?V{0,0,0}:warp(globals[parent[ni]],nodes[parent[ni]].req("name").str());nodes[ni].o["translation"]=jv(sub(p,pp));
   for(int a=0;a<16;a++){double exp=(a%5==0)?1:0;if(a>=12&&a<=14)exp=-globals[ni][a-12];ck(abs(g.f(ib,k,a)-exp)<1e-4,"Source inverse bind mismatch");double v=(a%5==0)?1:0;if(a>=12&&a<=14)v=-p[a-12];g.fset(ib,k,a,v);}
   for(int a=0;a<3;a++)r.bind_error=max(r.bind_error,abs(g.f(ib,k,12+a)+p[a]));
  }r.joints=joints.size();nodes[0].o["name"]=r.id;
  // One global C1 deformation field keeps seams together across separately skinned parts.
  auto&meshes=j.o.at("meshes").a;auto origm=j.req("materials").array();Json newm=arr();map<tuple<int,int,int,int>,int> materials;map<string,Json*> scene_objects;
  for(auto&o:scene.o.at("objects").a)scene_objects[o.req("mesh").str()]=&o;
  map<string,V> actualCenters;
  string ob="mtllib character.mtl\n",mt;ob.reserve(g.bin.size()*2);mt.reserve(16384);int offset=1;
  V gmin{1e20,1e20,1e20},gmax{-1e20,-1e20,-1e20};
  for(size_t mi=0;mi<meshes.size();mi++){
   auto&m=meshes[mi];string name=m.req("name").str();ck(valid_id(name)&&scene_objects.count(name),"Missing scene part "+name);auto&so=*scene_objects[name];RGB source=rgb(so.req("color")),color=face.facial_color(name,(face.enabled?pea_recolor(source,category(name),oldp,profile):recolor(source,category(name),oldp,profile)),profile);if(body.on&&body.shortSleeves&&name.rfind("cuff_",0)==0)color=rgb(profile.req("skin"));so.o["color"]=jr(color);bool custom=face.replaced.count(name);auto partwarp=[&](V p){return custom?shape.warp(body.warp(p,name)):warp(p,name);};
   auto&ps=m.o.at("primitives").a;ck(ps.size()==1,"Expected single primitive");auto&pr=ps[0];auto&at=pr.req("attributes");int pi=at.req("POSITION").integer(),ni=at.req("NORMAL").integer(),oldmat=pr.req("material").integer();auto pos=g.ac(pi,5126,3),normal=g.ac(ni,5126,3);auto jo=g.ac(at.req("JOINTS_0").integer(),5123,4),we=g.ac(at.req("WEIGHTS_0").integer(),5126,4);ck(pos.count==normal.count&&pos.count==jo.count&&pos.count==we.count,"Vertex count mismatch");auto ind=g.ac(pr.req("indices").integer(),5125,1);ck(ind.count%3==0,"Triangle index count");
   auto k=make_tuple(oldmat,color[0],color[1],color[2]);auto it=materials.find(k);if(it==materials.end()){
    Json mat=origm.at(oldmat);auto&pm=mat.o.at("pbrMetallicRoughness");Json ca=arr();for(int c:color)ca.a.emplace_back(linear(c/255.));ca.a.emplace_back(1.);pm.o["baseColorFactor"]=move(ca);int idx=newm.a.size();newm.a.push_back(move(mat));it=materials.emplace(k,idx).first;}
   pr.o["material"]=Json(double(it->second));
   vector<Access> morph;for(auto&t:pr.get("targets").tag==Json::ARR?pr.req("targets").array():vector<Json>{}){ck(t.o.size()==1&&t.has("POSITION"),"Unsupported morph target");auto a=g.ac(t.req("POSITION").integer(),5126,3);ck(a.count==pos.count,"Morph count");morph.push_back(a);}r.morphs+=morph.size();
   string matname="M"+to_string(mi);ob+="o "+name+"\nusemtl "+matname+"\ns 1\n";mt+="newmtl "+matname+"\nKd ";for(int c=0;c<3;c++){if(c)mt+=' ';append_f(mt,color[c]/255.);}mt+="\nKa 0.15 0.15 0.15\nKs 0.04 0.04 0.04\nNs 24\n\n";
   V lo{1e20,1e20,1e20},hi{-1e20,-1e20,-1e20};vector<V> pv(pos.count);vector<V> nv(pos.count);
   vector<V> ml(morph.size(),{1e20,1e20,1e20}),mh(morph.size(),{-1e20,-1e20,-1e20});
   for(size_t q=0;q<pos.count;q++){V p=g.p(pos,q),n=g.p(normal,q),z=partwarp(p),fq=custom?p:face.warp(p),fn=custom?n:face.normal(p,n),nn=shape.normal(body.warp(fq,name),body.normal(fq,fn,name));pv[q]=z;nv[q]=nn;for(size_t a=0;a<morph.size();a++){V delta=sub(partwarp(add(p,g.p(morph[a],q))),z);g.pset(morph[a],q,delta);for(int c=0;c<3;c++){ml[a][c]=min(ml[a][c],delta[c]);mh[a][c]=max(mh[a][c],delta[c]);}}
    g.pset(pos,q,z);g.pset(normal,q,nn);for(int c=0;c<3;c++){lo[c]=min(lo[c],z[c]);hi[c]=max(hi[c],z[c]);gmin[c]=min(gmin[c],z[c]);gmax[c]=max(gmax[c],z[c]);}double l=norm(nn);r.min_normal=min(r.min_normal,l);r.max_normal=max(r.max_normal,l);
    double sum=0;for(int c=0;c<4;c++){ck(g.iv(jo,q,c)<r.joints,"Invalid joint index");double w=g.f(we,q,c);ck(w>=0&&w<=1,"Bad weight");sum+=w;}ck(abs(sum-1)<1e-4,"Weights do not sum to one");xyz(ob,"v ",to_obj(z));}
   for(auto n:nv)xyz(ob,"vn ",to_obj(n));
   actualCenters[name]=mul(add(lo,hi),.5);g.bbox(pi,lo,hi);for(size_t a=0;a<morph.size();a++)g.bbox(pr.req("targets").a[a].req("POSITION").integer(),ml[a],mh[a]);
   for(size_t q=0;q<ind.count;q+=3){uint32_t a=g.iv(ind,q),b=g.iv(ind,q+1),c=g.iv(ind,q+2);ck(a<pos.count&&b<pos.count&&c<pos.count,"Index outside mesh");if(norm(cross(sub(pv[b],pv[a]),sub(pv[c],pv[a])))<1e-12)r.degenerate++;ob+="f ";for(uint32_t x:{a,b,c}){append_int(ob,offset+x);ob+="//";append_int(ob,offset+x);ob+=' ';}ob.back()='\n';}
   offset+=pos.count;r.vertices+=pos.count;r.triangles+=ind.count/3;
  }
  j.o["materials"]=move(newm);j.o["asset"].o["generator"]=Json("SquareEyes C++ Engine V2.1 / ReconForge");
  r.height=gmax[1]-gmin[1];ck(r.height>.5&&r.height<3&&r.bind_error<1e-5&&r.vertices>10000&&r.triangles>10000&&r.morphs>=5,"Geometry QC failed");
  // Retarget the native part metadata and the GLB skeletal bind to the same spatial field.
  auto&params=rig.o.at("parameters");params.o["id"]=r.id;if(profile.has("age"))params.o["age"]=profile.req("age");if(profile.has("body_build"))params.o["body_build"]=profile.req("body_build");if(face.enabled)params.o["style"]="Noxat_Yuz";params.o["height"]=Json(r.height);params.o["head"]=Json(oldp.req("head").number()*shape.head_height);params.o["width"]=Json(oldp.req("width").number()*shape.body_width);
  for(auto p:{"top","pants","hair_color","skin"})if(profile.has(p))params.o[p]=profile.req(p);
  for(auto&n:rig.o.at("joints").a)n.o["position_z_up"]=jv(to_obj(warp(to_glb(vec(n.req("position_z_up"))),n.req("name").str())));
  for(auto&p:rig.o.at("parts").a){auto name=p.req("part").str();p.o["mean_position"]=jv(to_obj(actualCenters.at(name)));}
  rig.o["reconstruction"]=profile;auto&cam=scene.o.at("camera");V eye=vec(cam.req("eye")),at0=vec(cam.req("target")),at=to_obj(shape.warp(to_glb(at0)));cam.o["target"]=jv(at);cam.o["eye"]=jv(add(at,mul(sub(eye,at0),shape.height)));scene.o["mesh_file"]="character.obj";
  {ofstream f(temp/"character.obj",ios::binary);f.write(ob.data(),ob.size());ck(bool(f),"OBJ write");}{ofstream f(temp/"character.mtl");f<<mt;ck(bool(f),"MTL write");}
  g.write(temp/"character.glb");save(temp/"rig.json",rig);save(temp/"scene.json",scene);save(temp/"profile.json",profile);fs::rename(temp,target);
 }catch(...){error_code e;fs::remove_all(temp,e);throw;}r.seconds=elapsed(t);return r;
}
vector<RGB> tops={{78,115,117},{118,134,102},{151,93,81},{91,112,161},{160,129,82},{102,88,120},{180,170,147},{119,134,150},{79,91,103},{167,114,129},{103,147,130},{108,101,164},{188,136,84},{78,111,145},{135,149,157},{133,87,62}};
vector<RGB> pants={{67,71,77},{105,88,73},{59,82,99},{83,89,102},{114,104,88},{91,72,74},{116,125,125},{76,78,87}};
vector<RGB> hairs={{46,35,31},{73,49,36},{97,66,43},{124,86,48},{52,48,47},{117,103,91},{151,138,119}};
vector<RGB> skins={{236,184,147},{210,155,116},{181,126,90},{244,203,171},{145,96,68},{224,167,128},{194,141,102},{231,191,154}};
string sval(vector<string>&a,string key,string def=""){auto i=find(a.begin(),a.end(),key);if(i==a.end())return def;ck(i+1!=a.end(),"Missing "+key);string r=*(i+1);a.erase(i,i+2);return r;}
vector<Json> profiles(const fs::path&base,int count,uint64_t seed){vector<string> names;for(auto&d:fs::directory_iterator(base))if(d.is_directory()&&fs::is_regular_file(d.path()/"character.glb"))names.push_back(d.path().filename());sort(names.begin(),names.end());ck(!names.empty(),"No base templates");mt19937_64 rng(seed);auto rnd=[&](double a,double b){return uniform_real_distribution<double>(a,b)(rng);};vector<Json> out;for(int i=0;i<count;i++){string n=names[i%names.size()];auto j=obj();char id[20];snprintf(id,sizeof id,"SE%03d_",i+1);j.o["id"]=string(id)+n.substr(n.find('_')+1);j.o["base"]=n;Shape s;s.height=rnd(.93,1.07);s.body_width=rnd(.87,1.13);s.body_depth=rnd(.91,1.10);s.head_width=rnd(.91,1.09);s.head_depth=rnd(.92,1.08);s.head_height=rnd(.93,1.07);j.o["shape"]=shape_json(s);j.o["top"]=jr(tops[(i*7+i/16)%tops.size()]);j.o["pants"]=jr(pants[(i*3+i/16)%pants.size()]);j.o["hair_color"]=jr(hairs[(i*5+i/16)%hairs.size()]);if(n.find("grand")!=string::npos)j.o["hair_color"]=jr(RGB{150+int(rng()%45),145+int(rng()%40),137+int(rng()%35)});j.o["skin"]=jr(skins[(i*3+i/16)%skins.size()]);out.push_back(move(j));}return out;}
#include "pea_profiles.hpp"
int generate(vector<string>a){
 fs::path base=sval(a,"--models","models"),out=sval(a,"--out","reconstructed");int count=stoi(sval(a,"--count","100")),workers=stoi(sval(a,"--workers","6"));uint64_t seed=stoull(sval(a,"--seed","20261216"));string pf=sval(a,"--profiles","");string style=sval(a,"--style","square_eyes");ck(style=="square_eyes"||style=="pea_face","Unknown style");ck(a.empty()&&count>=1&&count<=1000&&workers>=1&&workers<=32,"Invalid generate options");
 auto start=Clock::now();vector<Json> p=pf.empty()?(style=="pea_face"?pea_profiles(base,count,seed):profiles(base,count,seed)):load_json(pf).array();ck(!p.empty()&&p.size()<=1000,"Invalid profile set");set<string> ids;for(auto&x:p){auto id=x.req("id").str();ck(valid_id(id)&&valid_id(x.req("base").str())&&ids.insert(id).second,"Invalid duplicate ID");}
 fs::create_directories(out);ck(fs::is_empty(out),"Output directory must be empty; choose new output");Json pr=arr();pr.a=p;save(out/"profiles.json",pr);vector<Result> rs(p.size());atomic<size_t> next{0},done{0};mutex m;vector<thread> pool;
 for(int k=0;k<min(workers,int(p.size()));k++)pool.emplace_back([&]{while(true){size_t i=next++;if(i>=p.size())break;try{rs[i]=generate_one(base,out,p[i]);}catch(const exception&e){rs[i].id=p[i].req("id").str();rs[i].base=p[i].req("base").str();rs[i].error=e.what();}size_t c=++done;if(c%10==0||c==p.size()){lock_guard<mutex>l(m);cerr<<"ReconForge "<<c<<"/"<<p.size()<<" "<<elapsed(start)<<" s\n";}}});for(auto&t:pool)t.join();
 Json result=obj(),rows=arr();int pass=0;size_t vertices=0,tris=0;for(auto&r:rs){Json row=obj();row.o={{"id",r.id},{"base",r.base},{"error",r.error},{"vertices",double(r.vertices)},{"triangles",double(r.triangles)},{"joints",double(r.joints)},{"morph_targets",double(r.morphs)},{"degenerate_triangles",double(r.degenerate)},{"rest_bind_error",r.bind_error},{"min_normal",r.min_normal},{"max_normal",r.max_normal},{"height_m",r.height},{"seconds",r.seconds}};if(r.error.empty()){pass++;vertices+=r.vertices;tris+=r.triangles;}else cerr<<r.id<<": "<<r.error<<"\n";rows.a.push_back(move(row));}result.o={{"engine","SquareEyes C++ Engine V2.1 / ReconForge"},{"mode","parametric template reconstruction"},{"requested",double(p.size())},{"passed",double(pass)},{"workers",double(workers)},{"vertices",double(vertices)},{"triangles",double(tris)},{"generation_seconds",elapsed(start)},{"models",move(rows)}};save(out/"report.json",result);cerr<<"READY "<<pass<<"/"<<p.size()<<" in "<<elapsed(start)<<" s\n";return pass==int(p.size())?0:1;
}
#include "recon_fit.hpp"
#include "recon_verify.hpp"
int run(vector<string>a){if(a.empty()){cerr<<"reconstruct generate --models DIR --out DIR --count 100 --workers 6 [--profiles profiles.json]\nreconstruct fit observations.json PROFILE.json [--models DIR]\nreconstruct verify GENERATED_MODELS_DIR [--out QA.json]\nreconstruct selftest\n";return 0;}auto cmd=a[0];a.erase(a.begin());if(cmd=="verify")return verify(a);if(cmd=="generate")return generate(a);if(cmd=="fit")return fit_command(a);if(cmd=="selftest")return test_fit(a);throw runtime_error("Unknown reconstruction subcommand "+cmd);}
} // namespace se_recon
