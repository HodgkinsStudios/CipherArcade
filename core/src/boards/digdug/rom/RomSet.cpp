#include "RomSet.h"
#include <algorithm>
#include <cstdio>
#include <dirent.h>
#include <fstream>
#include <sstream>
#include <sys/stat.h>

namespace board_digdug { namespace {
std::string lower(std::string s){for(char&c:s)if(c>='A'&&c<='Z')c=char(c-'A'+'a');return s;}
std::string base(const std::string&p){std::size_t q=p.find_last_of("/\\");return q==std::string::npos?p:p.substr(q+1);}
std::string quote(const std::string&s){std::string o="'";for(char c:s){if(c=='\'')o+="'\\''";else o+=c;}return o+"'";}
bool endsZip(const std::string&s){return s.size()>=4&&lower(s.substr(s.size()-4))==".zip";}
void append(std::vector<u8>&o,const RomFile*f){if(f)o.insert(o.end(),f->data.begin(),f->data.end());}
}

RomSet::RomSet():loaded_(false){}
void RomSet::clear(){loaded_=false;source_.clear();files_.clear();}
const RomFile* RomSet::find(const std::string&n)const{auto i=files_.find(lower(n));return i==files_.end()?0:&i->second;}

bool RomSet::loadMemory(const std::vector<RomMemoryFile>& fs,const std::string&s,std::string&e){clear();for(const auto&f:fs){if(!f.name||(!f.data&&f.size)){e="Invalid embedded ROM entry.";return false;}RomFile r;r.name=base(f.name);r.data.assign(f.data,f.data+f.size);r.crc32=crc32(r.data);files_[lower(r.name)]=r;}loaded_=!files_.empty();source_=s;if(!loaded_)e="Embedded ROM set is empty.";else e.clear();return loaded_;}

bool RomSet::load(const std::string&p,std::string&e){clear();struct stat st;if(stat(p.c_str(),&st)!=0){e="ROM path does not exist: "+p;return false;}bool ok=S_ISDIR(st.st_mode)?loadDirectory(p,e):(endsZip(p)?loadZip(p,e):false);if(!ok&&e.empty())e="Load a Dig Dug ROM directory or .zip file.";if(ok){loaded_=true;source_=p;}return ok;}

bool RomSet::loadDirectory(const std::string&p,std::string&e){DIR*d=opendir(p.c_str());if(!d){e="Unable to open ROM directory.";return false;}for(dirent*de;(de=readdir(d));){if(de->d_name[0]=='.')continue;std::string f=p+"/"+de->d_name;struct stat st;if(stat(f.c_str(),&st)||!S_ISREG(st.st_mode))continue;std::ifstream in(f,std::ios::binary);std::vector<u8>b((std::istreambuf_iterator<char>(in)),{});RomFile r{de->d_name,b,crc32(b)};files_[lower(r.name)]=r;}closedir(d);return !files_.empty();}

bool RomSet::loadZip(const std::string&p,std::string&e){FILE*fp=popen(("unzip -Z1 "+quote(p)+" 2>/dev/null").c_str(),"r");if(!fp){e="Unable to invoke unzip.";return false;}char buf[1024];std::vector<std::string>names;while(fgets(buf,sizeof(buf),fp)){std::string n(buf);while(!n.empty()&&(n.back()=='\n'||n.back()=='\r'))n.pop_back();if(!n.empty()&&n.back()!='/')names.push_back(n);}pclose(fp);for(const auto&n:names){FILE*f=popen(("unzip -p "+quote(p)+" "+quote(n)+" 2>/dev/null").c_str(),"r");if(!f)continue;std::vector<u8>b;unsigned char q[4096];for(;;){size_t z=fread(q,1,sizeof(q),f);b.insert(b.end(),q,q+z);if(z<sizeof(q))break;}int rc=pclose(f);if(rc)continue;RomFile r{base(n),b,crc32(b)};files_[lower(r.name)]=r;}if(files_.empty()){e="ZIP contained no readable files.";return false;}return true;}

bool RomSet::validateCanonicalDigDug(std::string&e)const{
 struct E{const char*n;std::size_t z;u32 c;}; static const E x[]={
 {"136007.109",0x100,0x77245b66u},{"136007.110",0x100,0x7a2815b4u},{"136007.111",0x100,0x00c7c419u},{"136007.112",0x100,0xe9b3e08eu},{"136007.113",0x20,0x4cb9da99u},
 {"dd1.10b",0x1000,0x2cf399c2u},{"dd1.11",0x1000,0x7b383983u},{"dd1.12",0x1000,0xc58252a0u},{"dd1.13",0x1000,0x458499e9u},{"dd1.14",0x1000,0x2829ec99u},{"dd1.15",0x1000,0xe22957c8u},
 {"dd1.7",0x1000,0xa41bce72u},{"dd1.9",0x800,0xf14a6fe1u},{"dd1a.1",0x1000,0xa80ec984u},{"dd1a.2",0x1000,0x559f00bdu},{"dd1a.3",0x1000,0x8cbc6fe1u},{"dd1a.4",0x1000,0xd066f830u},{"dd1a.5",0x1000,0x6687933bu},{"dd1a.6",0x1000,0x843d857fu}};
 for(const auto&v:x){const RomFile*f=find(v.n);if(!f){e=std::string("Missing Dig Dug ROM: ")+v.n;return false;}if(f->data.size()!=v.z||f->crc32!=v.c){std::ostringstream o;o<<v.n<<" does not match canonical Dig Dug rev. 2 (size="<<f->data.size()<<", CRC32=0x"<<std::hex<<f->crc32<<").";e=o.str();return false;}}
 e.clear();return true;
}
std::vector<u8> RomSet::mainProgramROM()const{std::vector<u8>o;append(o,find("dd1a.1"));append(o,find("dd1a.2"));append(o,find("dd1a.3"));append(o,find("dd1a.4"));return o;}
std::vector<u8> RomSet::subProgramROM()const{std::vector<u8>o;append(o,find("dd1a.5"));append(o,find("dd1a.6"));return o;}
std::vector<u8> RomSet::soundProgramROM()const{const RomFile*f=find("dd1.7");return f?f->data:std::vector<u8>();}
std::vector<u8> RomSet::characterROM()const{const RomFile*f=find("dd1.9");return f?f->data:std::vector<u8>();}
std::vector<u8> RomSet::spriteROM()const{std::vector<u8>o;append(o,find("dd1.15"));append(o,find("dd1.14"));append(o,find("dd1.13"));append(o,find("dd1.12"));return o;}
std::vector<u8> RomSet::backgroundROM()const{const RomFile*f=find("dd1.11");return f?f->data:std::vector<u8>();}
std::vector<u8> RomSet::backgroundMapROM()const{const RomFile*f=find("dd1.10b");return f?f->data:std::vector<u8>();}

u32 RomSet::crc32(const std::vector<u8>&d){u32 c=0xffffffffu;for(u8 b:d){c^=b;for(int j=0;j<8;++j)c=(c>>1)^(0xedb88320u&static_cast<u32>(-static_cast<int>(c&1)));}return c^0xffffffffu;}

} // namespace board_digdug
