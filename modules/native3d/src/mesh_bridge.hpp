// OpenAnimationStudio rigid mesh bridge, original extension to SceneForge.
// Layout paths are local sibling files only. Binary OASMESH1 is little-endian.
#include <cstring>
#include <bit>
uint32_t meshU32(istream& f){
 unsigned char bytes[4]{};f.read(reinterpret_cast<char*>(bytes),4);
 if(!f)throw runtime_error("Truncated OAS mesh");
 return uint32_t(bytes[0])|(uint32_t(bytes[1])<<8)|(uint32_t(bytes[2])<<16)|(uint32_t(bytes[3])<<24);
}
float meshFloat(istream& f){
 float v=std::bit_cast<float>(meshU32(f));
 if(!isfinite(v)||abs(v)>1e6f)throw runtime_error("Invalid OAS mesh float");
 return v;
}
vector<float> transformArray(const se::Json& j,size_t n){
 auto &a=j.array();if(a.size()!=n)throw runtime_error("Invalid OAS transform dimensions");
 vector<float> v;for(auto& x:a){float f=x.number();if(!isfinite(f)||abs(f)>1e6f)throw runtime_error("Invalid transform value");v.push_back(f);}return v;
}
Mesh loadOasMesh(const fs::path& layoutFile,const se::Json& o,const string& name,uint32_t mat){
 fs::path namePath=o.req("mesh_file").str();
 if(namePath.is_absolute()||namePath.has_parent_path()||namePath.extension()!=".oasmesh")throw runtime_error("OAS mesh must be a sibling .oasmesh file");
 auto base=fs::weakly_canonical(layoutFile.parent_path());auto file=fs::weakly_canonical(base/namePath);
 if(file.parent_path()!=base||!fs::is_regular_file(file))throw runtime_error("Missing or out-of-directory OAS mesh");
 ifstream in(file,ios::binary);char magic[8]{};in.read(magic,8);
 if(!in||memcmp(magic,"OASMESH1",8)!=0)throw runtime_error("Bad OAS mesh signature");
 uint32_t nv=meshU32(in),nt=meshU32(in);
 if(nv<3||nv>3000000||nt<1||nt>1000000||fs::file_size(file)!=16ull+24ull*nv+12ull*nt)throw runtime_error("Invalid OAS mesh dimensions");
 auto a=transformArray(o.req("matrix"),12),n=transformArray(o.req("normal_matrix"),9);
 Mesh m;m.name=name;m.v.reserve(nv);m.t.reserve(nt);
 for(uint32_t i=0;i<nv;i++){
  V p{meshFloat(in),meshFloat(in),meshFloat(in)},v{meshFloat(in),meshFloat(in),meshFloat(in)};
  V q{a[0]*p.x+a[1]*p.y+a[2]*p.z+a[3],a[4]*p.x+a[5]*p.y+a[6]*p.z+a[7],a[8]*p.x+a[9]*p.y+a[10]*p.z+a[11]};
  V nn{n[0]*v.x+n[1]*v.y+n[2]*v.z,n[3]*v.x+n[4]*v.y+n[5]*v.z,n[6]*v.x+n[7]*v.y+n[8]*v.z};
  if(!isfinite(q.x)||!isfinite(q.y)||!isfinite(q.z)||!isfinite(len(nn))||len(nn)<1e-8f)throw runtime_error("Invalid transformed OAS vertex");
  m.v.push_back({q,norm(nn)});
 }
 for(uint32_t i=0;i<nt;i++){
  uint32_t a=meshU32(in),b=meshU32(in),c=meshU32(in);
  if(max({a,b,c})>=nv||a==b||b==c||a==c)throw runtime_error("Invalid OAS triangle");
  m.t.push_back({a,b,c,mat});
 }
 return m;
}
