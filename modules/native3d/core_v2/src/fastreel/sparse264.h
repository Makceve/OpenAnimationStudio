// Minimal experimental H.264 encoder for exact sparse YUV420 images.
// Baseline I_PCM macroblocks, zero-motion P_Skip run lengths, closed IDRs, CAVLC.
// This intentionally trades bitrate/decoder compatibility for low CPU cost.
// Original implementation based on syntax/semantics of ITU-T H.264 7.3 and 8.4.
struct Bits {
 vector<uint8_t> data;unsigned pos=0;
 void bit(bool b){if(!pos)data.push_back(0);if(b)data.back()|=uint8_t(1u<<(7-pos));pos=(pos+1)&7;}
 void u(uint64_t v,unsigned n){for(int k=int(n)-1;k>=0;k--)bit((v>>k)&1);}
 void ue(unsigned v){uint64_t x=uint64_t(v)+1;int n=63-__builtin_clzll(x);for(int k=0;k<n;k++)bit(0);u(x,n+1);}
 void se(int v){ue(v<=0?unsigned(-2LL*v):unsigned(2LL*v-1));}
 void align(){while(pos)bit(0);}
 void end(){bit(1);align();}
 void payload(const uint8_t* p,size_t n){if(pos)throw runtime_error("Unaligned PCM");data.insert(data.end(),p,p+n);}
};
struct Sparse264{
 int w,h,fps,keyint,nx,ny,nmb,last_idr=0,idr_count=0;uint64_t bytes=0,limit,pcm=0,skipped=0,frames=0;
 vector<array<uint8_t,384>> blocks;
 vector<uint8_t> marked;
 vector<int> changed;
 FILE* ref=nullptr;
 Sparse264(int W,int H,int F,int K,uint64_t L,const string&reference):w(W),h(H),fps(F),keyint(K),nx((w+15)/16),ny((h+15)/16),nmb(nx*ny),limit(L),blocks(nmb),marked(nmb){
  if(w%2||h%2||w>1920||h>1920||fps<1||fps>60||keyint<1||nmb>8192||1LL*nmb*fps>522240)throw runtime_error("Sparse H264 supports even sizes through 1080x1920/1920x1080, max 60 fps, level 4.2 frame complexity");
  if(!reference.empty()){ref=fopen(reference.c_str(),"wb");if(!ref)throw runtime_error("Cannot open YUV reference");}
 }
 ~Sparse264(){if(ref)fclose(ref);}
 void nal(uint8_t type,Bits&b){
  b.end();vector<uint8_t> v;v.reserve(b.data.size()+8);v.insert(v.end(),{0,0,0,1,type});
  int z=0;for(uint8_t c:b.data){if(z>=2&&c<=3){v.push_back(3);z=0;}v.push_back(c);z=c==0?z+1:0;}
  if(bytes+v.size()>limit)throw runtime_error("Sparse bitstream exceeded byte budget: use normal x264 mode or increase explicit --max-bytes");
  if(fwrite(v.data(),1,v.size(),stdout)!=v.size())throw runtime_error("H264 output failed");bytes+=v.size();
 }
 void headers(){
  Bits s;s.u(66,8);s.u(0xc0,8);s.u(42,8);s.ue(0);s.ue(0);s.ue(2);s.ue(1);s.bit(0);
  s.ue(nx-1);s.ue(ny-1);s.bit(1);s.bit(1);bool crop=nx*16!=w||ny*16!=h;s.bit(crop);
  if(crop){s.ue(0);s.ue((nx*16-w)/2);s.ue(0);s.ue((ny*16-h)/2);}
  s.bit(1); // VUI
  s.bit(0);s.bit(0); // aspect ratio, overscan
  s.bit(1);s.u(5,3);s.bit(0);s.bit(1);s.u(1,8);s.u(1,8);s.u(1,8); // TV range BT.709
  s.bit(0); // chroma_loc_info
  s.bit(1);s.u(1,32);s.u(2*fps,32);s.bit(1); // fixed frame rate
  s.bit(0);s.bit(0);s.bit(0);s.bit(0); // nal/vcl HRD, pic_struct, restrictions
  nal(0x67,s);
  Bits p;p.ue(0);p.ue(0);p.bit(0);p.bit(0);p.ue(0);p.ue(0);p.ue(0);p.bit(0);p.u(0,2);
  p.se(0);p.se(0);p.se(0);p.bit(1);p.bit(0);p.bit(0);nal(0x68,p);
 }
 array<uint8_t,384> convert(const vector<unsigned char>&rgb,int idx){
  array<uint8_t,384>b{};int x0=idx%nx*16,y0=idx/nx*16;
  for(int y=0;y<16;y+=2)for(int x=0;x<16;x+=2){
   int rs=0,gs=0,bs=0;
   for(int j=0;j<2;j++)for(int i=0;i<2;i++){
    const auto*p=&rgb[(size_t(min(h-1,y0+y+j))*w+min(w-1,x0+x+i))*3];int r=p[0],g=p[1],bl=p[2];
    b[(y+j)*16+x+i]=uint8_t(clamp(16+((47*r+157*g+16*bl+128)>>8),16,235));rs+=r;gs+=g;bs+=bl;
   }
   const int uv=y/2*8+x/2;
   b[256+uv]=uint8_t(clamp(128+((-26*rs-87*gs+112*bs+512)>>10),16,240));
   b[320+uv]=uint8_t(clamp(128+((112*rs-102*gs-10*bs+512)>>10),16,240));
  }
  return b;
 }
 void reference_frame(){
  if(!ref)return;
  // Validation only: generate the full canonical planar YUV for external decoder comparison.
  vector<uint8_t> yuv(size_t(w)*h*3/2);
  for(int plane=0;plane<3;plane++){
   int div=plane?2:1,W=w/div,H=h/div,B=16/div,off=plane==0?0:plane==1?256:320;
   size_t base=plane==0?0:plane==1?size_t(w)*h:size_t(w)*h*5/4;
   for(int j=0;j<H;j++)for(int i=0;i<W;i+=B){
    auto &b=blocks[(j/B)*nx+i/B];memcpy(yuv.data()+base+size_t(j)*W+i,b.data()+off+(j%B)*B,min(B,W-i));
   }
  }
  if(fwrite(yuv.data(),1,yuv.size(),ref)!=yuv.size())throw runtime_error("Reference output failed");
 }
 void encode(const vector<unsigned char>&rgb,const vector<Rect>&regions,bool updated){
  changed.clear();bool idr=frames%keyint==0;
  if(updated){
   // Regions are OpenGL bottom-up. Update only intersecting macroblock cells.
   for(auto d:regions){
    int ya=h-d.y1,yb=h-d.y0;
    for(int j=ya/16;j<=(yb-1)/16;j++)for(int i=d.x0/16;i<=(d.x1-1)/16;i++){
     int k=j*nx+i;if(marked[k])continue;marked[k]=1;auto next=convert(rgb,k);
     if(frames==0||next!=blocks[k]){blocks[k]=next;changed.push_back(k);}
    }
   }
   // Clear only marks set for this frame; entire grid is small, SIMD memset.
   memset(marked.data(),0,marked.size());
   sort(changed.begin(),changed.end());
  }
  if(idr){
   headers();last_idr=frames;
   Bits b;b.data.reserve(size_t(nmb)*387);
   b.ue(0);b.ue(2);b.ue(0);b.u(0,4);b.ue(idr_count++%2);b.bit(0);b.bit(0);b.se(0);b.ue(1);
   for(auto &block:blocks){b.ue(25);b.align();b.payload(block.data(),384);}nal(0x65,b);pcm+=nmb;
  }else{
   Bits b;b.data.reserve(changed.size()*387+32);
   b.ue(0);b.ue(0);b.ue(0);b.u((frames-last_idr)%16,4);
   b.bit(0);b.bit(0);b.bit(0);b.se(0);b.ue(1);
   int curr=0;for(int k:changed){b.ue(k-curr);b.ue(30);b.align();b.payload(blocks[k].data(),384);curr=k+1;}
   if(curr<nmb)b.ue(nmb-curr);
   nal(0x41,b);pcm+=changed.size();skipped+=nmb-changed.size();
  }
  reference_frame();frames++;
 }
};
