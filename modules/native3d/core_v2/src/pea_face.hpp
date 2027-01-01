// Original Pea Face look: smooth bean-shaped head, independent oval spherical eyes,
// prominent warm nose, slender neck, age/body profiles. No copied character assets.
struct PeaFace {
 bool enabled=false,clay=false;
 V center{},radii{},neckC{},neckR{};
 double headW=.89,headH=1.065,headD=.99,jaw=.14,noseSize=1,eyeSize=1,tilt=0,neckScale=.76;
 set<string> replaced; map<string,V> partCenters;
 explicit PeaFace(GLB&g,const Json&p){
  enabled=p.get("style").str("")=="pea_face";if(!enabled)return;clay=p.get("pea_revision").integer()==3;
  auto f=p.get("pea");auto val=[&](const char*k,double def,double lo,double hi){double v=f.get(k).number(def);ck(v>=lo&&v<=hi,"Pea style parameter outside safe range");return v;};
  headW=val("head_width",.89,.79,1.12);headH=val("head_height",1.065,.98,1.16);headD=val("head_depth",.99,.90,1.08);
  jaw=val("jaw_taper",.14,.00,.25);noseSize=val("nose_scale",1,.75,1.27);eyeSize=val("eye_scale",1,.86,1.13);tilt=val("eye_tilt",0,-.12,.12);neckScale=val("neck_scale",.76,.40,.92);
  for(auto&m:g.j.req("meshes").array()){
   auto name=m.req("name").str();if(name!="head"&&name!="neck")continue;
   int pi=m.req("primitives").a.at(0).req("attributes").req("POSITION").integer();
   auto&a=g.j.req("accessors").a.at(pi);V lo=vec(a.req("min")),hi=vec(a.req("max"));if(name=="head"){center=mul(add(lo,hi),.5);radii=mul(sub(hi,lo),.5);}else{neckC=mul(add(lo,hi),.5);neckR=mul(sub(hi,lo),.5);}
  }ck(radii[0]>.05&&radii[1]>.05&&radii[2]>.05&&neckR[1]>.02,"Missing template head geometry");
 }
 static double smooth(double t){t=clamp(t,0.,1.);return t*t*(3-2*t);}
 double jawAt(double y)const{return 1-jaw*smooth((-y-.03)/.85);}
 V warp(V p)const{
  if(!enabled)return p;
  V q{};for(int a=0;a<3;a++)q[a]=(p[a]-center[a])/radii[a];
  double weight=smooth((q[1]+1.28)/.43),qnorm=norm(q);
  // Convert rounded-box 2.8-norm cross-section to a near-spherical normal form.
  double radial=qnorm>1e-10?pow(pow(abs(q[0]),2.8)+pow(abs(q[1]),2.8)+pow(abs(q[2]),2.8),1/2.8)/qnorm:1;
  double x=headW*jawAt(q[1])*radial,y=headH*radial,z=headD*radial;
  V out={center[0]+(p[0]-center[0])*(1+weight*(x-1)),center[1]+(p[1]-center[1])*(1+weight*(y-1)),center[2]+(p[2]-center[2])*(1+weight*(z-1))};
  // Localized narrow neck transition preserves collar and shoulder continuity.
  double t=(p[1]-neckC[1])/max(neckR[1],.01);double w=1-smooth(abs(t)/1.20);
  double radialneck=hypot(p[0]-neckC[0],p[2]-neckC[2])/max(neckR[0],.01);
  w*=1-smooth((radialneck-1)/1.3);double k=1-w*(1-neckScale);
  out[0]=neckC[0]+(out[0]-neckC[0])*k;out[2]=neckC[2]+(out[2]-neckC[2])*k;return out;
 }
 V normal(V p,V n)const{
  if(!enabled||p[1]<neckC[1]-neckR[1]*1.25)return n;
  double e=1e-5;array<V,3>d;for(int k=0;k<3;k++){V a=p,b=p;a[k]+=e;b[k]-=e;d[k]=mul(sub(warp(a),warp(b)),.5/e);}
  return unit(add(add(mul(cross(d[1],d[2]),n[0]),mul(cross(d[2],d[0]),n[1])),mul(cross(d[0],d[1]),n[2])));
 }
 struct Frame{V p,x,y,z;};
 Frame front(double nx,double ny)const{
  double rx=radii[0]*headW*jawAt(ny),ry=radii[1]*headH,rz=radii[2]*headD;
  double s=sqrt(max(.04,1-nx*nx-ny*ny));V p=add(center,{nx*rx,ny*ry,s*rz});V n=unit({nx/rx,ny/ry,s/rz});V x=unit(cross({0,1,0},n)),y=unit(cross(n,x));return {p,x,y,n};
 }
 struct Geom{vector<V> pos,normals,delta;vector<uint32_t> idx;};
 static Geom ellipsoid(Frame f,V rad,double expr=1,V morphOffset={0,0,0}){
  Geom g;constexpr int S=32,R=14;constexpr double PI=3.14159265358979323846;
  auto push=[&](double x,double y,double z){
   V p=add(f.p,add(add(mul(f.x,rad[0]*x),mul(f.y,rad[1]*y)),mul(f.z,rad[2]*z)));
   V n=unit(add(add(mul(f.x,x/rad[0]),mul(f.y,y/rad[1])),mul(f.z,z/rad[2])));
   g.pos.push_back(p);g.normals.push_back(n);g.delta.push_back(add(mul(f.y,rad[1]*y*(expr-1)),morphOffset));};
  push(0,1,0);for(int i=1;i<R;i++){double a=PI*i/R;for(int k=0;k<S;k++){double b=2*PI*k/S;push(sin(a)*cos(b),cos(a),sin(a)*sin(b));}}uint32_t bot=g.pos.size();push(0,-1,0);
  auto tri=[&](uint32_t a,uint32_t b,uint32_t c){V n=cross(sub(g.pos[b],g.pos[a]),sub(g.pos[c],g.pos[a]));if(dot(n,add(add(g.normals[a],g.normals[b]),g.normals[c]))<0)swap(b,c);g.idx.insert(g.idx.end(),{a,b,c});};
  for(int k=0;k<S;k++){int j=(k+1)%S;tri(0,1+j,1+k);for(int i=0;i<R-2;i++){uint32_t a=1+i*S+k,b=1+(i+1)*S+k,c=1+(i+1)*S+j,d=1+i*S+j;tri(a,c,b);tri(a,d,c);}tri(bot,1+(R-2)*S+k,1+(R-2)*S+j);}
  return g;
 }
 template<typename T> int accessor(GLB&g,const vector<T>&v,int type,string shape,int components,int target){
  while(g.bin.size()%4)g.bin.push_back(0);size_t offset=g.bin.size();g.bin.append(reinterpret_cast<const char*>(v.data()),v.size()*sizeof(T));Json bv=obj();bv.o={{"buffer",0.},{"byteOffset",double(offset)},{"byteLength",double(v.size()*sizeof(T))}};if(target)bv.o["target"]=double(target);
  auto&bvs=g.j.o.at("bufferViews").a;int bi=bvs.size();bvs.push_back(move(bv));Json ac=obj();ac.o={{"bufferView",double(bi)},{"componentType",double(type)},{"count",double(v.size()/components)},{"type",shape}};auto&acs=g.j.o.at("accessors").a;int ai=acs.size();acs.push_back(move(ac));return ai;
 }
 int vec_accessor(GLB&g,const vector<V>&v){vector<float>a;a.reserve(v.size()*3);for(auto p:v)for(double x:p)a.push_back(float(x));return accessor(g,a,5126,"VEC3",3,34962);}
 void put(GLB&g,Json&pr,const Geom&mesh,int bone,bool morph){
  size_t n=mesh.pos.size();vector<uint16_t>j(n*4);vector<float>w(n*4);for(size_t i=0;i<n;i++){j[4*i]=bone;w[4*i]=1;}
  Json attr=obj();attr.o["POSITION"]=double(vec_accessor(g,mesh.pos));attr.o["NORMAL"]=double(vec_accessor(g,mesh.normals));attr.o["JOINTS_0"]=double(accessor(g,j,5123,"VEC4",4,34962));attr.o["WEIGHTS_0"]=double(accessor(g,w,5126,"VEC4",4,34962));pr.o["attributes"]=move(attr);pr.o["indices"]=double(accessor(g,mesh.idx,5125,"SCALAR",1,34963));
  if(morph){Json a=obj(),ts=arr();a.o["POSITION"]=double(vec_accessor(g,mesh.delta));ts.a.push_back(move(a));pr.o["targets"]=move(ts);}else pr.o.erase("targets");
 }
 void sculpt(GLB&g){
  if(!enabled)return;
  int bone=-1;auto&js=g.j.req("skins").a.at(0).req("joints").a;for(size_t i=0;i<js.size();i++)if(g.j.req("nodes").a.at(js[i].integer()).req("name").str()=="head")bone=i;ck(bone>=0,"Missing head bone");
  // New sculpted face parts are built in the transformed head coordinate system,
  // then the shared body/height deformer and skeleton retarget apply to every part.
  double rx=radii[0]*headW,ry=radii[1]*headH,rz=radii[2]*headD;
  for(auto&m:g.j.o.at("meshes").a){
   string name=m.req("name").str();
   if(clay&&name=="head"){
    // A new fine ellipsoid skull, not the old rounded-square head warped in place.
    Geom geo;constexpr int S=64,R=40;constexpr double PI=3.14159265358979323846;
    auto push=[&](double x,double y,double z){double k=jawAt(y);V p=add(center,{rx*x*k,ry*y,rz*z});V n=unit({x/(rx*k),y/ry,z/rz});geo.pos.push_back(p);geo.normals.push_back(n);geo.delta.push_back({0,0,0});};
    push(0,1,0);for(int i=1;i<R;i++){double a=PI*i/R;for(int k=0;k<S;k++){double b=2*PI*k/S;push(sin(a)*cos(b),cos(a),sin(a)*sin(b));}}uint32_t bot=geo.pos.size();push(0,-1,0);
    auto tri=[&](uint32_t a,uint32_t b,uint32_t c){if(dot(cross(sub(geo.pos[b],geo.pos[a]),sub(geo.pos[c],geo.pos[a])),add(add(geo.normals[a],geo.normals[b]),geo.normals[c]))<0)swap(b,c);geo.idx.insert(geo.idx.end(),{a,b,c});};
    for(int k=0;k<S;k++){int q=(k+1)%S;tri(0,1+q,1+k);for(int i=0;i<R-2;i++){uint32_t a=1+i*S+k,b=1+(i+1)*S+k,c=1+(i+1)*S+q,d=1+i*S+q;tri(a,b,c);tri(a,c,d);}tri(bot,1+(R-2)*S+k,1+(R-2)*S+q);}
    put(g,m.o.at("primitives").a.at(0),geo,bone,false);replaced.insert(name);partCenters[name]=center;continue;
   }
   bool eye=name.rfind("eye_white_",0)==0,pupil=name.rfind("pupil_",0)==0,lid=name.rfind("lid_",0)==0,brow=name.rfind("brow_",0)==0;
   if(!(eye||pupil||lid||brow||name=="nose"||name=="mouth"))continue;
   Frame f{};V rad{};double morph=1;bool mt=eye||pupil||name=="mouth";
   if(eye||pupil||lid||brow){
    int side=name.back()=='L'?-1:1;f=front(side*(clay?.455:.43),clay?.17:.13);V x=f.x,y=f.y;double a=side*tilt;f.x=add(mul(x,cos(a)),mul(y,sin(a)));f.y=add(mul(x,-sin(a)),mul(y,cos(a)));
    double ex=rx*(clay?.355:.275)*eyeSize,ey=ry*(clay?.183:.155)*eyeSize,ez=rz*(clay?.047:.080);
    // Oval eyeball seated into the face; pupils sit on its front surface.
    f.p=add(f.p,mul(f.z,rz*(clay?.019:.006)));
    if(eye){rad={ex,ey,ez};morph=.13;}
    else if(pupil){f.p=add(f.p,mul(f.z,ez*.88));double r=ey*(clay?.30:.37);rad={r,r*.99,ez*.34};morph=.11;}
    else if(lid){f.p=add(add(f.p,mul(f.y,ey*.89)),mul(f.z,ez*.17));rad={ex*.71,ey*(clay?.07:.12),ez*.32};}
    else{f.p=add(add(f.p,mul(f.y,ey*1.52)),mul(f.z,-ez*.10));rad={ex*.79,ey*.145,ez*.43};}
   }else if(name=="nose"){
    f=front(0,clay?-.075:-.045);f.p=add(f.p,mul(f.z,rz*(clay?.070:.055)));
    rad={rx*(clay?.222:.198)*noseSize,ry*(clay?.200:.177)*noseSize,rz*(clay?.285:.234)*noseSize};
   }else{
    f=front(0,-.48);f.p=add(f.p,mul(f.z,rz*.015));rad={rx*(clay?.246:.218),ry*(clay?.015:.020),rz*.023};morph=5.7;
   }
   auto geo=ellipsoid(f,rad,morph);
   if(clay&&(eye||lid||brow)){for(size_t k=0;k<geo.pos.size();k++){V q=sub(geo.pos[k],f.p);double x=dot(q,f.x),y=dot(q,f.y);double sag=.55*rz*(x*x/(rx*rx)+y*y/(ry*ry));geo.pos[k]=sub(geo.pos[k],mul(f.z,sag));geo.normals[k]=unit(add(geo.normals[k],add(mul(f.x,1.1*rz*x/(rx*rx)*dot(geo.normals[k],f.z)),mul(f.y,1.1*rz*y/(ry*ry)*dot(geo.normals[k],f.z)))));}}
   put(g,m.o.at("primitives").a.at(0),geo,bone,mt);replaced.insert(name);partCenters[name]=f.p;
  }
  g.j.o.at("buffers").a.at(0).o["byteLength"]=double(g.bin.size());
 }
 RGB facial_color(const string&name,RGB c,const Json&profile)const{
  if(!enabled)return c;
  if(name=="nose"){RGB a=profile.has("skin")?rgb(profile.req("skin")):c;return {clamp(int(lround(a[0]*(clay?1.03:1.03)+(clay?17:9))),0,255),clamp(int(lround(a[1]*(clay?.73:.84)+5)),0,255),clamp(int(lround(a[2]*(clay?.73:.87)+5)),0,255)};}
  if(name=="mouth")return {77,39,35};
  if(name.rfind("eye_white_",0)==0)return clay?RGB{248,245,239}:RGB{244,240,225};
  if(name.rfind("pupil_",0)==0)return {38,32,29};
  return c;
 }
};
