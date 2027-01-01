// Native bounded CPU render scheduler. CSV layouts, no shell interpolation.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
#include <stdexcept>
#include <set>
#include <regex>
#include <spawn.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <cerrno>
using namespace std;namespace fs=std::filesystem;
extern char **environ;
using Clock=chrono::steady_clock;
struct Job{string id,layout;int frames,w,h,fps;};
struct Result{bool ok=false;double seconds=0;string error;};
int status(pid_t p){int s=0;while(waitpid(p,&s,0)<0){if(errno!=EINTR)return 1;}return WIFEXITED(s)?WEXITSTATUS(s):1;}
pid_t launch(vector<string> args,int in,int out,int err,int close1=-1,int close2=-1){
 vector<char*> av;for(auto&a:args)av.push_back(a.data());av.push_back(nullptr);
 posix_spawn_file_actions_t a;posix_spawn_file_actions_init(&a);
 if(in>=0)posix_spawn_file_actions_adddup2(&a,in,STDIN_FILENO);
 if(out>=0)posix_spawn_file_actions_adddup2(&a,out,STDOUT_FILENO);
 if(err>=0)posix_spawn_file_actions_adddup2(&a,err,STDERR_FILENO);
 for(int fd:{close1,close2})if(fd>=3)posix_spawn_file_actions_addclose(&a,fd);
 pid_t p;int rc=posix_spawnp(&p,av[0],&a,nullptr,av.data(),environ);posix_spawn_file_actions_destroy(&a);
 if(rc)throw runtime_error("spawn failed: "+args[0]);return p;
}
string capture(vector<string> args,int log){
 int f[2];if(pipe2(f,O_CLOEXEC))throw runtime_error("QA pipe failed");
 pid_t p;try{p=launch(move(args),-1,f[1],log,f[0],f[1]);}catch(...){close(f[0]);close(f[1]);throw;}close(f[1]);string data;char b[1024];ssize_t n;
 while((n=read(f[0],b,sizeof(b)))>0){data.append(b,n);if(data.size()>65536){close(f[0]);status(p);throw runtime_error("QA output excessive");}}
 close(f[0]);if(status(p))throw runtime_error("ffprobe failed");return data;
}
Result run(const Job&j,const fs::path&renderer,const fs::path&root,int threads){
 auto start=Clock::now();Result r;auto dest=root/j.id;fs::create_directories(dest);
 auto temp=dest/"pending.mp4";int log=open((dest/"job.log").c_str(),O_CREAT|O_WRONLY|O_TRUNC|O_CLOEXEC,0644);
 if(log<0){r.error="log open failed";return r;}
 try{
  int p[2];if(pipe2(p,O_CLOEXEC))throw runtime_error("pipe failed");
  vector<string> a={renderer.string(),"--layout",j.layout,"--mode","temporal","--width",to_string(j.w),"--height",to_string(j.h),"--frames",to_string(j.frames),"--threads",to_string(threads),"--spp","8","--gi","1","--denoise","2","--grid","3","--export","0","--rgb-stream","1","--out",dest.string()};
  vector<string> b={"ffmpeg","-hide_banner","-loglevel","error","-y","-threads","1","-filter_threads","1","-f","rawvideo","-pix_fmt","rgb24","-s",to_string(j.w)+"x"+to_string(j.h),"-r",to_string(j.fps),"-i","pipe:0","-c:v","libx264","-threads","1","-preset","ultrafast","-crf","20","-pix_fmt","yuv420p",temp.string()};
  pid_t ff=-1,render=-1;try{ff=launch(b,p[0],log,log,p[0],p[1]);render=launch(a,-1,p[1],log,p[0],p[1]);}catch(...){close(p[0]);close(p[1]);if(ff>0)status(ff);throw;}
  close(p[0]);close(p[1]);int rs=status(render),es=status(ff);if(rs||es)throw runtime_error("render or encode failed");
  string got=capture({"ffprobe","-v","error","-threads","1","-select_streams","v:0","-count_frames","-show_entries","stream=width,height,r_frame_rate,nb_read_frames","-of","csv=p=0",temp.string()},log);
  string expected=to_string(j.w)+","+to_string(j.h)+","+to_string(j.fps)+"/1,"+to_string(j.frames);
  while(!got.empty()&&(got.back()=='\n'||got.back()=='\r'))got.pop_back();
  if(got!=expected)throw runtime_error("decoded frame count/resolution/FPS mismatch");
  fs::rename(temp,dest/"video.mp4");r.ok=true;
 }catch(const exception&e){r.error=e.what();fs::remove(temp);}
 close(log);r.seconds=chrono::duration<double>(Clock::now()-start).count();return r;
}
int main(int argc,char**argv){try{
 if(argc<3||argc>6){cerr<<"Usage: scene-batch MANIFEST.csv NEW_OUTPUT_DIR [CPU_budget=8] [max_workers=4] [RAM_budget_MB=2048]\n";return 2;}
 int cpu=argc>3?stoi(argv[3]):8,workers=argc>4?stoi(argv[4]):4,ram=argc>5?stoi(argv[5]):2048;
 if(cpu<2||cpu>256||workers<1||workers>100||ram<256)throw runtime_error("Invalid resource limits");
 auto manifest=fs::absolute(argv[1]),root=fs::absolute(argv[2]);ifstream f(manifest);
 string line;if(!getline(f,line)||line!="id,layout,frames,width,height,fps")throw runtime_error("Invalid manifest header");
 vector<Job>jobs;set<string>ids;int largest=256;
 while(getline(f,line)){if(line.empty())continue;replace(line.begin(),line.end(),',',' ');istringstream q(line);Job j;string extra;if(!(q>>j.id>>j.layout>>j.frames>>j.w>>j.h>>j.fps)||(q>>extra)||!regex_match(j.id,regex("[A-Za-z0-9_-]{1,64}"))||!ids.insert(j.id).second||j.frames<1||j.frames>1200||j.w<64||j.w>4096||j.h<64||j.h>4096||j.w%2||j.h%2||j.fps<1||j.fps>240)throw runtime_error("Invalid manifest row");
  j.layout=fs::absolute(manifest.parent_path()/j.layout).string();if(!fs::is_regular_file(j.layout))throw runtime_error("Missing layout "+j.layout);
  largest=max(largest,256+int(100ll*j.w*j.h/(1024*1024)));jobs.push_back(j);if(jobs.size()>10000)throw runtime_error("Too many jobs");
 }
 if(jobs.empty())throw runtime_error("No jobs");
 if(fs::exists(root))throw runtime_error("Use a new output directory; previous videos not overwritten");
 if(ram<largest)throw runtime_error("Estimated job exceeds RAM budget");
 int concurrency=min({workers,cpu/2,ram/largest,(int)jobs.size()});int threads=max(1,cpu/concurrency-1);
 fs::create_directories(root);auto renderer=fs::read_symlink("/proc/self/exe").parent_path()/"sceneforge";
 vector<Result> results(jobs.size());atomic<size_t> next{0},done{0};auto start=Clock::now();vector<thread>pool;
 cerr<<"Jobs "<<jobs.size()<<", concurrent "<<concurrency<<", render threads/job "<<threads<<", estimated memory/job "<<largest<<" MB\n";
 for(int k=0;k<concurrency;k++)pool.emplace_back([&]{for(;;){size_t i=next.fetch_add(1);if(i>=jobs.size())break;try{results[i]=run(jobs[i],renderer,root,threads);}catch(const exception&e){results[i].error=e.what();}auto n=++done;cerr<<"Completed "<<n<<"/"<<jobs.size()<<"\n";}});
 for(auto&t:pool)t.join();
 double elapsed=chrono::duration<double>(Clock::now()-start).count();int pass=0;ofstream report(root/"batch_report.csv");report<<"id,passed,seconds,error\n";
 for(size_t i=0;i<jobs.size();i++){auto&r=results[i];pass+=r.ok;replace(r.error.begin(),r.error.end(),',',';');report<<jobs[i].id<<","<<r.ok<<","<<r.seconds<<","<<r.error<<"\n";}
 ofstream summary(root/"summary.txt");summary<<"passed="<<pass<<"\nrequested="<<jobs.size()<<"\nconcurrent="<<concurrency<<"\nthreads_per_job="<<threads<<"\nelapsed_seconds="<<elapsed<<"\n";
 cout<<pass<<"/"<<jobs.size()<<" passed in "<<elapsed<<"s\n";return pass==(int)jobs.size()?0:1;
 }catch(const exception&e){cerr<<"SceneBatch: "<<e.what()<<"\n";return 1;}}
