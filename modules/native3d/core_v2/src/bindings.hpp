// Native scene binding for explicitly mapped mouth rig levels and camera poses.
// Does not guess mesh identity, actor identity or phonemes.
inline Json object_json(){Json j;j.tag=Json::OBJ;return j;}
inline Json array_json(){Json j;j.tag=Json::ARR;return j;}
inline Json frame_key(int frame){auto k=object_json();k.o["frame"]=Json(double(frame));k.o["interpolation"]=Json("step");return k;}
inline void bind_sync(Json&scene,const fs::path&csv,const fs::path&profile){
 struct Frame{int actor;double jaw,width,gesture;};vector<Frame> frames;ifstream in(csv);ensure(bool(in),"Cannot read sync CSV");string line;getline(in,line);ensure(line=="frame,time,actor,camera,mouth,width,gesture,activity,rms","Incorrect sync CSV");
 int n=scene.req("frames").integer(),fps=scene.req("fps").integer();ensure(n>0&&n<=1000000&&fps>0,"Bad binding scene");
 while(getline(in,line)&&int(frames.size())<n){replace(line.begin(),line.end(),',',' ');istringstream s(line);int i,actor,cam;double t,jaw,width,gesture,activity,rms;ensure(bool(s>>i>>t>>actor>>cam>>jaw>>width>>gesture>>activity>>rms)&&i==int(frames.size())&&abs(t-double(i)/fps)<1e-5&&actor>=-1&&isfinite(jaw)&&jaw>=0&&jaw<=1&&isfinite(width)&&abs(width)<=1&&isfinite(gesture)&&gesture>=0&&gesture<=1,"Invalid sync row or clock");frames.push_back({actor,jaw,width,gesture});}
 ensure(int(frames.size())==n,"Sync CSV must cover scene");auto rig=load_json(profile);auto&objects=scene.o.at("objects").a;set<int>used;map<int,Json>cams;
 for(const auto&actor:rig.req("actors").array()){
  int id=actor.req("id").integer();ensure(id>=0&&id<64&&cams.emplace(id,actor.get("camera")).second,"Duplicate/invalid actor binding");
  const auto&levels=actor.req("mouth_levels").array();ensure(levels.size()>=2&&levels.size()<=32,"mouth_levels must contain neutral/open levels");vector<vector<int>>ids;set<int>actorObjects;
  for(auto&level:levels){vector<int>group;for(auto&x:level.array()){int i=x.integer();ensure(i>=0&&i<int(objects.size())&&used.insert(i).second,"Invalid/reused mouth mesh index");group.push_back(i);actorObjects.insert(i);}ensure(!group.empty(),"Empty mouth level");ids.push_back(move(group));}
  for(int i:actorObjects){auto&keys=objects[i].o["keyframes"];if(keys.tag==Json::NUL)keys=array_json();ensure(keys.tag==Json::ARR,"Invalid keyframes");for(auto&k:keys.a)k.o.erase("visible");}
  int previous=-1;for(int f=0;f<n;f++){auto&s=frames[f];int level=s.actor==id?clamp(int(lround(s.jaw*(ids.size()-1))),0,int(ids.size()-1)):0;if(level==previous)continue;if(f==0){for(int i:actorObjects){auto&ob=objects[i];ob.o["visible"]=Json(find(ids[level].begin(),ids[level].end(),i)!=ids[level].end());auto key=frame_key(0);key.o["visible"]=ob.o["visible"];ob.o["keyframes"].a.push_back(move(key));}}else{for(auto p:{pair<int,bool>{previous,false},{level,true}})for(int i:ids[p.first]){auto key=frame_key(f);key.o["visible"]=Json(p.second);objects[i].o["keyframes"].a.push_back(move(key));}}previous=level;}
 }
 for(auto&f:frames)ensure(f.actor==-1||cams.count(f.actor),"Sync actor has no rig mapping");
 if(rig.has("idle_camera")){auto&cam=scene.o["camera"];if(cam.tag==Json::NUL)cam=object_json();cam.o["keyframes"]=array_json();auto prev=-2;for(int f=0;f<n;f++){int id=frames[f].actor;if(id==prev)continue;const auto&pose=id<0?rig.req("idle_camera"):cams.at(id);auto key=frame_key(f);for(auto k:{"eye","target","fov"})key.o[k]=pose.req(k);cam.o["keyframes"].a.push_back(move(key));prev=id;}}
}
