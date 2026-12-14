#include "arcade.hpp"
#include <archive.h>
#include <archive_entry.h>
#include <openssl/evp.h>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <set>
namespace arcade {
const std::vector<Game> games={
#include "games.inc"
};
struct Chip{std::string name;size_t size;std::string hash;};
static const std::map<std::string,std::vector<Chip>> manifests={
#include "manifests.inc"
};
static std::string hash(const Bytes& b){unsigned char out[EVP_MAX_MD_SIZE];unsigned n=0;if(!EVP_Digest(b.data(),b.size(),out,&n,EVP_sha256(),nullptr))throw std::runtime_error("SHA-256 failed");std::string h;const char* hex="0123456789abcdef";for(unsigned i=0;i<n;i++){h+=hex[out[i]>>4];h+=hex[out[i]&15];}return h;}
Match verify(const std::string& path){constexpr size_t maxFile=64*1024*1024,maxTotal=256*1024*1024;size_t total=0,count=0;std::map<std::string,Bytes> data;auto put=[&](Bytes b){if(++count>4096||b.size()>maxFile||b.size()>maxTotal-total)throw std::runtime_error("Archive exceeds safety limits");total+=b.size();auto h=hash(b);data.emplace(std::move(h),std::move(b));};
namespace fs=std::filesystem;
if(fs::is_directory(path)){for(auto& e:fs::recursive_directory_iterator(path)){if(e.is_symlink()||!e.is_regular_file())continue;if(e.file_size()>maxFile)throw std::runtime_error("File too large");std::ifstream f(e.path(),std::ios::binary);if(!f)throw std::runtime_error("Cannot read file");Bytes b((std::istreambuf_iterator<char>(f)),{});if(f.bad())throw std::runtime_error("Read error");put(std::move(b));}}
else {std::unique_ptr<archive,decltype(&archive_read_free)> a(archive_read_new(),archive_read_free);if(!a)throw std::runtime_error("Archive allocation failed");archive_read_support_filter_all(a.get());archive_read_support_format_zip(a.get());archive_read_support_format_7zip(a.get());if(archive_read_open_filename(a.get(),path.c_str(),65536)!=ARCHIVE_OK)throw std::runtime_error("Cannot open ZIP/7z archive");archive_entry* e;int r;while((r=archive_read_next_header(a.get(),&e))==ARCHIVE_OK){if(archive_entry_filetype(e)!=AE_IFREG){archive_read_data_skip(a.get());continue;}if(archive_entry_size(e)>static_cast<la_int64_t>(maxFile))throw std::runtime_error("Entry too large");Bytes b;unsigned char buf[16384];la_ssize_t n;while((n=archive_read_data(a.get(),buf,sizeof buf))>0){if(b.size()+n>maxFile||b.size()+n>maxTotal-total)throw std::runtime_error("Archive exceeds safety limits");b.insert(b.end(),buf,buf+n);}if(n<0)throw std::runtime_error("Corrupt/encrypted archive");put(std::move(b));}if(r!=ARCHIVE_EOF)throw std::runtime_error("Corrupt archive header");}
std::vector<std::string> found;for(auto& [id,chips]:manifests){bool ok=true;for(auto& c:chips){auto i=data.find(c.hash);if(i==data.end()||i->second.size()!=c.size){ok=false;break;}}if(ok)found.push_back(id);}if(found.empty())throw std::runtime_error("Unsupported or incomplete arcade ROM set");if(found.size()!=1)throw std::runtime_error("Archive contains multiple supported arcade ROM sets");Match m;m.id=found.front();for(auto& c:manifests.at(m.id))m.roms.emplace(c.name,data.at(c.hash));return m;}
}
