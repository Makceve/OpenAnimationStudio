vector<Json> pea_profiles(const fs::path&base,int count,uint64_t seed){
 auto all=profiles(base,count,seed);
 vector<RGB> skin={{246,208,177},{229,183,149},{209,158,116},{179,124,86},{151,96,66},{118,73,51},{92,57,42},{226,179,132},{203,145,112},{241,194,164},{166,112,83},{133,83,58}};
 vector<RGB> hair={{50,38,30},{75,48,33},{112,75,45},{145,104,65},{40,37,34},{101,86,73},{165,148,118},{70,56,48},{37,31,28},{134,72,42}};
 vector<RGB> gray={{184,177,166},{207,199,185},{147,143,135},{115,112,106},{194,188,181},{169,162,153}};
 vector<RGB> dress={{66,117,124},{105,129,92},{181,119,72},{139,91,95},{87,108,155},{137,125,165},{214,200,171},{107,83,66},{110,134,149},{71,86,101},{166,123,141},{80,135,119},{167,148,93},{108,100,138},{147,104,72},{86,126,158},{182,162,132},{104,143,134},{143,83,76},{97,113,83}};
 mt19937_64 g(seed^0xd421fa58ULL);auto rn=[&](double a,double b){return uniform_real_distribution<double>(a,b)(g);};
 for(size_t i=0;i<all.size();i++){
  auto&j=all[i];string name=j.req("base").str();auto rig=load_json(base/name/"rig.json");auto&old=rig.req("parameters");int age=old.req("age").integer();int age0,age1;if(age<=3){age0=2;age1=4;}else if(age<=6){age0=5;age1=10;}else if(age<=16){age0=13;age1=18;}else if(age>=65){age0=63;age1=83;}else if(age>=40){age0=39;age1=59;}else{age0=19;age1=38;}
  j.o["age"]=double(age0+g()%(age1-age0+1));char id[20];snprintf(id,sizeof id,"NY%03d_",int(i+1));j.o["id"]=string(id)+name.substr(name.find('_')+1);j.o["style"]="pea_face";j.o["pea_revision"]=3.;j.o["short_sleeves"]=Json(name.find("teen")!=string::npos||name.find("tall")!=string::npos||name.find("petite")!=string::npos||name=="07_middle_man_45");
  int body=(i/16+i%4)%4;string build=body==0?"lean":body==1?"balanced":body==2?"broad":"fuller";
  if(name.find("stocky")!=string::npos||name.find("fuller")!=string::npos)build=body==0?"broad":"fuller";
  if(name.find("tall")!=string::npos||name.find("petite")!=string::npos)build=body<=1?"lean":"balanced";
  j.o["body_build"]=build;Shape sh;sh.height=rn(.91,1.09);
  sh.body_width=clamp((build=="lean"?.84:build=="balanced"?1.:build=="broad"?1.095:1.145)+rn(-.022,.022),.82,1.18);
  sh.body_depth=clamp((build=="lean"?.87:build=="balanced"?1.:build=="broad"?1.075:1.13)+rn(-.018,.018),.85,1.15);
  sh.body_width=1+(sh.body_width-1)*.35;sh.body_depth=1+(sh.body_depth-1)*.35;sh.head_width=rn(.98,1.02);sh.head_depth=rn(.96,1.04);sh.head_height=rn(.96,1.06);j.o["shape"]=shape_json(sh);
  Json pp=obj();int face=int((i/16+i)%5);pp.o["head_width"]=clamp((face==0?.96:face==1?1.:face==2?1.04:face==3?1.07:1.02)+rn(-.016,.016),.90,1.12);pp.o["head_height"]=clamp((face==0?1.085:face==1?1.065:face==2?1.035:face==3?1.005:1.055)+rn(-.016,.016),.98,1.16);pp.o["head_depth"]=rn(.94,1.04);pp.o["jaw_taper"]=rn(.02,.09);pp.o["nose_scale"]=rn(.85,1.22);pp.o["eye_scale"]=rn(.99,1.10);pp.o["eye_tilt"]=rn(-.09,.09);pp.o["neck_scale"]=rn(.50,.63);j.o["pea"]=pp;
  j.o["skin"]=jr(skin[(i*5+i/16)%skin.size()]);j.o["hair_color"]=jr(age>=65?gray[(i+int(i/16))%gray.size()]:hair[(i*3+i/16)%hair.size()]);j.o["top"]=jr(dress[(i*7+i/16)%dress.size()]);j.o["pants"]=jr(pants[(i*3+i/16)%pants.size()]);
 }
 return all;
}
