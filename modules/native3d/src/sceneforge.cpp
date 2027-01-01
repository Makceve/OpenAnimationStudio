// SquareEyes SceneForge CPU – original C++ scene generator and Embree renderer.
#include <embree4/rtcore.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include <omp.h>
#include <zlib.h>
#include "scene_json.hpp"
using namespace std; namespace fs=std::filesystem;
using Clock=chrono::steady_clock;
constexpr float PI=3.14159265358979323846f;
float sec(Clock::time_point t){return chrono::duration<float>(Clock::now()-t).count();}
float sat(float x){return clamp(x,0.f,1.f);}
struct V{float x=0,y=0,z=0; float& operator[](int i){return i==0?x:i==1?y:z;} float operator[](int i)const{return i==0?x:i==1?y:z;}};
V operator+(V a,V b){return {a.x+b.x,a.y+b.y,a.z+b.z};} V operator-(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};} V operator-(V a){return {-a.x,-a.y,-a.z};}
V operator*(V a,float b){return {a.x*b,a.y*b,a.z*b};} V operator*(float b,V a){return a*b;} V operator*(V a,V b){return {a.x*b.x,a.y*b.y,a.z*b.z};} V operator/(V a,float b){return a*(1.f/b);} V& operator+=(V&a,V b){a=a+b;return a;}
float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;} V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
float len(V a){return sqrtf(dot(a,a));} V norm(V a){float l=len(a);return l>1e-12f?a/l:V{0,0,1};} V lerp(V a,V b,float t){return a*(1-t)+b*t;}
V cmax(V a,V b){return {max(a.x,b.x),max(a.y,b.y),max(a.z,b.z)};} V cmin(V a,V b){return {min(a.x,b.x),min(a.y,b.y),min(a.z,b.z)};}
float lum(V c){return dot(c,{.2126f,.7152f,.0722f});}
float linear(float c){c=sat(c);return c<=.04045f?c/12.92f:powf((c+.055f)/1.055f,2.4f);}
float srgb(float c){c=sat(c);return c<=.0031308f?12.92f*c:1.055f*powf(c,1/2.4f)-.055f;}
V rgb(int r,int g,int b){return {linear(r/255.f),linear(g/255.f),linear(b/255.f)};}
V lin(V c){return {linear(c.x),linear(c.y),linear(c.z)};}
struct RNG{uint32_t s; explicit RNG(uint32_t x):s(x?x:1234567){} uint32_t next(){s^=s<<13;s^=s>>17;s^=s<<5;return s;} float f(){return (next()>>8)*(1.f/16777216.f);} float range(float a,float b){return a+(b-a)*f();}};
uint32_t hash32(uint32_t x){x^=x>>16;x*=0x7feb352dU;x^=x>>15;x*=0x846ca68bU;x^=x>>16;return x;}
struct Q{float w,x,y,z;static Q yaw(float r){return {cosf(r*.5f),0,0,sinf(r*.5f)};}V rotate(V v)const{V q{x,y,z};return v+cross(q,cross(q,v)+v*w)*2;}};
struct Material{string name;V c;float rough=.7f,metal=0;int pattern=0;float emission=0;float skin=0;};
struct Vertex{V p,n;};
struct Tri{uint32_t a,b,c,m;};
enum RigPart:uint8_t{BODY=0,MOUTH=1,BROW=2,HEAD=3,HAIR=4,STRING=5,ARM_L=6,ARM_R=7};
struct Mesh{string name;vector<Vertex> v;vector<Tri> t;vector<uint8_t> rig;V origin{};float yaw=0,height=1;};
RigPart rigPart(const string&g){
 if(g=="mouth")return MOUTH;
 if(g.find("brow_")==0)return BROW;
 if(g.find("long_back_hair")==0||g.find("long_shoulder_lock")==0||g.find("side_lock")==0)return HAIR;
 if(g.find("drawstring")==0)return STRING;
 if(g=="head"||g=="nose"||g.find("eye_")==0||g.find("pupil_")==0||g.find("lid_")==0||g.find("ear")==0||g.find("hair_scalp")==0||g.find("swept_lock")==0)return HEAD;
 if(g.find("sleeve_")==0||g.find("cuff_")==0||g.find("palm_")==0||g.find("finger_")==0||g.find("thumb_")==0)return g.find("_L")!=string::npos?ARM_L:ARM_R;
 return BODY;
}
struct Light{V p,u,v,c;float power;};
struct Cam{V eye,at;float fov=43;};
struct Scene{
 vector<Material> mats;vector<Mesh> objects;vector<Light> lights;Cam camera;V sky{.36f,.43f,.55f};uint64_t tris=0;float fog=0,skinStrength=0;
 uint32_t mat(string n,V c,float r=.7,float m=0,int p=0,float e=0){mats.push_back({move(n),c,r,m,p,e});return mats.size()-1;}
 void add(Mesh m){tris+=m.t.size();objects.push_back(move(m));}
};
void quad(Mesh&m,uint32_t a,uint32_t b,uint32_t c,uint32_t d,uint32_t id){m.t.push_back({a,b,c,id});m.t.push_back({a,c,d,id});}
void xform(Mesh&m,V p,Q q){for(auto&v:m.v){v.p=q.rotate(v.p)+p;v.n=q.rotate(v.n);}}
Mesh rounded(string name,V size,float radius,uint32_t id,int seg=8){
 Mesh m; m.name=move(name);V half=size*.5f;radius=min(radius,min(half.x,min(half.y,half.z))*.99f);V inner=half-V{radius,radius,radius};
 // Surface of a Minkowski sum of a box and sphere, sampled densely around the bevel.
 for(int axis=0;axis<3;axis++)for(int sign:{-1,1}){
  int u=(axis+1)%3,v=(axis+2)%3;uint32_t base=m.v.size();
  vector<float> us,vs;auto coords=[&](int d,vector<float>&out){for(int i=0;i<=seg;i++)out.push_back(-half[d]+radius*i/seg);if(inner[d]>1e-6f)out.push_back(inner[d]);for(int i=1;i<=seg;i++)out.push_back(inner[d]+radius*i/seg);};
  coords(u,us);coords(v,vs);int nu=us.size(),nv=vs.size();
  for(float y:vs)for(float x:us){V p{};p[axis]=sign*half[axis];p[u]=x;p[v]=y;V b{clamp(p.x,-inner.x,inner.x),clamp(p.y,-inner.y,inner.y),clamp(p.z,-inner.z,inner.z)};V n=norm(p-b);m.v.push_back({b+n*radius,n});}
  for(int j=0;j<nv-1;j++)for(int i=0;i<nu-1;i++){uint32_t a=base+j*nu+i;if(sign>0)quad(m,a,a+1,a+nu+1,a+nu,id);else quad(m,a,a+nu,a+nu+1,a+1,id);}
 }
 return m;
}
void box(Scene&s,string name,V p,V size,float r,uint32_t id,float yaw=0,int seg=4){auto m=rounded(move(name),size,r,id,seg);xform(m,p,Q::yaw(yaw));s.add(move(m));}
Mesh ellipsoid(string name,V radii,uint32_t id,int nu=28,int nv=16){
 Mesh m;m.name=move(name);for(int j=0;j<=nv;j++){float t=PI*j/nv;for(int i=0;i<=nu;i++){float a=2*PI*i/nu;V n{sin(t)*cos(a),sin(t)*sin(a),cos(t)};m.v.push_back({n*radii,norm({n.x/radii.x,n.y/radii.y,n.z/radii.z})});}}
 for(int j=0;j<nv;j++)for(int i=0;i<nu;i++){uint32_t a=j*(nu+1)+i,b=a+nu+1;if(j>0)m.t.push_back({a,b,a+1,id});if(j<nv-1)m.t.push_back({a+1,b,b+1,id});}return m;
}
void sphere(Scene&s,string name,V p,V radii,uint32_t id,int nu=28,int nv=16,float yaw=0){auto m=ellipsoid(move(name),radii,id,nu,nv);xform(m,p,Q::yaw(yaw));s.add(move(m));}
Mesh tube(string name,V a,V b,float r0,float r1,uint32_t id,int steps=24){
 Mesh m;m.name=move(name);V z=norm(b-a),u=norm(cross(z,abs(z.z)>.9?V{0,1,0}:V{0,0,1})),v=cross(z,u);float h=len(b-a);
 for(int j=0;j<2;j++)for(int i=0;i<steps;i++){float t=2*PI*i/steps;V n=u*cos(t)+v*sin(t);m.v.push_back({(j?b:a)+n*(j?r1:r0),norm(n*h+z*(r0-r1))});}
 for(int i=0;i<steps;i++){uint32_t j=(i+1)%steps;quad(m,i,j,j+steps,i+steps,id);}
 for(int cap=0;cap<2;cap++){uint32_t base=m.v.size();V nn=cap?z:-z; m.v.push_back({cap?b:a,nn});for(int i=0;i<steps;i++)m.v.push_back({m.v[i+cap*steps].p,nn});for(int i=0;i<steps;i++){uint32_t j=(i+1)%steps;if(cap)m.t.push_back({base,base+1+(uint32_t)i,base+1+j,id});else m.t.push_back({base,base+1+j,base+1+(uint32_t)i,id});}}
 return m;
}
void rod(Scene&s,string n,V a,V b,float r0,float r1,uint32_t id,int steps=24){s.add(tube(move(n),a,b,r0,r1,id,steps));}
void plane(Scene&s,string n,V a,V b,V c,V d,uint32_t mt){Mesh m;m.name=move(n);V nn=norm(cross(b-a,c-a));m.v={{a,nn},{b,nn},{c,nn},{d,nn}};quad(m,0,1,2,3,mt);s.add(move(m));}
void character(Scene&s,const fs::path&dir,V pos,float height,float yaw){
 if(dir.empty())return;
 map<string,uint32_t> mat;ifstream mf(dir/"character.mtl");if(!mf)throw runtime_error("Missing character.mtl: "+dir.string());
 string line,key,name;while(getline(mf,line)){istringstream q(line);q>>key;if(key=="newmtl")q>>name;else if(key=="Kd"){V c;q>>c.x>>c.y>>c.z;mat[name]=s.mat("character_"+to_string(s.mats.size()),lin(c),.65f);}}
 ifstream f(dir/"character.obj");if(!f)throw runtime_error("Missing character.obj: "+dir.string());
 vector<V> p,n; Mesh m;m.name=dir.filename().string();vector<array<int,3>> inds;vector<uint32_t> ids;uint32_t mt=0; V lo{1e20f,1e20f,1e20f},hi=-lo;
 string group; map<pair<uint32_t,string>,uint32_t> variants;
 while(getline(f,line)){istringstream q(line);q>>key;if(key=="v"){V a;q>>a.x>>a.y>>a.z;p.push_back(a);lo=cmin(lo,a);hi=cmax(hi,a);}else if(key=="vn"){V a;q>>a.x>>a.y>>a.z;n.push_back(norm(a));}else if(key=="o"||key=="g")q>>group;else if(key=="usemtl"){
 q>>name;mt=mat.at(name);string type=(group.find("eye_white")!=string::npos||group.find("pupil")!=string::npos)?"eye":(group.find("hair")!=string::npos||group.find("lock")!=string::npos||group.find("brow")!=string::npos)?"hair":(group=="head"||group=="neck"||group=="nose"||group.find("ear")==0||group.find("palm")==0||group.find("finger")==0||group.find("thumb")==0)?"skin":"matte";
 auto k=make_pair(mt,type);if(!variants.count(k)){auto x=s.mats[mt];x.rough=type=="eye"?.24f:type=="hair"?.52f:.71f;variants[k]=s.mat(x.name+"_"+type,x.c,x.rough,0);if(type=="skin")s.mats[variants[k]].skin=1;}mt=variants[k];
 }else if(key=="f"){vector<array<int,2>> corners;string a;while(q>>a){if(a[0]=='#')break;size_t slash=a.find('/'),last=a.rfind('/');int i=stoi(a.substr(0,slash)),j=-1;if(last!=string::npos&&last+1<a.size()&&last!=slash)j=stoi(a.substr(last+1));i=i<0?(int)p.size()+i:i-1;j=j<0?-1:j-1;if(i<0||i>=int(p.size()))throw runtime_error("bad OBJ index");corners.push_back({i,j});}
 for(size_t j=1;j+1<corners.size();j++){auto a=corners[0],b=corners[j],c=corners[j+1];V nn=norm(cross(p[b[0]]-p[a[0]],p[c[0]]-p[a[0]]));uint32_t base=m.v.size();for(auto k:{a,b,c}){m.v.push_back({p[k[0]],k[1]>=0&&k[1]<int(n.size())?n[k[1]]:nn});m.rig.push_back(rigPart(group));}m.t.push_back({base,base+1,base+2,mt});}
 }}
 if(m.t.empty()||hi.z-lo.z<.001f)throw runtime_error("Empty character");
 m.origin=pos;m.yaw=yaw;m.height=height;float sc=height/(hi.z-lo.z);V center{(lo.x+hi.x)*.5f,(lo.y+hi.y)*.5f,lo.z};auto q=Q::yaw(yaw);for(auto&v:m.v){v.p=q.rotate((v.p-center)*sc)+pos;v.n=q.rotate(v.n);}s.add(move(m));
}
void plant(Scene&s,V p,float scale,uint32_t pot,uint32_t soil,uint32_t leaf,uint32_t leaf2,RNG&r){
 rod(s,"ceramic_planter",p,p+V{0,0,.38f*scale},.20f*scale,.29f*scale,pot,32);
 rod(s,"soil",p+V{0,0,.382f*scale},p+V{0,0,.394f*scale},.26f*scale,.26f*scale,soil,24);
 for(int i=0;i<13;i++){float a=i*2.39996f+r.range(-.2,.2),h=r.range(.65,1.30)*scale,rad=r.range(.20,.52)*scale;V d{cos(a),sin(a),0},end=p+d*rad+V{0,0,h};rod(s,"plant_stem",p+V{0,0,.36f*scale},end,.016f*scale,.007f*scale,leaf,8);auto m=ellipsoid("leaf",{.10f*scale,.23f*scale,.055f*scale},i%2?leaf:leaf2,14,8);xform(m,end,Q::yaw(a-PI/2));s.add(move(m));}
}
Scene lounge(const fs::path&a,const fs::path&b,unsigned seed){Scene s;RNG r(seed);
 auto wall=s.mat("warm_plaster",rgb(218,207,188),.92,0,3),darkwall=s.mat("sage_wall",rgb(103,134,125),.91,0,3),wood=s.mat("walnut",rgb(126,84,53),.57,0,1),lightwood=s.mat("oak",rgb(182,135,82),.62,0,1),floor=s.mat("base_floor",rgb(87,69,51),.85),cream=s.mat("cream_fabric",rgb(219,202,169),.93,0,2),teal=s.mat("sofa_teal",rgb(58,111,111),.88,0,2),orange=s.mat("terracotta",rgb(210,113,75),.85,0,2),rug=s.mat("rug",rgb(160,177,165),.96,0,2),black=s.mat("iron",rgb(49,50,46),.42,.62),brass=s.mat("brass",rgb(190,143,64),.29,.65),white=s.mat("ceramic",rgb(238,226,198),.38),soil=s.mat("soil",rgb(77,53,36),1),leaf=s.mat("foliage",rgb(57,112,74),.75),leaf2=s.mat("foliage_light",rgb(111,153,84),.82),sky=s.mat("view_sky",rgb(155,200,215),.8,0,0,1.3),hill=s.mat("view_hills",rgb(99,155,139),1,0,0,.5);
 box(s,"foundation",{0,0,-.13},{12,12,.24},.02,floor);
 for(int yy=0;yy<29;yy++)for(int x=0;x<6;x++){float offset=(yy%2)*.75f;auto mt=s.mat("oak_plank_"+to_string(yy*4+x),rgb(171+r.next()%23,124+r.next()%18,78+r.next()%17),.65,0,1);box(s,"oak_plank",{-5.08f+x*2.04f+offset,-7.82f+yy*.4f,-.023f},{2.028f,.392f,.052f},.006f,mt,0,1);}
 // Back wall contains a real window aperture; front and right remain open.
 box(s,"left_wall",{-4.15,-1,2.2},{.22,11,4.4},.035,darkwall);
 box(s,"back_wall_left",{-2.79,3.35,2.2},{2.7,.25,4.4},.035,wall);
 box(s,"back_wall_right",{4.78,3.35,2.2},{4.74,.25,4.4},.035,wall);
 box(s,"window_sill_wall",{.48,3.35,.44},{3.92,.25,.88},.025,wall);
 box(s,"window_top_wall",{.48,3.35,3.66},{3.92,.25,1.48},.025,wall);
 box(s,"window_view",{.48,4.1,1.94},{4.6,.06,3.0},.025,sky);
 sphere(s,"distant_hills",{-1.1,3.99,.9},{2.0,.09,1.1},hill,40,18);sphere(s,"distant_hills",{1.8,3.99,.8},{2.0,.09,.85},hill,40,18);
 for(float x:{-1.48f,.48f,2.44f})box(s,"window_mullion",{x,3.19,1.9},{.10,.10,2.16},.012,lightwood);
 for(float z:{.88f,1.91f,2.92f})box(s,"window_crossbar",{.48,3.19,z},{4.0,.10,.10},.012,lightwood);
 box(s,"window_sill",{.48,3.1,.86},{4.18,.47,.095},.025,lightwood);
 box(s,"baseboard_back",{1.4,3.15,.095},{11,.13,.17},.025,lightwood);box(s,"baseboard_left",{-4.00,0,.095},{.13,8,.17},.025,lightwood);
 // Sofa, cushions and legs.
 box(s,"sofa_base",{.45,2.08,.39},{3.65,.98,.43},.19,teal);
 box(s,"sofa_back",{.45,2.49,.91},{3.65,.34,1.05},.16,teal);
 for(float x:{-1.34f,2.24f}){box(s,"sofa_arm",{x,1.99,.77},{.36,1.0,.57},.145,teal);for(float y:{1.72f,2.42f})rod(s,"sofa_foot",{x*.96f,y,.04},{x*.96f,y,.25},.065,.08,wood);}
 for(int i=0;i<3;i++){float x=-.62f+i*1.07f;box(s,"seat_cushion",{x,1.96,.69},{1.035,.82,.22},.105,teal);box(s,"back_cushion",{x,2.24,1.05},{1.02,.29,.71},.14,teal);}
 box(s,"throw_pillow",{-1.12,1.99,1.03},{.51,.26,.51},.125,orange,-.13,8);
 box(s,"throw_pillow",{1.99,1.98,1.04},{.51,.25,.51},.12,cream,.15,8);
 box(s,"woven_rug",{.35,-.29,.022},{4.75,3.25,.045},.019,rug,0,4);
 for(int k=0;k<2;k++)for(int i=0;i<16;i++)rod(s,"rug_fringe",{-1.88f+i*.295f,k?1.33f:-1.91f,.035},{-1.88f+i*.295f,k?1.45f:-2.03f,.035},.012,.009,cream,6);
 // low table positioned at right, leaving foreground actors visible.
 box(s,"coffee_table_top",{1.91,-.53,.52},{1.37,.78,.12},.058,lightwood,.06,8);
 for(float x:{1.44f,2.38f})for(float y:{-.81f,-.25f})rod(s,"table_leg",{x,y,.045},{x,y,.48},.045,.055,black,12);
 rod(s,"cup",{1.65,-.56,.58},{1.65,-.56,.76},.075,.09,white,32);
 box(s,"book",{2.15,-.52,.61},{.41,.26,.055},.014,orange,.19);box(s,"book_pages",{2.15,-.52,.632},{.38,.24,.02},.008,cream,.19);
 // shelves and art wall
 box(s,"sideboard",{-3.28,2.32,.59},{1.28,.66,1.04},.07,wood);
 for(int i=0;i<3;i++){box(s,"drawer",{-3.28,1.96,.28f+i*.31f},{1.18,.055,.25},.022,lightwood);box(s,"drawer_handle",{-3.28,1.91,.28f+i*.31f},{.23,.04,.035},.016,brass);}
 box(s,"art_frame",{-2.78,3.15,2.59},{1.44,.12,1.16},.055,wood);
 box(s,"art_canvas",{-2.78,3.075,2.59},{1.30,.035,1.01},.015,cream);
 sphere(s,"art_sun",{-2.61,3.047,2.79},{.24,.022,.24},orange,32,12);
 sphere(s,"art_hill",{-2.96,3.035,2.40},{.43,.03,.22},leaf,32,12);
 plant(s,{-3.15,1.15,0},1.25,white,soil,leaf,leaf2,r);
 plant(s,{3.17,2.58,0},1.45,orange,soil,leaf,leaf2,r);
 rod(s,"lamp_pole",{3.17,1.36,.04},{3.17,1.36,2.15},.035,.026,brass);
 rod(s,"lamp_base",{3.17,1.36,.02},{3.17,1.36,.09},.24,.24,black);
 rod(s,"lamp_shade",{3.17,1.36,1.95},{3.17,1.36,2.28},.34,.20,cream,40);
 s.lights.push_back({{3.17,1.36,1.89},{.17,0,0},{0,.17,0},{1,.76,.49},10});
 character(s,a,{-.89,-.69,.055},1.88,.20f);character(s,b,{.24,-.36,.055},1.74,-.15f);
 s.camera={{2.05,-4.8,2.35},{-.25,.50,1.22},42};
 s.sky={.28,.33,.42};
 s.lights.push_back({{-2.6,-3.9,5.5},{1.30,.1,.1},{0,1.0,.1},{1,.83,.66},75});
 s.lights.push_back({{.55,2.9,2.9},{1.25,0,0},{0,.1,.60},{.61,.83,1},37});
 s.lights.push_back({{4.5,-1.5,3.1},{.4,0,.7},{0,.7,0},{.76,.89,1},23});
 return s;
}
Scene garden(const fs::path&a,const fs::path&b,unsigned seed){Scene s;RNG r(seed);
 auto turf=s.mat("grass",rgb(91,145,86),.95,0,3),dirt=s.mat("path",rgb(189,165,125),.93,0,3),stone=s.mat("warm_stone",rgb(205,185,158),.88,0,3),plaster=s.mat("cottage",rgb(226,189,139),.86,0,3),roof=s.mat("roof_clay",rgb(159,76,59),.75,0,1),wood=s.mat("wood",rgb(112,76,52),.76,0,1),glass=s.mat("blue_window",rgb(88,151,181),.23,.25),leaf=s.mat("green",rgb(58,117,72),.9),leaf2=s.mat("lime",rgb(107,155,70),.95),leaf3=s.mat("light_green",rgb(147,171,75),.93),iron=s.mat("metal",rgb(48,62,60),.43,.5),white=s.mat("flower_white",rgb(248,225,175),.82),pink=s.mat("flower_pink",rgb(224,107,104),.81);
 box(s,"ground",{0,3,-.21},{90,90,.4},.08,turf);
 for(int i=0;i<18;i++){float y=-5.f+i*.62f;float x=.35f*sinf(y*.48f);box(s,"stepping_stone",{x,y,.015},{1.87f,.59f,.10f},.047,i%3?stone:dirt,r.range(-.06,.06),3);}
 box(s,"cottage",{3.25,4.85,1.26},{3.35,2.6,2.5},.095,plaster);
 // gable geometry and tile-like strips
 Mesh g;g.name="gable_roof";V p1{1.29,3.27,2.43},p2{5.21,3.27,2.43},p3{3.25,3.27,3.52},p4{1.29,6.44,2.43},p5{5.21,6.44,2.43},p6{3.25,6.44,3.52};
 auto face=[&](V a,V b,V c,V d,bool triangular){uint32_t k=g.v.size();V n=norm(cross(b-a,c-a));g.v.push_back({a,n});g.v.push_back({b,n});g.v.push_back({c,n});if(triangular)g.t.push_back({k,k+1,k+2,roof});else{g.v.push_back({d,n});quad(g,k,k+1,k+2,k+3,roof);}};
 face(p1,p2,p3,p3,true);face(p5,p4,p6,p6,true);face(p1,p3,p6,p4,false);face(p3,p2,p5,p6,false);s.add(move(g));
 for(int i=0;i<12;i++){float t=(i+.1f)/12;float z=2.43f+1.09f*t;float x=1.29+1.96f*t;rod(s,"roof_tile_ridge",{x,3.27,z+.02f},{x,6.44,z+.02f},.035,.035,roof,8);x=5.21-1.96f*t;rod(s,"roof_tile_ridge",{x,3.27,z+.02f},{x,6.44,z+.02f},.035,.035,roof,8);}
 box(s,"door",{3.25,3.49,.85},{.88,.16,1.7},.065,wood);sphere(s,"door_knob",{3.58,3.36,.85},{.052,.05,.05},iron,16,10);
 for(float x:{2.18f,4.33f}){box(s,"window_frame",{x,3.48,1.45},{.76,.15,.83},.04,wood);box(s,"window_glass",{x,3.385,1.45},{.62,.035,.69},.02,glass);box(s,"window_bar",{x,3.35,1.45},{.045,.04,.7},.009,wood);box(s,"window_bar",{x,3.35,1.45},{.65,.04,.045},.009,wood);}
 auto tree=[&](V p,float sc){rod(s,"tree_trunk",p,p+V{0,0,1.95f*sc},.21f*sc,.10f*sc,wood,16);for(int j=0;j<10;j++){float a=j*2.3999f,rr=r.range(.3,.9)*sc,z=r.range(1.9,3.1)*sc;V pos=p+V{cos(a)*rr,sin(a)*rr,z};rod(s,"tree_branch",p+V{0,0,1.3f*sc},pos,.07f*sc,.025f*sc,wood,8);float d=r.range(.72,1.05)*sc;sphere(s,"canopy",pos,{d,d*.87f,d*.82f},j%3==0?leaf2:leaf,20,12);}};
 tree({-3.15,2.55,0},1.15);tree({5.5,2.2,0},.9);tree({-4.3,6.4,0},1.3);tree({6.2,6.8,0},1.2);
 for(int i=0;i<42;i++){float x=r.range(-7,7),y=r.range(-2,8);if(abs(x)<1.5||((x>1.3&&x<5.5)&&y>2.9&&y<6.8))continue;float f=r.range(.27,.62);sphere(s,"shrub",{x,y,f*.45f},{f,f*.8f,f*.65f},i%2?leaf2:leaf3,16,10);}
 for(int i=0;i<90;i++){float side=i%2?-1:1,y=r.range(-3.5,3.0),x=side*r.range(1.2,1.9)+.35f*sin(y*.48f);float h=r.range(.16,.36);rod(s,"flower_stem",{x,y,0},{x,y,h},.009,.005,leaf,6);sphere(s,"blossom",{x,y,h},{.055,.052,.04},i%3?white:pink,10,6);}
 // Distant terrain layers, garden fence and deterministic blade clusters.
 auto distant=s.mat("distant_blue_green",rgb(86,137,133),.99),distant2=s.mat("distant_moss",rgb(109,154,121),.98);
 for(int i=0;i<10;i++){float x=-25+i*5.7f;float h=r.range(2.8,5.8);sphere(s,"rolling_hills",{x,21+r.range(-2,5),h*.13f},{6.4,5.0,h},i%2?distant:distant2,28,15);}
 auto fence=s.mat("ivory_fence",rgb(223,216,185),.86,0,1);
 for(int i=0;i<19;i++){float x=-5.9f+i*.55f;box(s,"fence_picket",{x,7.45,.52},{.17,.10,1.04},.043,fence,0,3);}
 for(float z:{.31f,.77f})box(s,"fence_rail",{-1.0,7.51,z},{10.5,.13,.10},.022,fence,0,3);
 auto grass1=s.mat("fresh_grass",rgb(125,165,83),.94),grass2=s.mat("grass_shadow",rgb(65,117,64),.96);
 Mesh blades;blades.name="procedural_grass";
 for(int i=0;i<4400;i++){float x=r.range(-6.5,6.5),y=r.range(-3.8,8);if(abs(x-.35f*sinf(y*.48f))<1.05f||(x>1.5f&&x<5.0f&&y>3.4f&&y<6.1f))continue;
 for(int j=0;j<3;j++){float an=r.range(0,6.28318f),hh=r.range(.065f,.19f),w=r.range(.009f,.023f);V b{x+r.range(-.07,.07),y+r.range(-.07,.07),.015},d{cosf(an),sinf(an),0},n=norm(cross(d,{0,0,1}));uint32_t k=blades.v.size();blades.v.push_back({b-d*w,n});blades.v.push_back({b+d*w,n});blades.v.push_back({b+d*r.range(.015,.07)+V{0,0,hh},norm(n+V{0,0,.4f})});blades.t.push_back({k,k+1,k+2,i%3?grass1:grass2});}}
 s.add(move(blades));
 for(float x:{2.18f,4.33f}){box(s,"flower_box",{x,3.23,1.015},{.83,.30,.19},.052,wood,0,6);for(int k=0;k<6;k++){V p{x-.30f+k*.12f,3.21f,1.16f+r.range(0,.06)};sphere(s,"window_foliage",p,{.10,.12,.12},leaf2,12,8);sphere(s,"window_bloom",p+V{0,-.04,.09},{.045,.045,.045},k%2?pink:white,12,8);}}
  // bench
 box(s,"bench_seat",{-2.45,.45,.49},{1.55,.52,.12},.045,wood,.12);
 box(s,"bench_back",{-2.45,.68,.85},{1.55,.12,.43},.04,wood,.12);
 for(float x:{-3.05f,-1.85f})for(float y:{.27f,.64f})rod(s,"bench_leg",{x,y,0},{x,y,.45},.04,.04,iron,12);
 character(s,a,{-.50,-.8,.065},1.85,.18);character(s,b,{.55,.02,.065},1.71,-.24);
 s.camera={{2.8,-5.8,2.65},{.0,.8,1.3},43};
 s.sky={.59,.76,1.03};s.fog=.014f;s.lights.push_back({{-6,-4,9},{1.0,0,0},{0,.9,0},{1,.83,.61},230});s.lights.push_back({{5,-4,5},{1.2,0,0},{0,1.2,0},{.65,.81,1},48});return s;
}

