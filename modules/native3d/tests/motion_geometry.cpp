// Actual vertex-level checks, separate from timeline/metadata.
#define main sceneforge_cli_main
#include "../src/sceneforge.cpp"
#undef main
void check(bool ok,const string&name){if(!ok)throw runtime_error("FAIL "+name);cout<<"PASS "<<name<<"\n";}
V partExtent(const ActorMotion&a,int part){
 V lo{1e6,1e6,1e6},hi=-lo;
 for(size_t i=0;i<a.mesh->v.size();i++)if(a.mesh->rig[i]==part){V p=a.inv.rotate(a.mesh->v[i].p-a.mesh->origin);lo=cmin(lo,p);hi=cmax(hi,p);}
 return hi-lo;
}
float meanZ(const ActorMotion&a,int part){
 double sum=0;int n=0;for(size_t i=0;i<a.mesh->v.size();i++)if(a.mesh->rig[i]==part){sum+=a.inv.rotate(a.mesh->v[i].p-a.mesh->origin).z;n++;}return sum/max(1,n);
}
int main(){try{
 Scene s=lounge("examples/assets/DemoActorA","examples/assets/DemoActorB",19);
 vector<ActorMotion>a;for(auto&m:s.objects)if(!m.rig.empty())a.emplace_back(m);
 check(a.size()==2,"two independent actors");
 V rest0=partExtent(a[0],MOUTH),rest1=partExtent(a[1],MOUTH);
 float brow0=meanZ(a[0],BROW);
 MotionFrame f;f.speaker=0;f.camera=0;f.jaw=.9;f.width=.7;f.expression=0;f.emotion=0;f.gesture=0;
 a[0].apply(f,true,1.f/60,0);
 MotionFrame neutral;neutral.camera=-1;a[1].apply(neutral,false,1.f/60,0);
 V open=partExtent(a[0],MOUTH),silent=partExtent(a[1],MOUTH);
 check(open.z>rest0.z*5,"active jaw has actual vertex opening");
 check(len(silent-rest1)<.0001f,"silent actor mouth geometry stays neutral");
 f.jaw=0;f.width=0;a[0].apply(f,true,1.f/60,0);
 check(abs(partExtent(a[0],MOUTH).z-rest0.z)<.0001f,"bilabial closure actual geometry");
 f.jaw=.4;f.roundness=.95;f.width=0;a[0].apply(f,true,1.f/60,0);float rounded=partExtent(a[0],MOUTH).x;
 f.roundness=0;f.width=.95;a[0].apply(f,true,1.f/60,0);
 check(partExtent(a[0],MOUTH).x>rounded*1.6f,"round and wide phonemes are distinct geometry");
 f.jaw=.3;f.width=.2;f.expression=2;f.emotion=1;
 for(int i=0;i<35;i++)a[0].apply(f,true,1.f/60,0);
 check(meanZ(a[0],BROW)-brow0>.035f,"surprised emotion lifts actual eyebrow vertices");
 f.expression=4;for(int i=0;i<35;i++)a[0].apply(f,true,1.f/60,0);
 check(meanZ(a[0],BROW)<brow0-.009f,"angry emotion lowers actual eyebrow vertices");
 return 0;
 }catch(const exception&e){cerr<<e.what()<<"\n";return 1;}}
