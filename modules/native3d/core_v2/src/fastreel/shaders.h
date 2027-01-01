const char* VS=R"GLSL(#version 330 core
layout(location=0) in vec3 aPos;layout(location=1) in vec3 aNor;
uniform mat4 model,vp,shadowVP;out vec3 wpos,normv,local;out vec4 lightCoord;
void main(){vec4 p=model*vec4(aPos,1);wpos=p.xyz;local=aPos;normv=transpose(inverse(mat3(model)))*aNor;gl_Position=vp*p;lightCoord=shadowVP*p;}
)GLSL";
const char* FS=R"GLSL(#version 330 core
in vec3 wpos,normv,local;in vec4 lightCoord;out vec4 frag;uniform sampler2DShadow shadowTex;uniform vec3 keyDir,keyColor;uniform vec3 base,eye,lightPos;uniform float matkind,emissive,led;
float castVisibility(vec3 N,vec3 L){
 vec3 q=lightCoord.xyz/lightCoord.w*.5+.5;
 if(q.x<.008||q.x>.992||q.y<.008||q.y>.992||q.z<0.||q.z>1.)return 1.;
 float bias=.0011+.0015*(1.-max(dot(N,L),0.));float d=q.z-bias;
 vec2 t=vec2(1.75)/vec2(textureSize(shadowTex,0));
 return .2*(texture(shadowTex,vec3(q.xy,d))+texture(shadowTex,vec3(q.xy+vec2(t.x,t.y),d))+texture(shadowTex,vec3(q.xy+vec2(-t.x,t.y),d))+texture(shadowTex,vec3(q.xy+vec2(t.x,-t.y),d))+texture(shadowTex,vec3(q.xy-vec2(t.x,t.y),d)));
}
float hash(vec2 p){return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453);}
void main(){vec3 N=normalize(normv);vec3 V=normalize(eye-wpos);vec3 L=normalize(keyDir);vec3 H=normalize(L+V);vec3 b=base;float a=1.;
if(matkind>15.5 && matkind<16.5){float t=clamp(local.z*.99+0.5,0.,1.);frag=vec4(mix(vec3(.78,.91,.96),vec3(.29,.59,.85),smoothstep(.05,.95,t)),1.);return;}
if(matkind>16.5 && matkind<17.5){float l=.86+.14*max(N.z,0.);frag=vec4(base*l,1.);return;}
if(matkind>17.5){frag=vec4(base,1.);return;}
if(matkind>0.5 && matkind<1.5){vec2 uv=vec2(atan(local.x,-local.y)/6.2831853+0.5,local.z+0.5);vec2 q=uv*vec2(12.,11.);q.x+=0.5*mod(floor(q.y),2.);vec2 cell=fract(q)-0.5;float d=length(cell);b=mix(b,vec3(0.95,0.94,0.91),1.-smoothstep(0.18,0.205,d));}
if(matkind>6.5 && matkind<7.5){vec2 q=vec2(local.x*42.+local.y*27.,local.z*36.-local.y*22.); float check=step(.53,fract(q.x+q.y))*step(.53,fract(q.x-q.y)); float stripe=1.-smoothstep(.065,.16,abs(fract(q.x*.5)-.5)); b=mix(b,vec3(.96,.89,.85),max(check*.84,stripe*.53));}
if(matkind>1.5 && matkind<2.5){float v=hash(floor(wpos.xy*46.));b*=0.955+v*0.085;}
if(matkind>2.5 && matkind<3.5){vec2 uv=vec2(wpos.x,wpos.z);vec2 q=uv*vec2(2.1,3.7);q.x+=0.5*mod(floor(q.y),2.0);vec2 e=min(fract(q),1.-fract(q));float mortar=1.-smoothstep(0.014,0.037,min(e.x,e.y));b=mix(b,b*0.77,mortar*0.52);b*=0.97+hash(floor(q))*0.06;}
if(matkind>5.5 && matkind<6.5){float upper=smoothstep(.12,.14,local.z);float front=(1.-smoothstep(.085,.10,abs(local.x)))*(1.-smoothstep(-.08,-.06,local.y)); b=mix(b,vec3(0.91,0.93,0.94),max(upper,front));}
if(matkind>3.5 && matkind<4.5){float d=length(local.xy)*2.;frag=vec4(base,(1.-smoothstep(0.05,1.,d))*0.35);return;}
if(matkind>8.5 && matkind<9.5){
 float band=abs(sin((local.z+0.09)*21.0));
 float edge=1.0-smoothstep(0.08,0.23,band);
 b=mix(b,vec3(0.105,0.085,0.07),edge*0.93);
 float fleck=step(0.993,hash(floor(local.xz*55.0)));b=mix(b,vec3(0.13,0.09,0.06),fleck*0.55);
}
if(matkind>9.5 && matkind<10.5) {
 float q=atan(local.x,local.y)*3.5;float k=1.0-smoothstep(0.09,0.21,abs(sin(q)));
 b=mix(b,vec3(0.08,0.08,0.075),k*0.93);
}
if(matkind>11.5 && matkind<12.5){float a0=0.13*max(dot(N,V),0.0);frag=vec4(base,a0);return;}float nd=max(dot(N,L),0.);float sky=.5+.5*N.z;float rim=pow(1.-max(dot(N,V),0.),3.);
float visibility=castVisibility(N,L);float fill=max(dot(N,normalize(vec3(.85,-.60,.70))),0.);float back=max(dot(N,normalize(vec3(.25,.95,.70))),0.);
vec3 linearBase=pow(clamp(b,0.,1.),vec3(2.2));
vec3 illumination=mix(vec3(.43,.44,.48),vec3(.57,.56,.53),sky)+keyColor*nd*visibility+vec3(.25,.28,.35)*fill+vec3(.24,.21,.17)*back;
float gloss=pow(max(dot(N,H),0.),(matkind>4.5&&matkind<5.5)?42.:15.)*.035*nd*visibility;
vec3 linear=linearBase*illumination+gloss;
vec3 shaded=pow(max(linear/(vec3(1.)+.10*linear),vec3(0.)),vec3(1./2.2));float fog=clamp((length(eye-wpos)-9.)/26.,0.,0.38);shaded=mix(shaded,vec3(.76,.82,.83),fog);
// Area-source approximation: wall, floor, props and listener receive actual distance- and normal-based bounced LED illumination.
vec3 ledColor=vec3(1.0,0.69,0.32);
if(led>0.){
vec3 l0=lightPos-wpos;
vec3 l1=lightPos-wpos;
vec3 l2=lightPos-wpos;
float e0=1.12*(0.13+0.87*max(dot(N,normalize(l0)),0.))/(0.40+dot(l0,l0));
float e1=.60*(0.12+.88*max(dot(N,normalize(l1)),0.))/(.38+dot(l1,l1));
float e2=.50*(0.12+.88*max(dot(N,normalize(l2)),0.))/(.38+dot(l2,l2));
shaded*=1.-led*.04;
shaded+=led*min(e0+e1+e2,1.7)*.70*base*ledColor*(1.-emissive*.70);
}
if(emissive>0.){
float lum=dot(base,vec3(.299,.587,.114));
float emit=emissive*(.23+1.30*lum)*(.80+.35*nd+.24*rim);
if(matkind>13.5)emit=0.;
shaded=mix(shaded,shaded*.40+ledColor*emit+vec3(.08)*rim,emissive*(matkind>13.5?0.:.88));
}
frag=vec4(max(shaded,0.),a);}
)GLSL";
const char* POST_VS=R"GLSL(#version 330 core
out vec2 uv;
void main(){vec2 a=vec2((gl_VertexID<<1)&2,gl_VertexID&2);uv=a;gl_Position=vec4(a*2.-1.,0.,1.);}
)GLSL";
const char* POST_FS=R"GLSL(#version 330 core
uniform sampler2D hdr;
uniform vec2 res,source;
uniform float led,scaleRay,rayGain;
in vec2 uv;out vec4 frag;
vec3 bright(vec3 x){return max(x-vec3(.89),vec3(0.));}
vec3 bloomAt(float level,float radius){
 vec2 d=radius/res;
 return (bright(textureLod(hdr,uv,level).rgb)*2.+
 bright(textureLod(hdr,uv+vec2(d.x,d.y),level).rgb)+
 bright(textureLod(hdr,uv+vec2(d.x,-d.y),level).rgb)+
 bright(textureLod(hdr,uv+vec2(-d.x,d.y),level).rgb)+
 bright(textureLod(hdr,uv-vec2(d.x,d.y),level).rgb))/6.;
}
void main(){
 vec3 src=textureLod(hdr,uv,0.).rgb;
 if(led<.001){frag=vec4(clamp(src,0.,1.),1.);return;}
 // Multi-scale HDR bloom, based on light emitted by actual rendered geometry.
 float density=res.y/1920.;
 vec3 bloom=bloomAt(3.,7.*density)*.54+bloomAt(5.,25.*density)*.44+bloomAt(7.,68.*density)*.53+bloomAt(8.,118.*density)*.46;
 // Screen-space atmospheric scattering: soft widening shafts, no hard geometry or star graphic.
 vec2 q=(uv-source)*vec2(res.x/res.y,1.);
 float d=length(q)/max(scaleRay,.035);
 float ang=atan(q.y,q.x);
 float lobes=0.;
 float a0=cos(ang-.23);float a1=cos(ang-1.07);float a2=cos(ang-1.83);float a3=cos(ang-2.70);
 float a4=cos(ang-3.50);float a5=cos(ang-4.49);float a6=cos(ang-5.52);
 lobes+=.75*pow(max(a0,0.),42.)+.91*pow(max(a1,0.),38.)+.64*pow(max(a2,0.),51.)+.84*pow(max(a3,0.),34.);
 lobes+=.64*pow(max(a4,0.),47.)+.72*pow(max(a5,0.),37.)+.83*pow(max(a6,0.),48.);
 float shafts=lobes*smoothstep(.18,.62,d)*exp(-d*.51);
 // The luminous silhouette itself drives the softness around the source.
 vec3 haze=vec3(.96,.985,1.)*(.105*exp(-d*1.8)+1.15*shafts)*led*rayGain;
 vec3 col=src+bloom*.63+haze;
 // Filmic highlight roll-off, maintaining the normal scene's contrast while compressing intense LEDs.
 vec3 knee=vec3(.77);
 col=min(col,knee)+(.23)*(1.-exp(-max(vec3(0.),col-knee)*4.35));
 frag=vec4(clamp(col,0.,1.),1.);
}
)GLSL";
