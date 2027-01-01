// Explicit per-frame dialogue animation and two small constrained accessory chains.
// This is a prototype for imported stylized OBJ characters, not automatic phoneme inference.
struct MotionFrame{
 int speaker=-1;float jaw=0,width=0,emotion=0,gesture=0,roundness=0;int expression=0,camera=-2;
};
struct Chain{
 V p[3]{},prev[3]{};float L=.055f;bool init=false;
 V tick(V anchor,float dx,float dt){
  if(!init){for(int i=0;i<3;i++)p[i]=prev[i]=anchor+V{0,0,-L*i};init=true;}
  p[0]=anchor;
  for(int i=1;i<3;i++){V old=p[i];p[i]+=(p[i]-prev[i])*.96f+V{dx,0,-9.81f}*(dt*dt);prev[i]=old;}
  // XPBD distance constraints, pinned root, compliant lightweight accessory.
  float lambda[2]{};float alpha=0.000008f/(dt*dt);
  for(int iter=0;iter<8;iter++){
   p[0]=anchor;
   for(int k=0;k<2;k++){V d=p[k+1]-p[k];float l=max(.0001f,len(d));V n=d/l;float wa=k==0?0.f:1.f,wb=1;
    float dl=(-(l-L)-alpha*lambda[k])/(wa+wb+alpha);lambda[k]+=dl;
    p[k]=p[k]-n*(wa*dl);p[k+1]+=n*(wb*dl);
   }
  }
  return p[2]-(anchor+V{0,0,-2*L});
 }
};
struct ActorMotion{
 Mesh* mesh=nullptr;vector<Vertex> rest;
 V minPart[8],maxPart[8];Chain hair,string;
 Q q{},inv{};
 float smoothEmotion=0,smoothGesture=0;float expressions[5]{};
 ActorMotion(Mesh&m):mesh(&m),rest(m.v),q(Q::yaw(m.yaw)),inv(Q::yaw(-m.yaw)){
  for(int k=0;k<8;k++){minPart[k]={1e9f,1e9f,1e9f};maxPart[k]=-minPart[k];}
  for(size_t i=0;i<rest.size();i++){int k=m.rig[i];V p=inv.rotate(rest[i].p-m.origin);minPart[k]=cmin(minPart[k],p);maxPart[k]=cmax(maxPart[k],p);}
 }
 V middle(int part)const{return (minPart[part]+maxPart[part])*.5f;}
 void apply(MotionFrame f,bool active,float dt,float t){
  auto&m=*mesh;
  // Strict speaker gate: the non-speaking character's mouth is exactly at rest.
  float jaw=active?f.jaw:0,width=active?f.width:0,roundness=active?f.roundness:0;
  bool focused=active||f.camera>=0;float emotion=focused?f.emotion:0,gesture=focused?f.gesture:0;
  float a=1-expf(-12*dt);smoothEmotion+=(emotion-smoothEmotion)*a;smoothGesture+=(gesture-smoothGesture)*a;
  for(int e=1;e<=4;e++)expressions[e]+=((f.expression==e?emotion:0.f)-expressions[e])*a;
  float happy=expressions[1],surprise=expressions[2],concern=expressions[3],angry=expressions[4];
  float nod=.03f*smoothGesture;float breathe=.003f*sinf(t*4);
  V headPivot{0,0,m.height*.72f};Q headRot{cosf(nod*.5f),sinf(nod*.5f),0,0};
  V hairOff=hair.tick({.012f*smoothGesture,0,0},.2f*sinf(t*4)+smoothGesture*.6f,dt);
  V stringOff=string.tick({.009f*smoothGesture,0,0},.35f*sinf(t*5)+smoothGesture*.7f,dt);
  for(size_t i=0;i<rest.size();i++){
   uint8_t part=m.rig[i];V p=inv.rotate(rest[i].p-m.origin),n=inv.rotate(rest[i].n);
   if(part==MOUTH){V c=middle(MOUTH),rel=p-c;float sx=1+.30f*width-.48f*roundness-.12f*jaw,sz=1+7.0f*jaw;
    float half=max(.001f,(maxPart[MOUTH].x-minPart[MOUTH].x)*.5f);
    float corner=sat(abs(rel.x)/half);
    p=c+V{rel.x*sx,rel.y,rel.z*sz};p.y-=.016f*jaw;p.z-=.004f*jaw;if(active||f.camera>=0)p.z+=(.026f*happy-.018f*concern-.009f*angry)*corner*corner;
    n=norm({n.x/sx,n.y,n.z/sz});
   }
   if(part==BROW){
    float inner=1-sat(abs(p.x)/max(.06f,abs(maxPart[BROW].x)));
    p.z+=.012f*happy+.042f*surprise+(.021f*inner-.006f)*concern-(.028f*inner+.006f)*angry;
    if(f.expression==0)p.z+=.018f*smoothEmotion;
   }
   if(part==HEAD||part==MOUTH||part==BROW||part==HAIR){
    p=headPivot+headRot.rotate(p-headPivot);n=headRot.rotate(n);p.z+=breathe;
   }
   if(part==HAIR||part==STRING){
    float w=sat((maxPart[part].z-p.z)/max(.001f,maxPart[part].z-minPart[part].z));w*=w;
    V v=part==HAIR?hairOff:stringOff;p+=V{v.x*.7f,v.y*.7f,v.z*.06f}*w;
   }
   if(part==ARM_L||part==ARM_R){
    V pivot=middle(part);pivot.z=maxPart[part].z;
    float r=(part==ARM_L?1:-1)*smoothGesture*.20f;
    Q rot{cosf(r*.5f),0,sinf(r*.5f),0};p=pivot+rot.rotate(p-pivot);n=rot.rotate(n);
   }
   m.v[i]={m.origin+q.rotate(p),q.rotate(n)};
  }
 }
};
struct MotionSystem{
 vector<MotionFrame> track;vector<ActorMotion> actors;int fps;
 MotionSystem(Scene&s,const string&path,int frames,int rate):fps(rate){
  if(path.empty())return;
  for(auto&m:s.objects)if(!m.rig.empty())actors.emplace_back(m);
  if(actors.empty())throw runtime_error("Motion requires rig-group character OBJ assets");
  ifstream f(path);if(!f)throw runtime_error("Motion CSV not found");
  string line;if(!getline(f,line))throw runtime_error("Missing motion CSV header");
  bool extended=line=="frame,speaker,jaw,width,emotion,gesture,roundness,expression,camera";
  if(!extended&&line!="frame,speaker,jaw,width,emotion,gesture")throw runtime_error("Invalid motion CSV header");
  int i=0;
  while(getline(f,line)){if(line.empty())continue;replace(line.begin(),line.end(),',',' ');istringstream q(line);int frame;MotionFrame m;string extra;
   if(!(q>>frame>>m.speaker>>m.jaw>>m.width>>m.emotion>>m.gesture))throw runtime_error("Invalid motion row "+to_string(i));
   if(extended&&!(q>>m.roundness>>m.expression>>m.camera))throw runtime_error("Invalid extended motion row");
   if((q>>extra)||frame!=i||m.speaker<-1||m.speaker>=int(actors.size())||m.camera<-2||m.camera>=int(actors.size())||m.expression<0||m.expression>4)throw runtime_error("Invalid motion row "+to_string(i));
   for(float x:{m.jaw,m.width,m.emotion,m.gesture,m.roundness})if(!isfinite(x)||x<0||x>1)throw runtime_error("Motion controls must be [0,1]");
   track.push_back(m);i++;
  }
  if(i!=frames)throw runtime_error("Motion CSV must contain exactly --frames rows");
 }
 bool enabled()const{return !track.empty();}
 void apply(int frame){auto f=track.at(frame);for(size_t i=0;i<actors.size();i++){
   auto local=f;bool active=int(i)==f.speaker;bool focus=int(i)==f.camera||active;
   if(!focus){local.expression=0;local.emotion=0;local.gesture=0;local.camera=-1;}
   actors[i].apply(local,active,1.f/fps,float(frame)/fps);
  }}
};