V jvec(const se::Json&j){auto&a=j.array();if(a.size()!=3)throw runtime_error("Expected vector of 3 numbers");V v{float(a[0].number()),float(a[1].number()),float(a[2].number())};if(!isfinite(v.x)||!isfinite(v.y)||!isfinite(v.z))throw runtime_error("Non-finite coordinate");return v;}
V jvec(const se::Json&j,string_view key,V def){return j.has(key)?jvec(j.req(key)):def;}
#include "mesh_bridge.hpp"
Scene layout(const fs::path&file){
 auto j=se::load_json(file);if(j.req("schema").str()!="sceneforge-1")throw runtime_error("Expected sceneforge-1 layout");Scene s;map<string,uint32_t> mat;
 for(auto&m:j.req("materials").array()){auto name=m.req("name").str();if(mat.count(name))throw runtime_error("Duplicate material");auto c=jvec(m.req("rgb"))/255.f;mat[name]=s.mat(name,lin(c),clamp(float(m.get("roughness").number(.7)),.03f,1.f),sat(m.get("metallic").number()),clamp(m.get("pattern").integer(),0,3),max(0.,m.get("emission").number()));}
 auto &cam=j.req("camera");s.camera={jvec(cam.req("eye")),jvec(cam.req("target")),float(cam.get("fov").number(43))};
 if(s.camera.fov<5||s.camera.fov>150||len(s.camera.at-s.camera.eye)<.001)throw runtime_error("Invalid camera");
 s.sky=jvec(j,"sky",{.36,.43,.55});s.fog=max(0.,j.get("fog").number(0));
 for(auto&l:j.req("lights").array())s.lights.push_back({jvec(l.req("position")),jvec(l,"u",{.5,0,0}),jvec(l,"v",{0,.5,0}),jvec(l,"color",{1,1,1}),float(l.req("power").number())});
 if(j.req("objects").array().size()>10000)throw runtime_error("Layout object limit");
 for(auto&o:j.req("objects").array()){string type=o.req("type").str(),name=o.get("name").str(type);V position=jvec(o,"position",{});float yaw=o.get("yaw_degrees").number()*PI/180.f;int repeat=o.get("repeat").integer(1);if(repeat<1||repeat>10000)throw runtime_error("Invalid repeat");V delta=jvec(o,"step",{});Mesh m;
 if(type=="character"){if(repeat>100)throw runtime_error("Character repeat limit");for(int i=0;i<repeat;i++)character(s,file.parent_path()/o.req("path").str(),position+delta*float(i),o.get("height").number(1.8),yaw);continue;}
 uint32_t id=mat.at(o.req("material").str());
 if(type=="mesh"){if(repeat!=1||len(position)>0||abs(yaw)>0)throw runtime_error("OAS mesh requires explicit matrix only");m=loadOasMesh(file,o,name,id);}
 else if(type=="rounded_box"){V sz=jvec(o.req("size"));if(min({sz.x,sz.y,sz.z})<=0)throw runtime_error("invalid size");float r=o.get("radius").number(.05);if(r<=0)throw runtime_error("radius must be positive");m=rounded(name,sz,r,id,clamp(o.get("segments").integer(4),1,32));}
 else if(type=="ellipsoid"){V sz=jvec(o.req("radii"));if(min({sz.x,sz.y,sz.z})<=0)throw runtime_error("invalid radii");int seg=clamp(o.get("segments").integer(28),8,128);m=ellipsoid(name,sz,id,seg,seg/2);}
 else if(type=="tube"){V end=jvec(o.req("end"));float r0=o.req("radius_bottom").number(),r1=o.req("radius_top").number();if(r0<=0||r1<=0||len(end)<.001)throw runtime_error("Invalid tube");m=tube(name,{0,0,0},end,r0,r1,id,clamp(o.get("segments").integer(24),6,128));}
 else throw runtime_error("Unsupported object type "+type);
 if(uint64_t(repeat)*m.t.size()+s.tris>5000000)throw runtime_error("Layout triangle budget exceeded");
 for(int i=0;i<repeat;i++){Mesh n=m;xform(n,position+delta*float(i),Q::yaw(yaw));s.add(move(n));}
 }
 if(s.objects.empty())throw runtime_error("Layout has no geometry");return s;
}

