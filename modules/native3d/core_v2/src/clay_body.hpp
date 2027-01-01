// Clay-character proportions, shoulder/elbow/wrist centered body shaping.
// One spatial field is used by meshes, morph targets and the bind skeleton.
struct ClayBody {
 bool on=false,shortSleeves=false;
 double H=1.7,torsoX=.76,torsoZ=.78,thin=.65,headLift=.05,hipLift=.055,armSpread=.031;
 map<string,V> j;
 set<string> arms={"sleeve_L","sleeve_R","cuff_L","cuff_R","palm_L","palm_R"};
 explicit ClayBody(const Json&p,const Json&rig){
  on=p.get("pea_revision").integer()==3&&p.get("style").str("")=="pea_face";if(!on)return;
  H=rig.req("parameters").req("height").number();
  for(auto&x:rig.req("joints").array())j[x.req("name").str()]=to_glb(vec(x.req("position_z_up")));
  string build=p.get("body_build").str("balanced");
  if(build=="lean"){torsoX=.78;torsoZ=.75;thin=.62;}
  else if(build=="balanced"){torsoX=.85;torsoZ=.82;thin=.71;}
  else if(build=="broad"){torsoX=.90;torsoZ=.88;thin=.79;}
  else{torsoX=.94;torsoZ=.95;thin=.86;}
  // Keep young children a little rounder in proportion without copying adult silhouettes.
  if(p.get("age").integer(25)<10){torsoX+=.07;torsoZ+=.05;thin+=.07;hipLift=.035;headLift=.042;}
  shortSleeves=rig.req("parameters").req("clothes").str()=="tshirt"||p.get("short_sleeves").tag==Json::BOOL&&p.get("short_sleeves").b;
 }
 static double s(double t){t=clamp(t,0.,1.);return t*t*(3-2*t);}
 static V lerp(V a,V b,double t){return add(a,mul(sub(b,a),clamp(t,0.,1.)));}
 int side(const string&n)const{if(n.find("_L")!=string::npos)return -1;if(n.find("_R")!=string::npos)return 1;return 0;}
 bool arm(const string&n)const{return has(n,{"sleeve_","cuff_","palm_","finger_","thumb_","upper_arm_","forearm_","hand_"});}
 bool leg(const string&n)const{return has(n,{"thigh_","shin_","foot_","trouser_","sole_","shoe_","sneaker_","lace_"});}
 V armaxis(int side,double y)const{string a=side<0?"_L":"_R";auto A=j.at("upper_arm"+a),E=j.at("forearm"+a),W=j.at("hand"+a);return y>E[1]?lerp(E,A,(y-E[1])/(A[1]-E[1])):lerp(W,E,(y-W[1])/(E[1]-W[1]));}
 V legaxis(int side,double y)const{string a=side<0?"_L":"_R";auto A=j.at("thigh"+a),E=j.at("shin"+a),W=j.at("foot"+a);return y>E[1]?lerp(E,A,(y-E[1])/(A[1]-E[1])):lerp(W,E,(y-W[1])/(E[1]-W[1]));}
 V warp(V p,const string&name="")const{
  if(!on)return p;double hip=j.at("pelvis")[1],chest=j.at("chest")[1],neck=j.at("neck")[1],head=j.at("head")[1];
  double y=p[1],legOff=H*hipLift*s(y/max(hip,.1)),off=legOff*(1-s((y-hip)/max(chest-hip,.03)));
  // Raise the entire cranium, stretching the continuous neck above the collar.
  double headBlend=s((y-(neck-.055*H))/max(.07*H,head-neck-.1*H));off+=H*headLift*headBlend;
  double blend=s((y-(neck+.005*H))/max(.075*H,head-neck-.045*H));
  double tx=torsoX+(1-torsoX)*blend,tz=torsoZ+(1-torsoZ)*blend;
  bool cranium=has(name,{"head","ear","eye_","pupil","lid_","brow","nose","mouth","hair","lock","braid","curl","bun","beard","moustache","mustache","age_line","spectacle","glasses","fringe"});
  if(cranium)return {p[0],p[1]+H*headLift,p[2]};
  // Subtle V-shaped shoulders and waist rather than a rectangular hoodie block.
  double belly=exp(-pow((y-hip-.13*H)/(.10*H),2));
  tx*=1-(torsoX<.85?.085:.025)*belly;
  int k=side(name);
  if(k&&arm(name)){
   V a=armaxis(k,y);double rel=1-s((y-j.at(k<0?"hand_L":"hand_R")[1])/(.15*H));double spread=k*H*armSpread*rel;
   double t=has(name,{"palm","finger","thumb","hand"})?.91:thin;
   // Move limb axis with shoulders, taper cross-section around it.
   return{a[0]*torsoX+spread+(p[0]-a[0])*t,p[1]+off,a[2]*torsoZ+(p[2]-a[2])*t};
  }
  if(k&&leg(name)){
   V a=legaxis(k,y);double t=has(name,{"sole","shoe","sneaker","lace","foot"})?.83:thin+.12;
   t+=(torsoX-t)*s((y-hip+.12*H)/(.12*H));
   return{a[0]*torsoX+(p[0]-a[0])*t,p[1]+off,a[2]*torsoZ+(p[2]-a[2])*t};
  }
  return{p[0]*tx,p[1]+off,p[2]*tz};
 }
 V normal(V p,V n,const string&name)const{
  if(!on)return n;double e=1e-5;array<V,3>d;for(int k=0;k<3;k++){V a=p,b=p;a[k]+=e;b[k]-=e;d[k]=mul(sub(warp(a,name),warp(b,name)),.5/e);}
  return unit(add(add(mul(cross(d[1],d[2]),n[0]),mul(cross(d[2],d[0]),n[1])),mul(cross(d[0],d[1]),n[2])));
 }
 // A continuous weighted sleeve tube and bare arm using the original joint hierarchy.
 void sculpt_arms(GLB&g,PeaFace&face){
  if(!on||!shortSleeves)return;
  auto&js=g.j.req("skins").a.at(0).req("joints").a;map<string,int> bi;for(size_t i=0;i<js.size();i++)bi[g.j.req("nodes").a.at(js[i].integer()).req("name").str()]=i;
  for(auto&m:g.j.o.at("meshes").a){string name=m.req("name").str();
   if(name=="torso"){
    auto&pr=m.o.at("primitives").a.at(0);int pi=pr.req("attributes").req("POSITION").integer();
    auto&acc=g.j.req("accessors").a.at(pi);V lo=vec(acc.req("min")),hi=vec(acc.req("max"));double rx=(hi[0]-lo[0])*.50,rz=(hi[2]-lo[2])*.5,top=hi[1],bottom=lo[1]-.010*H;
    PeaFace::Geom geo;vector<uint16_t>bones;vector<float>weights;constexpr int S=48,R=32;constexpr double PI=3.14159265358979323846;
    auto width=[&](double t){return .30+.65*s(t/.14)-.05*s((t-.30)/.38)+.19*s((t-.60)/.36);};
    auto depth=[&](double t){return .34+.61*s(t/.16)-.06*s((t-.35)/.4)+.19*s((t-.62)/.34);};
    auto point=[&](double t,double phi){double dr=1+.012*sin(phi*3.+t*9.)*sin(t*PI);return V{rx*width(t)*cos(phi)*dr,top+(bottom-top)*t,rz*depth(t)*sin(phi)*dr};};
    auto addv=[&](V p,V n){geo.pos.push_back(p);geo.normals.push_back(n);geo.delta.push_back({0,0,0});double a=s((p[1]-j.at("pelvis")[1])/max(.01,j.at("spine")[1]-j.at("pelvis")[1])),b=s((p[1]-j.at("spine")[1])/max(.01,j.at("chest")[1]-j.at("spine")[1]));bones.insert(bones.end(),{uint16_t(bi.at("pelvis")),uint16_t(bi.at("spine")),uint16_t(bi.at("chest")),0});weights.insert(weights.end(),{float(1-a),float(a*(1-b)),float(a*b),0});};
    addv({0,top,0},{0,1,0});
    for(int i=0;i<R;i++){double t=i/(R-1.);for(int k=0;k<S;k++){double ph=2*PI*k/S;V p=point(t,ph),dt=sub(point(min(1.,t+.002),ph),point(max(0.,t-.002),ph)),da=sub(point(t,ph+.002),point(t,ph-.002));V n=unit(cross(dt,da));if(dot(n,{p[0],0,p[2]})<0)n=mul(n,-1);addv(p,n);}}
    uint32_t bot=geo.pos.size();addv({0,bottom,0},{0,-1,0});
    auto tri=[&](uint32_t a,uint32_t b,uint32_t c){if(dot(cross(sub(geo.pos[b],geo.pos[a]),sub(geo.pos[c],geo.pos[a])),add(add(geo.normals[a],geo.normals[b]),geo.normals[c]))<0)swap(b,c);geo.idx.insert(geo.idx.end(),{a,b,c});};
    for(int k=0;k<S;k++){int n=(k+1)%S;tri(0,1+n,1+k);for(int i=0;i<R-1;i++){uint32_t a=1+i*S+k,b=1+(i+1)*S+k,c=1+(i+1)*S+n,d=1+i*S+n;tri(a,b,c);tri(a,c,d);}tri(bot,1+(R-1)*S+k,1+(R-1)*S+n);}
    face.put(g,pr,geo,bi.at("spine"),false);pr.o.at("attributes").o["JOINTS_0"]=double(face.accessor(g,bones,5123,"VEC4",4,34962));pr.o.at("attributes").o["WEIGHTS_0"]=double(face.accessor(g,weights,5126,"VEC4",4,34962));continue;
   }
   bool shirt=name.rfind("sleeve_",0)==0,bare=name.rfind("cuff_",0)==0;if(!shirt&&!bare)continue;
   int k=side(name);string a=k<0?"_L":"_R";V A=j.at("upper_arm"+a),E=j.at("forearm"+a),W=j.at("hand"+a);
   // Smooth centerline with elbow bend, from shoulder to wrist.
   auto axis=[&](double t){V p=t<.52?lerp(A,E,t/.52):lerp(E,W,(t-.52)/.48);if(shirt){double u=1-s(t/.28);p[0]-=k*H*.080*u;p[1]-=H*.022*u;}return p;};
   constexpr int S=32,R=25;constexpr double PI=3.14159265358979323846;
   PeaFace::Geom geo;vector<double> time;vector<uint16_t> bones;vector<float> weights;
   double from=shirt?0:.22,to=shirt?.34:1.0;double limb=norm(sub(A,W));
   // Shirt has a roomy top and opened-looking hem; arm has natural taper.
   auto rad=[&](double t){if(shirt)return H*(.008+.047*s(t/.155)+.003*clamp(t/.34,0.,1.));return H*(.031-.012*s((t-.35)/.67)+.004*exp(-pow((t-.68)/.15,2)));};
   auto pos=[&](double t,double phi){V p=axis(t);V tangent=unit(sub(axis(min(t+.015,1.019)),axis(max(t-.015,-.024))));if(norm(tangent)<.1)tangent={0,-1,0};V X=unit(cross(tangent,{0,0,1})),Z=unit(cross(X,tangent));double r=rad(t);return add(p,add(mul(X,r*cos(phi)),mul(Z,r*.90*sin(phi))));};
   auto addv=[&](V p,V n,double t){geo.pos.push_back(p);geo.normals.push_back(n);geo.delta.push_back({0,0,0});time.push_back(t);double w=s((t-.34)/.36);bones.insert(bones.end(),{uint16_t(bi.at("upper_arm"+a)),uint16_t(bi.at("forearm"+a)),0,0});weights.insert(weights.end(),{float(1-w),float(w),0,0});};
   addv(axis(from),unit(sub(axis(from),axis(from+.05))),from);
   for(int i=0;i<R;i++){double t=from+(to-from)*i/(R-1.);for(int q=0;q<S;q++){double phi=2*PI*q/S;V p=pos(t,phi);addv(p,unit(sub(p,axis(t))),t);}}
   uint32_t bot=geo.pos.size();addv(axis(to),unit(sub(axis(to),axis(to-.05))),to);
   auto tri=[&](uint32_t a,uint32_t b,uint32_t c){if(dot(cross(sub(geo.pos[b],geo.pos[a]),sub(geo.pos[c],geo.pos[a])),add(add(geo.normals[a],geo.normals[b]),geo.normals[c]))<0)swap(b,c);geo.idx.insert(geo.idx.end(),{a,b,c});};
   for(int q=0;q<S;q++){int n=(q+1)%S;tri(0,1+n,1+q);for(int i=0;i<R-1;i++){uint32_t a=1+i*S+q,b=1+(i+1)*S+q,c=1+(i+1)*S+n,d=1+i*S+n;tri(a,b,c);tri(a,c,d);}tri(bot,1+(R-1)*S+q,1+(R-1)*S+n);}
   auto&pr=m.o.at("primitives").a.at(0);face.put(g,pr,geo,bi.at("forearm"+a),false);
   pr.o.at("attributes").o["JOINTS_0"]=double(face.accessor(g,bones,5123,"VEC4",4,34962));pr.o.at("attributes").o["WEIGHTS_0"]=double(face.accessor(g,weights,5126,"VEC4",4,34962));
  }
  g.j.o.at("buffers").a.at(0).o["byteLength"]=double(g.bin.size());
 }
};
