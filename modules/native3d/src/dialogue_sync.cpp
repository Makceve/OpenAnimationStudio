// SquareEyes V4.1: one sample-accurate timeline for speech, camera, subtitles and animation.
// Test voices are Flite English (synthetic). Real audio requires supplied verified phone times.
#include "scene_json.hpp"
#include <cstdint>
#include <iomanip>
using namespace std;namespace fs=std::filesystem;
extern "C"{
 int flite_init();
 void* register_cmu_us_slt(const char*);
 void* register_cmu_us_kal16(const char*);
 void* flite_synth_text(const char*,void*);
 void* utt_relation(const void*,const char*);
 void* relation_head(const void*);
 void* item_next(const void*);
 const char* item_feat_string(const void*,const char*);
 float item_feat_float(const void*,const char*);
 void* utt_wave(const void*);
 int cst_wave_save_riff(void*,const char*);
 void delete_utterance(void*);
}
constexpr int SR=48000;
struct Wave{int rate;vector<int16_t> pcm;};
struct Phone{string name;double start,end;};
struct Articulation{float jaw,width,roundness;};
struct Row{int speaker=-1,camera=-1,expression=0,caption=-1;float jaw=0,width=0,roundness=0,emotion=0,gesture=0;string phone="pau";};
struct Turn{int speaker,start,end,expression;string text;};
using se::Json;
[[noreturn]]void fail(const string&s){throw runtime_error(s);}
uint32_t le(const string&a,size_t p,int n){if(p+n>a.size())fail("WAV truncated");uint32_t v=0;for(int i=0;i<n;i++)v|=uint32_t(uint8_t(a[p+i]))<<(8*i);return v;}
Wave readWave(fs::path path){
 auto a=se::read_text(path,128ull<<20);if(a.size()<12||a.substr(0,4)!="RIFF"||a.substr(8,4)!="WAVE")fail("Expected RIFF WAV");
 int rate=0,ch=0,bits=0,fmt=0;string samples;
 for(size_t i=12;i+8<=a.size();){size_t n=le(a,i+4,4);if(n>a.size()-i-8)fail("WAV chunk truncated");
  string tag=a.substr(i,4);if(tag=="fmt "){if(n<16)fail("Invalid fmt chunk");fmt=le(a,i+8,2);ch=le(a,i+10,2);rate=le(a,i+12,4);bits=le(a,i+22,2);}
  if(tag=="data")samples=a.substr(i+8,n);i+=8+n+(n%2);
 }
 if(fmt!=1||ch!=1||bits!=16||rate<=0||rate>192000||samples.empty()||samples.size()%2)fail("Expected mono PCM16 WAV");
 Wave w{rate,{}};for(size_t i=0;i<samples.size();i+=2)w.pcm.push_back((int16_t)le(samples,i,2));return w;
}
void put(ofstream&f,uint32_t v,int n){for(int i=0;i<n;i++)f.put(char(v>>(8*i)));}
void writeWave(fs::path path,const vector<int16_t>&a){
 ofstream f(path,ios::binary);f.write("RIFF",4);put(f,36+a.size()*2,4);f.write("WAVEfmt ",8);put(f,16,4);put(f,1,2);put(f,1,2);put(f,SR,4);put(f,SR*2,4);put(f,2,2);put(f,16,2);f.write("data",4);put(f,a.size()*2,4);for(auto x:a)put(f,uint16_t(x),2);if(!f)fail("WAV write");
}
bool silence(const string&p){return p=="pau"||p=="sil"||p=="sp"||p=="spn"||p=="<sil>";}
Articulation viseme(string p){
 for(auto&c:p)c=tolower((unsigned char)c);
 if(silence(p)||p=="p"||p=="b"||p=="m")return {0,0,0};
 if(p=="f"||p=="v")return {.10f,.45f,0};
 if(p=="w"||p=="uw"||p=="ow"||p=="uh"||p=="ao")return {.38f,.04f,.95f};
 if(p=="aa"||p=="ae"||p=="ah"||p=="aw"||p=="ay")return {.84f,.42f,.06f};
 if(p=="eh"||p=="ey"||p=="ih"||p=="iy"||p=="y")return {.40f,.88f,.03f};
 if(p=="er"||p=="oy"||p=="r"||p=="sh"||p=="ch"||p=="zh")return {.36f,.18f,.60f};
 if(p=="s"||p=="z"||p=="th"||p=="dh"||p=="t"||p=="d"||p=="n"||p=="l")return {.19f,.64f,.02f};
 return {.28f,.35f,.04f};
}
string timestamp(int64_t ms,bool ass){
 ostringstream o;
 if(ass){int64_t x=ms; o<<x/360000<<":"<<setw(2)<<setfill('0')<<(x/6000)%60<<":"<<setw(2)<<(x/100)%60<<"."<<setw(2)<<x%100;}
 else{o<<setfill('0')<<setw(2)<<ms/3600000<<":"<<setw(2)<<ms/60000%60<<":"<<setw(2)<<ms/1000%60<<","<<setw(3)<<ms%1000;}
 return o.str();
}
string clean(string s){string r;for(char c:s){if(c=='{'||c=='}')r+=' ';else if(c=='\\')r+='/';else if(c=='\n')r+="\\N";else if(c!='\r')r+=c;}return r;}
int expr(const string&s){if(s=="neutral")return 0;if(s=="happy")return 1;if(s=="surprise")return 2;if(s=="concern")return 3;if(s=="angry")return 4;fail("Unknown expression");}
void* voices[2]{};
pair<Wave,vector<Phone>> synth(string text,int speaker,fs::path wav){
 if(!voices[0]){flite_init();voices[0]=register_cmu_us_kal16(nullptr);voices[1]=register_cmu_us_slt(nullptr);}
 if(!voices[speaker])fail("Flite voice unavailable");
 void*u=flite_synth_text(text.c_str(),voices[speaker]);if(!u)fail("Flite synth failed");vector<Phone> phones;
 auto r=utt_relation(u,"Segment");if(!r){delete_utterance(u);fail("Flite has no segment timings");}
 double start=0;
 for(auto i=relation_head(r);i;i=item_next(i)){double end=item_feat_float(i,"end");string name=item_feat_string(i,"name");if(end>start)phones.push_back({name,start,end});start=end;}
 int saved=cst_wave_save_riff(utt_wave(u),wav.c_str());delete_utterance(u);if(saved)fail("Flite wave save failed");
 auto wave=readWave(wav);double end=double(wave.pcm.size())/wave.rate;
 while(!phones.empty()&&silence(phones.back().name)&&phones.back().start>=end)phones.pop_back();
 if(!phones.empty()&&silence(phones.back().name)&&phones.back().end>end)phones.back().end=end;
 return {move(wave),move(phones)};
}
void compile(fs::path manifest,fs::path out){
 auto j=se::load_json(manifest);int fps=j.req("fps").integer();if(fps<24||fps>120||SR%fps)fail("fps must divide 48000 and be 24..120");
 int width=j.req("width").integer(),height=j.req("height").integer();if(width<64||height<64||width>4096||height>4096||width%2||height%2)fail("Invalid resolution");
 int spf=SR/fps;int intro=j.get("intro_frames").integer(12),outro=j.get("outro_frames").integer(15);if(intro<0||intro>120||outro<0||outro>120)fail("Invalid intro/outro");
 if(fs::exists(out))fail("Use new output folder");fs::create_directories(out);
 vector<Row> rows(intro);vector<int16_t> audio(size_t(intro)*spf,0);vector<Turn> turns;int turnIdx=0;
 for(auto&x:j.req("turns").array()){
  int actor=x.req("speaker").integer();if(actor<0||actor>1)fail("Speaker index must be 0 or 1");
  string text=x.req("text").str();if(text.empty()||text.size()>600)fail("Invalid text length");
  float emo=x.get("intensity").number(.8),gesture=x.get("gesture").number(.65);if(emo<0||emo>1||gesture<0||gesture>1)fail("Invalid intensity");
  int emotion=expr(x.get("expression").str("neutral")),gap=x.get("gap_frames").integer(10);if(gap<0||gap>120)fail("Invalid gap_frames");
  Wave wav;vector<Phone> phones;
  if(x.has("audio")){
   wav=readWave(manifest.parent_path()/x.req("audio").str());
   for(auto&p:x.req("phones").array())phones.push_back({p.req("phone").str(),p.req("start").number(),p.req("end").number()});
  }else{
   auto r=synth(text,actor,out/("voice_"+to_string(turnIdx)+".wav"));wav=move(r.first);phones=move(r.second);
  }
  if(phones.empty())fail("No phoneme times");
  double duration=double(wav.pcm.size())/wav.rate;double prior=0,first=duration,last=0;
  for(auto&p:phones){if(!isfinite(p.start)||!isfinite(p.end)||p.start<prior-.001||p.end<=p.start||p.end>duration+.025)fail("Invalid or overlapping phoneme times");prior=p.end;if(!silence(p.name)){first=min(first,p.start);last=max(last,p.end);}}
  if(last<=first)fail("No spoken phoneme");
  // Trim long synthetic silences, keep 1 frame margin. Audio is resampled on one 48 kHz sample clock.
  double trim=max(0.,first-1./fps),end=min(duration,last+1./fps);
  int count=max(1,int(ceil((end-trim)*fps)));int startFrame=rows.size();
  int speechStart=startFrame+int(floor((first-trim)*fps+1e-7)),speechEnd=min(startFrame+count,startFrame+int(ceil((last-trim)*fps-1e-7)));
  for(int k=0;k<count*spf;k++){
   double time=trim+double(k)/SR;
   if(time>=end){audio.push_back(0);continue;}
   double p=time*wav.rate;size_t a=min(size_t(p),wav.pcm.size()-1),b=min(a+1,wav.pcm.size()-1);double frac=p-a;
   double sample=wav.pcm[a]*(1-frac)+wav.pcm[b]*frac;
   // Tiny edge fade prevents clicks from trimming.
   double fade=clamp(min((time-trim)*200,(end-time)*200),0.,1.);
   audio.push_back((int16_t)clamp(lround(sample*fade),-32768l,32767l));
  }
  size_t scan=0;
  for(int k=0;k<count;k++){
   double t=trim+(k+.5)/fps;
   while(scan+1<phones.size()&&phones[scan].end<=t)scan++;
   Row r;r.camera=actor;r.expression=emotion;r.emotion=emo;r.gesture=gesture;
   int absolute=startFrame+k;if(absolute>=speechStart&&absolute<speechEnd)r.caption=turnIdx;
   if(scan<phones.size()&&t>=phones[scan].start&&t<phones[scan].end&&!silence(phones[scan].name)){
    r.speaker=actor;r.phone=phones[scan].name;
    auto a=viseme(r.phone);
    // Coarticulation across voiced neighbors, bilabial closures remain closed.
    if(a.jaw>0){float sum=1;auto blend=[&](size_t n,double w){auto v=viseme(phones[n].name);if(w>0&&!silence(phones[n].name)&&v.jaw>0){a.jaw+=w*v.jaw;a.width+=w*v.width;a.roundness+=w*v.roundness;sum+=w;}};
     if(scan>0)blend(scan-1,max(0.,.65*(1-(t-phones[scan].start)/.035)));
     if(scan+1<phones.size())blend(scan+1,max(0.,.65*(1-(phones[scan].end-t)/.035)));
     a.jaw/=sum;a.width/=sum;a.roundness/=sum;
    }
    r.jaw=a.jaw;r.width=a.width;r.roundness=a.roundness;
   }
   rows.push_back(r);
  }
  turns.push_back({actor,speechStart,speechEnd,emotion,text});
  for(int n=0;n<gap;n++){Row hold;hold.camera=actor;hold.expression=emotion;hold.emotion=emo*.65f;rows.push_back(hold);audio.insert(audio.end(),spf,0);}
  turnIdx++;
  if(rows.size()>1200)fail("V4 renderer max 1200 frames per scene; split longer scenes");
 }
 if(turns.empty())fail("No dialogue turns");
 rows.resize(rows.size()+outro);audio.resize(rows.size()*spf,0);if(rows.size()>1200)fail("Frame limit");
 writeWave(out/"dialogue.wav",audio);
 ofstream motion(out/"motion.csv"),audit(out/"expected.csv"),ass(out/"captions.ass"),srt(out/"captions.srt"),meta(out/"timeline.json");
 motion<<"frame,speaker,jaw,width,emotion,gesture,roundness,expression,camera\n"<<fixed<<setprecision(5);
 audit<<"frame,speaker,camera,caption,expression,phone,jaw\n"<<fixed<<setprecision(5);
 for(size_t i=0;i<rows.size();i++){auto&r=rows[i];motion<<i<<","<<r.speaker<<","<<r.jaw<<","<<r.width<<","<<r.emotion<<","<<r.gesture<<","<<r.roundness<<","<<r.expression<<","<<r.camera<<"\n";
  audit<<i<<","<<r.speaker<<","<<r.camera<<","<<r.caption<<","<<r.expression<<","<<r.phone<<","<<r.jaw<<"\n";}
 ass<<"[Script Info]\nScriptType: v4.00+\nPlayResX: "<<width<<"\nPlayResY: "<<height<<"\nWrapStyle: 0\nScaledBorderAndShadow: yes\n[V4+ Styles]\nFormat: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding\n";
 int size=max(18,int(height*.042)),margin=int(width*.055),bottom=int(height*.145);
 auto style=[&](string name,string col){ass<<"Style: "<<name<<",DejaVu Sans,"<<size<<","<<col<<",&H00FFFFFF,&H00151C24,&H80000000,-1,0,0,0,100,100,0,0,1,2.5,0.8,2,"<<margin<<","<<margin<<","<<bottom<<",1\n";};
 style("Actor0","&H0058D7FF");style("Actor1","&H00F3E2A4");
 ass<<"[Events]\nFormat: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text\n";
 meta<<"{\n  \"fps\": "<<fps<<", \"width\": "<<width<<", \"height\": "<<height<<", \"frames\": "<<rows.size()<<", \"sample_rate\": "<<SR<<", \"audio_samples\": "<<audio.size()<<",\n  \"turns\": [\n";
 for(size_t i=0;i<turns.size();i++){auto&t=turns[i];
  // 10-ms ASS ticks: use floor at both boundaries to make cue active on the intended frame, within <10ms.
  int a=t.start*100/fps,b=t.end*100/fps;
  ass<<"Dialogue: 0,"<<timestamp(a,true)<<","<<timestamp(b,true)<<",Actor"<<t.speaker<<",,0,0,0,,"<<clean(t.text)<<"\n";
  srt<<i+1<<"\n"<<timestamp(t.start*1000/fps,false)<<" --> "<<timestamp(t.end*1000/fps,false)<<"\n"<<t.text<<"\n\n";
  meta<<(i?",\n":"")<<"    {\"speaker\": "<<t.speaker<<", \"start_frame\": "<<t.start<<", \"end_frame\": "<<t.end<<", \"expression\": "<<t.expression<<", \"text\": "<<se::quote(t.text)<<"}";
 }
 meta<<"\n  ]\n}\n";
 if(!motion||!audit||!ass||!srt||!meta)fail("Timeline write failed");
 cout<<"Compiled "<<rows.size()<<" frames, "<<turns.size()<<" turns, "<<audio.size()<<" samples at "<<SR<<" Hz\n";
}
void verify(fs::path dir,fs::path benchmark){
 auto j=se::load_json(dir/"timeline.json"),b=se::load_json(benchmark);
 int n=j.req("frames").integer(),fps=j.req("fps").integer();
 auto&frames=b.req("frame_stats").array(),&turns=j.req("turns").array();if(int(frames.size())!=n)fail("Rendered frame count mismatch");
 ifstream f(dir/"expected.csv");string line;getline(f,line);int errors=0,voiced=0,cameraCuts=0,last=-9,closed=0,captions=0,expressed=0;
 for(int i=0;i<n;i++){
  if(!getline(f,line))fail("Missing expected row");replace(line.begin(),line.end(),',',' ');istringstream q(line);int k,sp,cam,c,ex;string phone;float jaw;if(!(q>>k>>sp>>cam>>c>>ex>>phone>>jaw)||k!=i)fail("Invalid audit row");
  auto&r=frames[i];if(r.req("frame").integer()!=i||r.req("camera_actor").integer()!=cam||r.req("speaker").integer()!=sp||r.req("expression").integer()!=ex||abs(r.req("active_jaw").number()-(sp>=0?jaw:0))>.0001)errors++;
  if(cam!=last&&i){cameraCuts++;}last=cam;
  if(sp>=0){voiced++;if(sp!=cam||c<0)errors++;}
  if(silence(phone)||phone=="p"||phone=="b"||phone=="m"){closed++;if(jaw>.001)errors++;}
  int cue=-1;for(size_t a=0;a<turns.size();a++){auto&t=turns[a];if(i>=t.req("start_frame").integer()&&i<t.req("end_frame").integer()){if(cue>=0)errors++;cue=a;if(cam!=t.req("speaker").integer())errors++;if(ex!=t.req("expression").integer())errors++;}}
  if(cue!=c)errors++;if(c>=0)captions++;if(ex)expressed++;
 }
 auto wav=readWave(dir/"dialogue.wav");if(wav.rate!=SR||wav.pcm.size()!=size_t(n)*SR/fps)errors++;
 ofstream r(dir/"qa_report.json");r<<"{\n  \"passed\": "<<(errors?"false":"true")<<", \"errors\": "<<errors<<", \"frames\": "<<n<<", \"voiced_frames\": "<<voiced<<", \"closed_mouth_frames\": "<<closed<<", \"camera_cuts\": "<<cameraCuts<<", \"caption_frames\": "<<captions<<", \"expression_frames\": "<<expressed<<", \"audio_samples\": "<<wav.pcm.size()<<"\n}\n";
 cout<<"QA "<<(errors?"FAIL":"PASS")<<" ("<<errors<<" mismatches), "<<n<<" frames, "<<cameraCuts<<" cuts, "<<voiced<<" voiced frames\n";if(errors)fail("Timeline QA failed");
}
int main(int argc,char**argv){try{
 if(argc!=4){cerr<<"dialogue-sync compile MANIFEST.json NEW_OUTPUT_DIR\ndialogue-sync verify OUTPUT_DIR benchmark.json\n";return 2;}
 string c=argv[1];if(c=="compile")compile(argv[2],argv[3]);else if(c=="verify")verify(argv[2],argv[3]);else fail("Unknown command");return 0;
 }catch(const exception&e){cerr<<"Dialogue: "<<e.what()<<"\n";return 1;}}
