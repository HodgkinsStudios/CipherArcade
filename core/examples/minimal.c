#include <cipherarcade/core.h>
#include <stdio.h>
#include <string.h>
int main(int argc,char** argv){
 if(ca_abi_version()!=CA_ABI_VERSION){fputs("Incompatible core ABI\n",stderr);return 1;}
 if(argc==2&&!strcmp(argv[1],"--list")){for(size_t i=0;i<ca_game_count();i++)printf("%s\t%s\n",ca_game_id(i),ca_game_name(i));return 0;}
 if(argc!=2){fprintf(stderr,"Usage: %s --list | ROM.zip\n",argv[0]);return 2;}
 ca_machine* m=ca_create();if(!m)return 1;
 if(ca_load(m,argv[1],NULL)!=CA_OK)goto error;
 for(int i=0;i<120;i++){
  ca_controls p[2]={{0}};if(i>=30&&i<35)p[0].buttons=1u<<CA_COIN;
  if(ca_set_input(m,p)!=CA_OK||ca_step(m)!=CA_OK)goto error;
 }
 ca_video v;ca_audio a;
 if(ca_get_video(m,&v)!=CA_OK||ca_get_audio(m,&a)!=CA_OK)goto error;
 printf("%s: %d x %d, %.3f Hz; PCM %d Hz, %d channel(s), %zu samples\n",ca_loaded_game_id(m),v.width,v.height,v.refresh_hz,a.sample_rate,a.channels,a.sample_count);
 ca_destroy(m);return 0;
 error: fprintf(stderr,"Core error: %s\n",ca_last_error(m));ca_destroy(m);return 1;
}
