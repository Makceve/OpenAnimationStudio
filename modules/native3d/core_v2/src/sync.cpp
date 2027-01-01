// Native linear-time dialogue gating, camera routing, critically damped viseme smoothing.
// Known speaker intervals are evidence, not inferred from camera. -1 = unknown/silence.
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <cstddef>
extern "C" int se_sync(size_t n, int actors, double fps,
 const int32_t* owner, const int32_t* editorial, const float* activity,
 const float* jaw, const float* rounded, const float* wide, const float* prosody,
 int32_t* camera, float* mouths, float* widths, float* gestures) {
 if(!n || n>40000000 || actors<1 || actors>64 || !std::isfinite(fps)||fps<1||fps>240 ||
 !owner||!editorial||!activity||!jaw||!rounded||!wide||!prosody||!camera||!mouths||!widths||!gestures) return -1;
 double dt=1/fps; // exact discrete critically damped second order response to a piecewise constant target
 double x=0,v=0,w=0,wv=0,g=0,gv=0; int last=-2; bool active=false;
 auto damp=[&](double &p,double &vel,double target,double omega){
   double d=p-target,b=vel+omega*d,e=std::exp(-omega*dt);
   p=target+(d+b*dt)*e;vel=(vel-omega*b*dt)*e;
 };
 for(size_t i=0;i<n;i++){
   int a=owner[i];if(a < -1 || a>=actors || !std::isfinite(activity[i]) || !std::isfinite(jaw[i]) || !std::isfinite(rounded[i]) || !std::isfinite(wide[i]) || !std::isfinite(prosody[i]))return -2;
   if(a!=last){x=v=w=wv=g=gv=0;active=false;last=a;}
   active=a>=0 && activity[i]>(active?.065:.105);
   double desire=active?std::clamp(double(jaw[i]),0.,1.):0;
   double shape=active?std::clamp(double(rounded[i]-wide[i]),-1.,1.):0;
   damp(x,v,desire,active?95:125);
   damp(w,wv,shape,85);
   damp(g,gv,a>=0?std::clamp(double(prosody[i]),0.,1.):0,28);
   // Identity hard gate; no residual animation crosses a speaker boundary.
   camera[i]=a>=0?a:editorial[i];
   mouths[i]=a>=0?float(std::clamp(x,0.,1.)):0;
   widths[i]=a>=0?float(std::clamp(w,-1.,1.)):0;
   gestures[i]=a>=0?float(std::clamp(g,0.,1.)):0;
 }
 return 0;
}
