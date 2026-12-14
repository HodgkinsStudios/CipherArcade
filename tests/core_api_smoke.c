#include <cipherarcade/core.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if(!(x)) { fprintf(stderr,"FAIL line %d: %s (%s)\n",__LINE__,#x,ca_last_error(h)); ca_destroy(h); return 1; } } while(0)
int main(int argc,char** argv){
 ca_machine* h=ca_create(); CHECK(h&&ca_abi_version()==CA_ABI_VERSION&&ca_game_count()==45);
 CHECK(ca_game_id(45)==NULL&&ca_game_name(45)==NULL);
 CHECK(ca_action_name(NULL,0)==NULL&&ca_action_name("invalid",0)==NULL&&ca_action_name("pacman",9)==NULL);
 for(size_t i=0;i<ca_game_count();++i){CHECK(ca_game_id(i)&&ca_game_name(i));for(unsigned a=0;a<9;a++)CHECK(ca_action_name(ca_game_id(i),a));}
 ca_video v;ca_audio a; CHECK(ca_step(h)==CA_NOT_LOADED&&ca_reset(h)==CA_NOT_LOADED&&ca_get_video(h,&v)==CA_NOT_LOADED&&ca_get_audio(h,&a)==CA_NOT_LOADED);
 CHECK(ca_load(h,NULL,NULL)==CA_INVALID_ARGUMENT&&ca_load(NULL,"missing",NULL)==CA_INVALID_ARGUMENT);
 CHECK(ca_load(h,"/nonexistent/cipherarcade-test.zip",NULL)!=CA_OK&&strlen(ca_last_error(h))>0);
 CHECK(ca_loaded_game_id(h)==NULL);ca_unload(h);
 if(argc>=2){unsigned passed=0,persistence=0;for(size_t i=0;i<ca_game_count();i++){
  const char* id=ca_game_id(i);char path[4096];CHECK(snprintf(path,sizeof path,"%s/%s.zip",argv[1],id)<(int)sizeof path);
  const char* identified=NULL;CHECK(ca_identify(h,path,&identified)==CA_OK&&identified&&!strcmp(identified,id));
  CHECK(ca_load(h,path,id)==CA_OK);CHECK(!strcmp(ca_loaded_game_id(h),id));
  CHECK(ca_load(h,path,"wrong-game")!=CA_OK&&!strcmp(ca_loaded_game_id(h),id));
  CHECK(ca_load(h,"/nonexistent/cipherarcade-test.zip",NULL)!=CA_OK&&!strcmp(ca_loaded_game_id(h),id));
  size_t samples=0;for(int frame=0;frame<120;frame++){
   ca_controls p[2]={{0}};p[0].buttons=(frame>=10&&frame<18?1u<<CA_COIN:0)|(frame>=30&&frame<40?1u<<CA_START:0)|(frame%8<4?1u<<CA_FIRE:0);
   CHECK(ca_set_input(h,p)==CA_OK&&ca_step(h)==CA_OK);
   CHECK(ca_get_video(h,&v)==CA_OK&&v.pixels&&v.width>0&&v.height>0&&v.display_width>0&&v.display_height>0&&v.refresh_hz>0&&v.pixel_count==(size_t)v.width*v.height);
   if(!strcmp(id,"flicky")||!strcmp(id,"mariobros"))CHECK(v.display_width==4&&v.display_height==3);if(!strcmp(id,"xevious"))CHECK(v.display_width==3&&v.display_height==4);
   CHECK(ca_get_audio(h,&a)==CA_OK&&a.channels>0&&a.sample_rate>0&&a.sample_count%(size_t)a.channels==0&&(!a.sample_count||a.samples));samples+=a.sample_count;
  }CHECK(samples>0&&ca_reset(h)==CA_OK&&ca_set_input(h,NULL)==CA_OK&&ca_step(h)==CA_OK);
  if(argc>=3&&ca_has_persistence(h)){
   char one[4096],two[4096];CHECK(snprintf(one,sizeof one,"%s/%s.capi.bin",argv[2],id)<(int)sizeof one);CHECK(snprintf(two,sizeof two,"%s/%s.capi.roundtrip.bin",argv[2],id)<(int)sizeof two);
   CHECK(ca_save_persistent(h,one)==CA_OK&&ca_load_persistent(h,one)==CA_OK&&ca_save_persistent(h,two)==CA_OK);
   FILE* f=fopen(one,"rb"),*g=fopen(two,"rb");CHECK(f&&g);int c,d;size_t count=0;do{c=fgetc(f);d=fgetc(g);CHECK(c==d);if(c!=EOF)count++;}while(c!=EOF);CHECK(count>0&&!ferror(f)&&!ferror(g));fclose(f);fclose(g);remove(one);remove(two);persistence++;
  }
  printf("%s C ABI PASS\n",id);fflush(stdout);passed++;
 }CHECK(passed==45);if(argc>=3){CHECK(persistence==10);printf("%u/10 C ABI persistence round trips PASS\n",persistence);}}
 ca_unload(h);CHECK(ca_loaded_game_id(h)==NULL&&ca_step(h)==CA_NOT_LOADED);ca_destroy(h);puts("C ABI smoke PASS");return 0;
}
