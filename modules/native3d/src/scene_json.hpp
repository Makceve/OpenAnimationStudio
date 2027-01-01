#pragma once
#include <bits/stdc++.h>
namespace se {
struct Json{
 enum Tag{NUL,BOOL,NUM,STR,ARR,OBJ};Tag tag=NUL;bool b=false;double num=0;std::string s;std::vector<Json> a;std::map<std::string,Json,std::less<>> o;
 Json()=default;Json(double n):tag(NUM),num(n){} Json(bool v):tag(BOOL),b(v){} Json(const char*v):tag(STR),s(v){} Json(std::string v):tag(STR),s(std::move(v)){} Json(std::initializer_list<Json>x):tag(ARR),a(x){}
 bool has(std::string_view k)const{return tag==OBJ&&o.find(k)!=o.end();}
 const Json& get(std::string_view k)const{static const Json nil;auto i=o.find(k);return tag==OBJ&&i!=o.end()?i->second:nil;}
 const Json& req(std::string_view k)const{if(!has(k))throw std::runtime_error("Missing JSON key: "+std::string(k));return get(k);}
 std::string str(std::string d="")const{if(tag==NUL)return d;if(tag!=STR)throw std::runtime_error("Expected JSON string");return s;}
 double number(double d=0)const{if(tag==NUL)return d;if(tag!=NUM)throw std::runtime_error("Expected JSON number");return num;}
 int integer(int d=0)const{double n=number(d);if(n!=std::floor(n)||n<INT_MIN||n>INT_MAX)throw std::runtime_error("Expected finite integer");return int(n);}
 bool boolean(bool d=false)const{if(tag==NUL)return d;if(tag!=BOOL)throw std::runtime_error("Expected JSON boolean");return b;}
 const std::vector<Json>& array()const{if(tag!=ARR)throw std::runtime_error("Expected JSON array");return a;}
};
inline void utf8(std::string&r,unsigned u){if(u<=127)r+=char(u);else if(u<=2047){r+=char(192|(u>>6));r+=char(128|(u&63));}else if(u<=65535){r+=char(224|(u>>12));r+=char(128|((u>>6)&63));r+=char(128|(u&63));}else{r+=char(240|(u>>18));r+=char(128|((u>>12)&63));r+=char(128|((u>>6)&63));r+=char(128|(u&63));}}
struct Parser{std::string_view v;size_t p=0;[[noreturn]]void fail(const char*m){throw std::runtime_error(std::string("JSON ")+m+" at "+std::to_string(p));}void ws(){while(p<v.size()&&(v[p]==' '||v[p]=='\r'||v[p]=='\n'||v[p]=='\t'))p++;}bool eat(char c){ws();if(p<v.size()&&v[p]==c){p++;return true;}return false;}unsigned hex(){unsigned n=0;for(int i=0;i<4;i++){if(p>=v.size())fail("bad escape");char c=v[p++];int a=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:-1;if(a<0)fail("bad hex");n=n*16+a;}return n;}
 std::string string(){if(!eat('"'))fail("expected string");std::string r;while(p<v.size()){char c=v[p++];if(c=='"')return r;if((unsigned char)c<32)fail("control in string");if(c!='\\'){r+=c;continue;}if(p==v.size())fail("escape EOF");switch(c=v[p++]){case '"':case '\\':case '/':r+=c;break;case 'n':r+='\n';break;case 'r':r+='\r';break;case 't':r+='\t';break;case 'b':r+='\b';break;case 'f':r+='\f';break;case 'u':{unsigned u=hex();if(u>=0xd800&&u<=0xdbff){if(p+2>v.size()||v.substr(p,2)!="\\u")fail("invalid surrogate");p+=2;unsigned l=hex();if(l<0xdc00||l>0xdfff)fail("invalid surrogate");u=0x10000+((u-0xd800)<<10)+(l-0xdc00);}else if(u>=0xdc00&&u<=0xdfff)fail("unpaired surrogate");utf8(r,u);break;}default:fail("escape");}}fail("unterminated string");}
 Json parse(int depth=0){if(depth>100)fail("nesting");ws();if(p>=v.size())fail("EOF");char c=v[p];if(c=='"')return Json(string());if(c=='{'){p++;Json j;j.tag=Json::OBJ;if(eat('}'))return j;do{auto k=string();if(!eat(':'))fail("colon");auto x=parse(depth+1);if(!j.o.emplace(std::move(k),std::move(x)).second)fail("duplicate key");if(eat('}'))return j;}while(eat(','));fail("object");}if(c=='['){p++;Json j;j.tag=Json::ARR;if(eat(']'))return j;do{j.a.push_back(parse(depth+1));if(eat(']'))return j;}while(eat(','));fail("array");}
  for(auto k:{"true","false","null"})if(v.substr(p,strlen(k))==k){p+=strlen(k);if(k[0]=='n')return {};return Json(k[0]=='t');}
  size_t start=p;if(c=='-')p++;if(p>=v.size()||!isdigit((unsigned char)v[p]))fail("number");if(v[p]=='0')p++;else while(p<v.size()&&isdigit((unsigned char)v[p]))p++;if(p<v.size()&&v[p]=='.'){p++;if(p==v.size()||!isdigit((unsigned char)v[p]))fail("decimal");while(p<v.size()&&isdigit((unsigned char)v[p]))p++;}if(p<v.size()&&(v[p]=='e'||v[p]=='E')){p++;if(p<v.size()&&(v[p]=='+'||v[p]=='-'))p++;if(p==v.size()||!isdigit((unsigned char)v[p]))fail("exponent");while(p<v.size()&&isdigit((unsigned char)v[p]))p++;}std::string q(v.substr(start,p-start));char*end=nullptr;double n=strtod(q.c_str(),&end);if(!std::isfinite(n)||*end)fail("invalid number");return Json(n);
 }
};
inline Json decode(const std::string&s){Parser p{s};auto j=p.parse();p.ws();if(p.p!=s.size())p.fail("trailing content");return j;}
inline std::string read_text(const std::filesystem::path&p,size_t max=256ull<<20){std::ifstream f(p,std::ios::binary|std::ios::ate);if(!f)throw std::runtime_error("Cannot read "+p.string());auto n=f.tellg();if(n<0||(uint64_t)n>max)throw std::runtime_error("File too big: "+p.string());std::string s(size_t(n),'\0');f.seekg(0);f.read(s.data(),n);if(!f)throw std::runtime_error("Read failed");return s;}
inline Json load_json(const std::filesystem::path&p){return decode(read_text(p));}
inline std::string quote(std::string_view v){std::string s="\"";for(unsigned char c:v){if(c=='"'||c=='\\'){s+='\\';s+=c;}else if(c=='\n')s+="\\n";else if(c=='\r')s+="\\r";else if(c=='\t')s+="\\t";else if(c<32){char b[8];snprintf(b,sizeof b,"\\u%04x",c);s+=b;}else s+=c;}return s+"\"";}
}