struct Hit{float t;V p,n,ng;uint32_t mt;bool valid=false;};
struct RayEngine{
 RTCDevice device=nullptr;RTCScene scene=nullptr;const Scene&s;vector<const Mesh*> mesh;
 RayEngine(const Scene&src,int threads,bool dynamic=false):s(src){
  string cfg="threads="+to_string(threads);device=rtcNewDevice(cfg.c_str());if(!device)throw runtime_error("Embree device creation failed");
  if(rtcGetDeviceProperty(device,RTC_DEVICE_PROPERTY_VERSION_MAJOR)!=4)throw runtime_error("Embree 4 required");
  scene=rtcNewScene(device);rtcSetSceneBuildQuality(scene,dynamic?RTC_BUILD_QUALITY_LOW:RTC_BUILD_QUALITY_MEDIUM);if(dynamic)rtcSetSceneFlags(scene,RTC_SCENE_FLAG_DYNAMIC);
  for(auto&m:s.objects){if(m.t.empty())continue;RTCGeometry g=rtcNewGeometry(device,RTC_GEOMETRY_TYPE_TRIANGLE);if(dynamic&&!m.rig.empty())rtcSetGeometryBuildQuality(g,RTC_BUILD_QUALITY_REFIT);
   auto* v=(V*)rtcSetNewGeometryBuffer(g,RTC_BUFFER_TYPE_VERTEX,0,RTC_FORMAT_FLOAT3,sizeof(V),m.v.size());
   auto* idx=(array<uint32_t,3>*)rtcSetNewGeometryBuffer(g,RTC_BUFFER_TYPE_INDEX,0,RTC_FORMAT_UINT3,12,m.t.size());
   if(!v||!idx)throw runtime_error("Embree geometry allocation failed");
   for(size_t i=0;i<m.v.size();i++)v[i]=m.v[i].p;for(size_t i=0;i<m.t.size();i++){auto&t=m.t[i];idx[i]={t.a,t.b,t.c};}
   rtcCommitGeometry(g);unsigned id=rtcAttachGeometry(scene,g);rtcReleaseGeometry(g);if(id>=mesh.size())mesh.resize(id+1);mesh[id]=&m;
  }
  rtcCommitScene(scene);if(rtcGetDeviceError(device)!=RTC_ERROR_NONE)throw runtime_error("Embree scene commit failed");
 }
 void refit(){for(unsigned id=0;id<mesh.size();id++){auto*m=mesh[id];if(!m||m->rig.empty())continue;auto g=rtcGetGeometry(scene,id);auto*v=(V*)rtcGetGeometryBufferData(g,RTC_BUFFER_TYPE_VERTEX,0);for(size_t k=0;k<m->v.size();k++)v[k]=m->v[k].p;rtcUpdateGeometryBuffer(g,RTC_BUFFER_TYPE_VERTEX,0);rtcCommitGeometry(g);}rtcCommitScene(scene);if(rtcGetDeviceError(device)!=RTC_ERROR_NONE)throw runtime_error("BVH refit failed");}
 ~RayEngine(){if(scene)rtcReleaseScene(scene);if(device)rtcReleaseDevice(device);}
 static RTCRay ray(V o,V d,float far){RTCRay r{};r.org_x=o.x;r.org_y=o.y;r.org_z=o.z;r.dir_x=d.x;r.dir_y=d.y;r.dir_z=d.z;r.tnear=.0007f;r.tfar=far;r.mask=0xffffffff;return r;}
 Hit hit(V o,V d,float far=1e5f)const{
 // Space for further instance IDs used by differently configured Embree 4 runtime builds.
 struct alignas(64) Padded{RTCRayHit rh;array<unsigned char,192> extra;};Padded q{};q.rh.ray=ray(o,d,far);q.rh.hit.geomID=RTC_INVALID_GEOMETRY_ID;
 rtcIntersect1(scene,&q.rh,nullptr);auto&h=q.rh.hit;if(h.geomID==RTC_INVALID_GEOMETRY_ID)return {};
 auto&m=*mesh.at(h.geomID);auto&t=m.t[h.primID];V ng=norm({h.Ng_x,h.Ng_y,h.Ng_z}),n=norm(m.v[t.a].n*(1-h.u-h.v)+m.v[t.b].n*h.u+m.v[t.c].n*h.v);
 if(dot(ng,d)>0)ng=-ng;if(dot(n,ng)<0)n=-n;if(dot(n,d)>0)n=ng;return {q.rh.ray.tfar,o+d*q.rh.ray.tfar,n,ng,t.m,true};
 }
 void hit8(V o,const V*d,Hit*out,int n)const{
  struct alignas(64) Packet{RTCRayHit8 rh;array<unsigned char,1536> padding;};Packet q{};
  alignas(32) int valid[8]={};for(int i=0;i<n;i++){valid[i]=-1;q.rh.ray.org_x[i]=o.x;q.rh.ray.org_y[i]=o.y;q.rh.ray.org_z[i]=o.z;q.rh.ray.dir_x[i]=d[i].x;q.rh.ray.dir_y[i]=d[i].y;q.rh.ray.dir_z[i]=d[i].z;q.rh.ray.tnear[i]=.0007f;q.rh.ray.tfar[i]=1e5f;q.rh.ray.mask[i]=0xffffffffu;q.rh.hit.geomID[i]=RTC_INVALID_GEOMETRY_ID;}
  rtcIntersect8(valid,scene,&q.rh,nullptr);auto&h=q.rh.hit;
  for(int i=0;i<n;i++){out[i]={};if(h.geomID[i]==RTC_INVALID_GEOMETRY_ID)continue;auto&m=*mesh[h.geomID[i]];auto&t=m.t[h.primID[i]];V ng=norm({h.Ng_x[i],h.Ng_y[i],h.Ng_z[i]});V nn=norm(m.v[t.a].n*(1-h.u[i]-h.v[i])+m.v[t.b].n*h.u[i]+m.v[t.c].n*h.v[i]);if(dot(ng,d[i])>0)ng=-ng;if(dot(nn,ng)<0)nn=-nn;if(dot(nn,d[i])>0)nn=ng;float dist=q.rh.ray.tfar[i];out[i]={dist,o+d[i]*dist,nn,ng,t.m,true};}
 }
 bool blocked(V o,V d,float maxdist)const{auto q=ray(o,d,maxdist);rtcOccluded1(scene,&q,nullptr);return q.tfar<0;}
};
float hashnoise(V p){int x=(int)floor(p.x*512),y=(int)floor(p.y*512),z=(int)floor(p.z*512);return (hash32(uint32_t(x)*73856093u ^ uint32_t(y)*19349663u ^ uint32_t(z)*83492791u)>>8)/16777216.f;}
V basecolor(const Material&m,V p){float f=1;if(m.pattern==1){f=.94f+.045f*sinf(p.y*84+2*sinf(p.x*5)+sinf(p.z*32))+.028f*sinf(p.x*27+p.y*175);}
 else if(m.pattern==2){f=.94f+.035f*sinf(p.x*220)*sinf((p.y+p.z)*220)+.035f*hashnoise(p);}
 else if(m.pattern==3){f=.99f+.018f*(hashnoise(p)-.5f)+.012f*sinf(p.x*9+p.y*18+p.z*12);}
 return m.c*f;}
