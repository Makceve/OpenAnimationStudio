// Native compiled animation tracks: prepare once, evaluate sparse property keys on CPU.
// Format FRTRACK2 is produced by fastreel.py. No per-frame JSON, no giant scene stream.
struct Key {
 int frame=0,interp=1;vector<double> v;
};
struct Track {
 int dim=0;vector<Key> keys;size_t cursor=0;
 Track()=default;
 Track(istream& in,int expected){
  string tag;int n;if(!(in>>tag>>dim>>n)||tag!="track"||dim!=expected||n<1||n>1000000)throw runtime_error("Invalid track");
  for(int i=0;i<n;i++){
   Key k;if(!(in>>k.frame>>k.interp)||k.frame<0||k.interp<0||k.interp>2||(i&&k.frame<=keys.back().frame))throw runtime_error("Invalid keyframe");
   k.v.resize(dim);for(auto &v:k.v)if(!(in>>v)||!isfinite(v))throw runtime_error("Invalid key value");keys.push_back(move(k));
  }
 }
 array<double,3> eval(int frame){
  while(cursor+1<keys.size()&&keys[cursor+1].frame<=frame)cursor++;
  while(cursor>0&&keys[cursor].frame>frame)cursor--;
  array<double,3> out{};auto&a=keys[cursor];if(cursor+1>=keys.size()||frame<=a.frame){copy(a.v.begin(),a.v.end(),out.begin());return out;}
  auto&b=keys[cursor+1];double t=double(frame-a.frame)/(b.frame-a.frame);
  if(b.interp==0)t=0;else if(b.interp==1)t=t*t*(3-2*t);
  for(int i=0;i<dim;i++)out[i]=a.v[i]+(b.v[i]-a.v[i])*t;return out;
 }
 bool fixed()const{return keys.size()==1;}
};
M track_matrix(V p,V r,V s){
 // Double-precision composition followed by a single float conversion.
 using D=array<double,16>;auto md=[](const D&a,const D&b){D o{};for(int j=0;j<4;j++)for(int i=0;i<4;i++)for(int k=0;k<4;k++)o[j*4+i]+=a[k*4+i]*b[j*4+k];return o;};
 for(double &x:r)x*=M_PI/180.0;
 double cx=cos(r[0]),sx=sin(r[0]),cy=cos(r[1]),sy=sin(r[1]),cz=cos(r[2]),sz=sin(r[2]);
 D T{1,0,0,0,0,1,0,0,0,0,1,0,p[0],p[1],p[2],1};
 D x{1,0,0,0,0,cx,sx,0,0,-sx,cx,0,0,0,0,1},y{cy,0,-sy,0,0,1,0,0,sy,0,cy,0,0,0,0,1},z{cz,sz,0,0,-sz,cz,0,0,0,0,1,0,0,0,0,1},S{s[0],0,0,0,0,s[1],0,0,0,0,s[2],0,0,0,0,1};
 auto d=md(T,md(z,md(y,md(x,S))));M m{};for(int i=0;i<16;i++)m[i]=float(d[i]);return m;
}
struct AnimatedObject {
 string mesh;bool blend=false,static_pose=false;Track p,r,s,col,mat,em,visible;M fixed_pose{};
 AnimatedObject(istream& in){
  string tag;int alpha;if(!(in>>tag>>mesh>>alpha)||tag!="obj"||(alpha!=0&&alpha!=1))throw runtime_error("Invalid object definition");blend=alpha;
  p=Track(in,3);r=Track(in,3);s=Track(in,3);col=Track(in,3);mat=Track(in,1);em=Track(in,1);visible=Track(in,1);
  static_pose=p.fixed()&&r.fixed()&&s.fixed();if(static_pose)fixed_pose=track_matrix(p.eval(0),r.eval(0),s.eval(0));
 }
 void draw(Rend&rr,int f){
  if(visible.eval(f)[0]<.5)return;V color=col.eval(f);for(auto &v:color)v/=255.;
  rr.emission(em.eval(f)[0]);rr.draw_matrix(mesh,static_pose?fixed_pose:track_matrix(p.eval(f),r.eval(f),s.eval(f)),color,mat.eval(f)[0],blend);
 }
};
struct Animation {
 Track eye,at,fov,light,glow;vector<AnimatedObject> objs;
 Animation(const string& path){
  ifstream f(path);string head;int n;if(!(f>>head>>n)||head!="FRTRACK2"||n<0||n>100000)throw runtime_error("Invalid native track file");
  eye=Track(f,3);at=Track(f,3);fov=Track(f,1);light=Track(f,3);glow=Track(f,1);
  objs.reserve(n);for(int j=0;j<n;j++)objs.emplace_back(f);string e;if(f>>e)throw runtime_error("Unexpected track data");
 }
 void frame(Rend& r,int f){
  V e=eye.eval(f),a=at.eval(f);double v=fov.eval(f)[0];if(v<=1||v>=175||abs(e[0]-a[0])+abs(e[1]-a[1])<1e-8)throw runtime_error("Invalid camera");
  r.start(e,a,v*M_PI/180,glow.eval(f)[0]);r.light_pos(light.eval(f));for(auto &obj:objs)obj.draw(r,f);
 }
};
