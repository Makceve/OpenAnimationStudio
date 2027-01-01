// Native 2-bone planar IK accelerator. No external libraries.
#include <cmath>
#include <algorithm>
extern "C" int ik2_native(double bx,double by,double tx,double ty,double l1,double l2,int bend,double*out){
 if(!(l1>0&&l2>0)||!out)return 1;
 double dx=tx-bx,dy=ty-by,d=std::hypot(dx,dy),theta=d>1e-9?std::atan2(dy,dx):0;
 double dc=std::clamp(d,std::abs(l1-l2)+1e-7,l1+l2-1e-7);
 double a=std::acos(std::clamp((l1*l1+dc*dc-l2*l2)/(2*l1*dc),-1.0,1.0));
 out[0]=bx+l1*std::cos(theta+bend*a);out[1]=by+l1*std::sin(theta+bend*a);
 out[2]=bx+dc*std::cos(theta);out[3]=by+dc*std::sin(theta);
 out[4]=std::hypot(out[2]-tx,out[3]-ty);return 0;
}
extern "C" int ik2_batch(int n,const double *data,double *out){
 if(n<0||!data||!out)return 1;
 for(int i=0;i<n;++i){auto p=data+i*7;if(ik2_native(p[0],p[1],p[2],p[3],p[4],p[5],int(p[6]),out+i*5))return 1;}
 return 0;
}