V env(const Scene&s,V d){return s.sky*(.47f+.53f*sat(d.z*.5f+.5f));}
V cosineHemisphere(V n,RNG&r){float u=r.f(),phi=2*PI*r.f(),rr=sqrtf(u);V b=norm(cross(n,abs(n.z)>.95?V{0,1,0}:V{0,0,1}));return norm(b*(rr*cosf(phi))+cross(n,b)*(rr*sinf(phi))+n*sqrtf(1-u));}
V direct(const Scene&s,const RayEngine&e,const Hit&h,V view,V albedo,RNG&r,bool spec=true){
 auto&m=s.mats[h.mt]; V result=albedo*m.emission;
 for(auto&l:s.lights){V target=l.p+l.u*(r.f()*2-1)+l.v*(r.f()*2-1),delta=target-h.p;float d=len(delta);V ld=delta/d;float nl=max(0.f,dot(h.n,ld));if(nl<=0||dot(h.ng,ld)<=0)continue;
 if(e.blocked(h.p+h.ng*.0013f,ld,d-.003f))continue;
 V diffuse=albedo*((1-m.metal)/PI);
 if(s.skinStrength>0&&m.skin>0){float wrap=(nl+.35f)/1.35f;float mix=.18f*s.skinStrength*m.skin;diffuse=diffuse*(1-mix)+diffuse*V{1.12f,.94f,.84f}*(mix*wrap/max(.15f,nl));}
 V bs=diffuse;
 if(spec){V halfv=norm(ld+view);float nh=max(.0001f,dot(h.n,halfv)),nv=max(.001f,dot(h.n,view)),vh=sat(dot(view,halfv));float alpha=max(.045f,m.rough*m.rough),a2=alpha*alpha;float den=nh*nh*(a2-1)+1,D=a2/(PI*den*den);float k=(m.rough+1)*(m.rough+1)/8;float G=(nl/(nl*(1-k)+k))*(nv/(nv*(1-k)+k));V F0=lerp({.04f,.04f,.04f},albedo,m.metal);float f=1-vh,f2=f*f;V F=F0+(V{1,1,1}-F0)*(f2*f2*f);bs+=F*(D*G/max(.01f,4*nl*nv));}
 result+=bs*l.c*(l.power*nl/(d*d+1));
 }return result;
}
struct Pixel{V color,n,albedo;float depth=1e5f;float variance=0;int count=0;};
struct RenderOpts{int w=960,h=540,spp=8,minSpp=4,threads=8,denoise=2,grid=3,edgeSpp=4,refresh=8;bool gi=true,adaptive=true,cache=true,aa=false;float threshold=.035f,aperture=0;uint32_t seed=19;string mode="path";};
vector<Pixel> render(const Scene&s,const RayEngine&e,Cam c,const RenderOpts&o){
 int W=o.w,H=o.h;vector<Pixel> pixels(size_t(W)*H);V fw=norm(c.at-c.eye),right=norm(cross(fw,{0,0,1})),up=cross(right,fw);float sy=tanf(c.fov*PI/360),sx=sy*W/H;
 #pragma omp parallel for schedule(dynamic,4) num_threads(o.threads)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){int idx=y*W+x;RNG rng(hash32(o.seed^uint32_t(idx+1)));Pixel p;V sum{};float mean=0,m2=0;
 V guide=norm(fw+right*((2*(x+.5f)/W-1)*sx)+up*((1-2*(y+.5f)/H)*sy));auto gh=e.hit(c.eye,guide);if(gh.valid){p.n=gh.n;p.depth=gh.t;p.albedo=basecolor(s.mats[gh.mt],gh.p);}
 for(int k=0;k<o.spp;k++){
 V dir=norm(fw+right*((2*(x+rng.f())/W-1)*sx)+up*((1-2*(y+rng.f())/H)*sy));V origin=c.eye;if(o.aperture>0){float radius=o.aperture*sqrtf(rng.f()),theta=2*PI*rng.f();V focus=c.eye+dir*(len(c.at-c.eye)/max(.001f,dot(dir,fw)));origin=c.eye+right*(radius*cosf(theta))+up*(radius*sinf(theta));dir=norm(focus-origin);}auto h=e.hit(origin,dir);V col;
 if(!h.valid)col=env(s,dir);else{auto&m=s.mats[h.mt];V a=basecolor(m,h.p);col=direct(s,e,h,-dir,a,rng);V bn=cosineHemisphere(h.n,rng);if(dot(bn,h.ng)<0)bn=h.ng;
 if(o.gi){auto bounce=e.hit(h.p+h.ng*.0015f,bn,100);V inc;if(bounce.valid){auto ba=basecolor(s.mats[bounce.mt],bounce.p);inc=direct(s,e,bounce,-bn,ba,rng,false)+ba*.055f;}else inc=env(s,bn);col+=a*inc*(1-m.metal)*.9f;}
 else{bool occ=e.blocked(h.p+h.ng*.0015f,bn,.8f);col+=a*env(s,bn)*(occ?.13f:.55f);}
 }
 if(h.valid&&s.fog>0)col=lerp(col,env(s,dir),1-expf(-s.fog*h.t));col=cmin(col,{12,12,12});sum+=col;p.count=k+1;float v=lum(col),delta=v-mean;mean+=delta/p.count;m2+=delta*(v-mean);
 if(o.adaptive&&p.count>=o.minSpp&&p.count%4==0){float err=sqrtf(max(0.f,m2/(p.count-1))/p.count);if(err<o.threshold*(.25f+mean))break;}
 }
 p.color=sum/float(p.count);p.variance=p.count>1?m2/(p.count-1):0;pixels[idx]=p;}
 return pixels;
}
void denoise(vector<Pixel>&p,int W,int H,int passes,int threads){
 vector<V> curr(p.size()),next(p.size());for(size_t i=0;i<p.size();i++)curr[i]=p[i].color;
 for(int pass=0;pass<passes;pass++){int step=1<<pass;
 #pragma omp parallel for schedule(static) num_threads(threads)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){int i=y*W+x;const Pixel&a=p[i];V sum{};float wsum=0;float sigma=.10f+sqrtf(a.variance/max(1,a.count))*1.5f;
 for(int dy=-2;dy<=2;dy++)for(int dx=-2;dx<=2;dx++){int xx=x+dx*step,yy=y+dy*step;if(xx<0||xx>=W||yy<0||yy>=H)continue;int j=yy*W+xx;const Pixel&b=p[j];if((a.depth>1e4f)!=(b.depth>1e4f))continue;float normal=a.depth>1e4f?1:powf(max(0.f,dot(a.n,b.n)),32);float dep=expf(-abs(a.depth-b.depth)/(.035f+.018f*a.depth*step));V ad=a.albedo-b.albedo;float alb=expf(-dot(ad,ad)*35);float l=abs(lum(curr[i])-lum(curr[j]));float w=expf(-.35f*(dx*dx+dy*dy))*normal*dep*alb*expf(-l/(sigma+.02f));sum+=curr[j]*w;wsum+=w;}
 next[i]=wsum>1e-7f?sum/wsum:curr[i];}
 curr.swap(next);}
 for(size_t i=0;i<p.size();i++)p[i].color=curr[i];
}
#include "turbo.hpp"
#include "temporal.hpp"
#include "motion.hpp"
float tonemap(float x){x=max(0.f,x);return sat((x*(2.51f*x+.03f))/(x*(2.43f*x+.59f)+.14f));}
vector<uint8_t> image(const vector<Pixel>&p,int W,int H){vector<uint8_t>b(size_t(W)*H*3);for(size_t i=0;i<p.size();i++)for(int k=0;k<3;k++)b[3*i+k]=uint8_t(255*srgb(tonemap(p[i].color[k]))+.5f);return b;}
vector<uint8_t> imageFast(const vector<Pixel>&p,int threads){
 constexpr int N=262144;static const vector<uint8_t> lut=[](){vector<uint8_t>a(N+1);for(int i=0;i<=N;i++)a[i]=uint8_t(255*srgb(tonemap(12.f*i/N))+.5f);return a;}();
 vector<uint8_t>b(p.size()*3);
 #pragma omp parallel for schedule(static) num_threads(threads)
 for(size_t i=0;i<p.size();i++)for(int k=0;k<3;k++){int q=clamp(int(p[i].color[k]*(N/12.f)+.5f),0,N);b[3*i+k]=lut[q];}return b;
}
void be32(vector<uint8_t>&v,uint32_t n){for(int s:{24,16,8,0})v.push_back((n>>s)&255);}
void chunk(vector<uint8_t>&v,const char*tag,const vector<uint8_t>&d){be32(v,d.size());size_t start=v.size();v.insert(v.end(),tag,tag+4);v.insert(v.end(),d.begin(),d.end());be32(v,crc32(0,v.data()+start,4+d.size()));}
void png(const fs::path&f,const vector<uint8_t>&rgb,int w,int h){vector<uint8_t>raw((size_t(w)*3+1)*h);for(int y=0;y<h;y++)copy_n(rgb.data()+size_t(y)*w*3,w*3,raw.data()+size_t(y)*(w*3+1)+1);uLongf n=compressBound(raw.size());vector<uint8_t>z(n);if(compress2(z.data(),&n,raw.data(),raw.size(),2)!=Z_OK)throw runtime_error("PNG compression failed");z.resize(n);vector<uint8_t>out{137,80,78,71,13,10,26,10},header;be32(header,w);be32(header,h);header.insert(header.end(),{8,2,0,0,0});chunk(out,"IHDR",header);chunk(out,"IDAT",z);chunk(out,"IEND",{});ofstream os(f,ios::binary);os.write((char*)out.data(),out.size());if(!os)throw runtime_error("PNG output failed");}
void exportObj(const Scene&s,const fs::path&path){fs::create_directories(path);ofstream mtl(path/"scene.mtl"),obj(path/"scene.obj");mtl<<fixed<<setprecision(5);for(size_t i=0;i<s.mats.size();i++){auto&m=s.mats[i];mtl<<"newmtl m"<<i<<"\n# "<<m.name<<"\nKd "<<srgb(m.c.x)<<" "<<srgb(m.c.y)<<" "<<srgb(m.c.z)<<"\nNs "<<max(2.f,2/(m.rough*m.rough)-2)<<"\nPr "<<m.rough<<"\nPm "<<m.metal<<"\n\n";}obj<<"mtllib scene.mtl\n";obj<<fixed<<setprecision(6);uint64_t offset=1;for(size_t j=0;j<s.objects.size();j++){auto&o=s.objects[j];obj<<"o "<<o.name<<"_"<<j<<"\n";for(auto&v:o.v)obj<<"v "<<v.p.x<<" "<<v.p.y<<" "<<v.p.z<<"\n";for(auto&v:o.v)obj<<"vn "<<v.n.x<<" "<<v.n.y<<" "<<v.n.z<<"\n";uint32_t last=~0u;for(auto&t:o.t){if(t.m!=last){obj<<"usemtl m"<<t.m<<"\ns 1\n";last=t.m;}obj<<"f";for(auto k:{t.a,t.b,t.c})obj<<" "<<offset+k<<"//"<<offset+k;obj<<"\n";}offset+=o.v.size();}if(!obj||!mtl)throw runtime_error("Scene export failed");}
int main(int argc,char**argv){try{map<string,string> arg;for(int i=1;i<argc;i++){string k=argv[i];if(k=="--help"){cout<<"SceneForge --scene lounge|garden OR --layout FILE.json --character PATH [--character2 PATH] --out DIR --width 960 --height 540 --spp 8 --threads 8 --seed 19 --frames 1 --denoise 2 --gi 1 --adaptive 1 --export 1 --aperture 0 --shot medium|wide --geometry-only 0 --mode path|turbo|ultra|temporal --cache 1 --refresh 8 --aa 0 --motion FILE.csv --fps 60 --speaker-camera 0 --skin 0 --orbit 1 --grid 3 --edge-spp 4 --rgb-stream 0\n";return 0;}if(i+1>=argc||k.rfind("--",0)!=0)throw runtime_error("Invalid arguments; use --help");arg[k]=argv[++i];}
 auto get=[&](string k,string d){return arg.count(k)?arg[k]:d;};auto number=[&](string k,int d,int lo,int hi){int n=stoi(get(k,to_string(d)));if(n<lo||n>hi)throw runtime_error(k+" out of range");return n;};
 RenderOpts o;o.mode=get("--mode","path");if(o.mode!="path"&&o.mode!="turbo"&&o.mode!="ultra"&&o.mode!="temporal")throw runtime_error("Invalid mode");o.cache=number("--cache",1,0,1);o.aa=number("--aa",0,0,1);o.refresh=number("--refresh",8,1,64);o.grid=number("--grid",o.mode=="ultra"?5:3,2,8);o.edgeSpp=number("--edge-spp",o.mode=="ultra"?2:4,1,16);bool raw=number("--rgb-stream",0,0,1);if(raw)cout.rdbuf(cerr.rdbuf());o.w=number("--width",960,64,4096);o.h=number("--height",540,64,4096);o.spp=number("--spp",8,1,128);o.minSpp=min(o.spp,4);o.threads=number("--threads",min(8,omp_get_max_threads()),1,128);o.denoise=number("--denoise",2,0,4);o.gi=number("--gi",1,0,1);o.adaptive=number("--adaptive",1,0,1);o.seed=number("--seed",19,0,2147483647);o.aperture=stof(get("--aperture","0"));if(!isfinite(o.aperture)||o.aperture<0||o.aperture>.3f)throw runtime_error("Invalid aperture");if(o.mode!="path"&&o.aperture>0)throw runtime_error("Use --mode path for depth of field");int frames=number("--frames",1,1,1200);fs::path out=get("--out","output");fs::create_directories(out);string type=get("--scene","lounge");if(arg.count("--layout"))type="custom";if(type!="lounge"&&type!="garden"&&type!="custom")throw runtime_error("Unknown scene");
 auto start=Clock::now();auto s=type=="custom"?layout(get("--layout","")):type=="lounge"?lounge(get("--character",""),get("--character2",""),o.seed):garden(get("--character",""),get("--character2",""),o.seed);float generate=sec(start);
 int fps=number("--fps",60,1,240);bool orbit=number("--orbit",1,0,1),speakerCam=number("--speaker-camera",0,0,1);
 s.skinStrength=stof(get("--skin","0"));if(!isfinite(s.skinStrength)||s.skinStrength<0||s.skinStrength>1)throw runtime_error("skin must be in [0,1]");
 MotionSystem motion(s,get("--motion",""),frames,fps);if(speakerCam&&!motion.enabled())throw runtime_error("Speaker camera needs explicit motion track");
 auto t=Clock::now();float ex=0;if(number("--export",1,0,1)){t=Clock::now();exportObj(s,out/"model");ex=sec(t);}if(number("--geometry-only",0,0,1)){ofstream j(out/"benchmark.json");j<<"{\"objects\": "<<s.objects.size()<<", \"triangles\": "<<s.tris<<", \"generation_seconds\": "<<generate<<", \"export_seconds\": "<<ex<<", \"total_seconds\": "<<sec(start)<<"}\n";cout<<"Geometry only: "<<s.objects.size()<<" objects, "<<s.tris<<" triangles, "<<generate<<" s; export "<<ex<<" s"<<endl;return 0;}t=Clock::now();RayEngine e(s,o.threads,motion.enabled());float accel=sec(t);
 cout<<"Generated "<<s.objects.size()<<" objects, "<<s.tris<<" triangles in "<<generate<<" s; Embree BVH "<<accel<<" s"<<endl;
 double totalRender=0,totalDenoise=0,totalEncode=0,totalSamples=0;ofstream stats(out/"benchmark.json");stats<<"{\n  \"scene\": \""<<type<<"\",\n  \"objects\": "<<s.objects.size()<<",\n  \"triangles\": "<<s.tris<<",\n  \"generation_seconds\": "<<generate<<",\n  \"bvh_seconds\": "<<accel<<",\n  \"export_seconds\": "<<ex<<",\n  \"width\": "<<o.w<<", \"height\": "<<o.h<<", \"max_spp\": "<<o.spp<<", \"threads\": "<<o.threads<<", \"gi\": "<<o.gi<<", \"adaptive\": "<<o.adaptive<<", \"denoise_passes\": "<<o.denoise<<", \"mode\": \""<<o.mode<<"\", \"grid\": "<<o.grid<<",\n  \"frame_stats\": [\n";
 TemporalState history;
 for(int i=0;i<frames;i++){Cam c=s.camera;string shot=get("--shot","medium");if(type!="custom"&&shot=="wide"){c=type=="lounge"?Cam{{3.9,-7.0,3.3},{-.12,.73,1.35},48}:Cam{{4.8,-7.5,3.55},{0,1.55,1.4},49};}else if(shot!="medium"&&shot!="wide")throw runtime_error("Unknown shot");if(type!="custom"&&o.h>o.w&&shot=="medium"){c=type=="lounge"?Cam{{.08,-5.1,2.1},{-.34,-.18,1.16},48}:Cam{{1.15,-4.9,2.1},{0,.0,1.25},48};}if(frames>1&&orbit){float u=float(i)/(frames-1);V rel=c.eye-c.at;rel=Q::yaw((u-.5f)*.30f).rotate(rel);c.eye=c.at+rel;}int shotOwner=-1;if(speakerCam){int sp=motion.track[i].camera==-2?motion.track[i].speaker:motion.track[i].camera;if(sp>=0){shotOwner=sp;auto&m=*motion.actors[sp].mesh;V view=norm(c.eye-c.at);c.at=m.origin+V{0,0,m.height*.75f};c.eye=c.at+view*2.65f;c.fov=40;}}float motionSeconds=0;if(motion.enabled()){auto mt=Clock::now();motion.apply(i);e.refit();history.invalidate();motionSeconds=sec(mt);}t=Clock::now();TurboStats ts{};vector<Pixel> p;vector<uint8_t> bytes;if(o.mode=="temporal")bytes=renderTemporal(s,e,c,o,ts,history,i);else p=o.mode=="path"?render(s,e,c,o):renderTurbo(s,e,c,o,ts);float rt=sec(t);totalRender+=rt;uint64_t cnt=0;for(auto&x:p)cnt+=x.count;double samples=o.mode=="path"?double(cnt)/p.size():ts.shadingSamples/double(size_t(o.w)*o.h);totalSamples+=samples;t=Clock::now();if(o.mode=="path"&&o.denoise)denoise(p,o.w,o.h,o.denoise,o.threads);float dt=sec(t);totalDenoise+=dt;t=Clock::now();if(o.mode!="temporal")bytes=o.mode=="path"?image(p,o.w,o.h):imageFast(p,o.threads);ostringstream name;name<<"frame_"<<setw(5)<<setfill('0')<<i<<".png";if(raw){if(fwrite(bytes.data(),1,bytes.size(),stdout)!=bytes.size())throw runtime_error("RGB stream failure");fflush(stdout);}else png(out/name.str(),bytes,o.w,o.h);float et=sec(t);totalEncode+=et;cout<<"Frame "<<i+1<<"/"<<frames<<": ray "<<rt<<" s, denoise "<<dt<<" s, PNG "<<et<<" s, mean spp "<<samples<<(o.mode=="path"?"":" shading-equivalent")<<(o.mode=="path"?"":", edge fallback "+to_string(ts.fallbackPixels))<<endl;stats<<(i?",\n":"")<<"    {\"frame\": "<<i<<", \"ray_seconds\": "<<rt<<", \"denoise_seconds\": "<<dt<<", \"png_seconds\": "<<et<<", \"mean_spp\": "<<samples<<", \"fallback_pixels\": "<<ts.fallbackPixels<<", \"guide_seconds\": "<<ts.guideSeconds<<", \"coarse_seconds\": "<<ts.coarseSeconds<<", \"reconstruction_seconds\": "<<ts.reconstructionSeconds<<", \"filter_seconds\": "<<ts.filterSeconds<<", \"cache_hits\": "<<ts.cacheHits<<", \"cache_visible\": "<<ts.cacheVisible<<", \"cache_refresh\": "<<ts.cacheRefresh<<", \"cache_shaded\": "<<ts.cacheShaded<<", \"aa_pixels\": "<<ts.aaPixels<<", \"motion_refit_seconds\": "<<motionSeconds<<", \"camera_actor\": "<<shotOwner<<", \"speaker\": "<<(motion.enabled()?motion.track[i].speaker:-1)<<", \"expression\": "<<(motion.enabled()?motion.track[i].expression:0)<<", \"active_jaw\": "<<(motion.enabled()&&motion.track[i].speaker>=0?motion.track[i].jaw:0)<<"}";
 }
 stats<<"\n  ],\n  \"render_seconds\": "<<totalRender<<", \"denoise_seconds\": "<<totalDenoise<<", \"png_seconds\": "<<totalEncode<<", \"average_spp\": "<<totalSamples/frames<<",\n  \"total_seconds\": "<<sec(start)<<"\n}\n";cout<<"Done in "<<sec(start)<<" s"<<endl;return 0;
 }catch(const exception&e){cerr<<"SceneForge error: "<<e.what()<<endl;return 1;}}
