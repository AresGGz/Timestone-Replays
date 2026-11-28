#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <stdarg.h>
#include <assert.h>
#include "v6.c"
volatile u8 active; volatile u32 takeover,speed; char selected[520],directory[260]; volatile u64 record_handle;
volatile u32 phase=5,*phasep=&phase; volatile u8 spec=0,enabled=1,online=0,pausevar=0,*specp=&spec,*enabledp=&enabled,*onlinep=&online,*pausep=&pausevar;
static u8 team[32],lobby[0x600];static u8 *tp=team,*lp=lobby;u8 **teamp=&tp,**lobbyp=&lp;char *localname="Test local",*remotename="Test remote";
const char *native_labels[5]={"SEARCH LOBBY","CREATE LOBBY","TEAM SETUP","SETTINGS","MAIN MENU"},*native_desc[5]={"a","b","c","d","e"};
void logger(const char *fmt,...){va_list ap;va_start(ap,fmt);vprintf(fmt,ap);va_end(ap);}
static void norm(char *d,const char *p){while(*p){*d++=*p=='\\'?'/':*p;p++;}*d=0;}
static DIR *dir;static char root[520];
static int next(u64 h,void *ptr){(void)h;struct dirent *e;while((e=readdir(dir))){char p[1024];struct stat st;size_t n=strlen(e->d_name);if(n<4||strcmp(e->d_name+n-4,".tsr"))continue;snprintf(p,sizeof p,"%s/%s",root,e->d_name);if(stat(p,&st))continue;memset(ptr,0,320);*(u32*)((char*)ptr+32)=st.st_size;strcpy((char*)ptr+44,e->d_name);return 1;}return 0;}
static u64 first(const char*p,void*ptr){norm(root,p);char *last=strrchr(root,'/');*last=0;dir=opendir(root);if(!dir)return ~0ULL;if(!next(1,ptr)){closedir(dir);return ~0ULL;}return 1;}
static int closefind(u64 h){(void)h;return !closedir(dir);}
static u64 openf(const char*p,u32 access,u32 sh,void*a,u32 mode,u32 flags,void*t){(void)sh;(void)a;(void)mode;(void)flags;(void)t;char b[520];norm(b,p);FILE*f=fopen(b,access==0x40000000?"wb":"rb");return f?(u64)(uintptr_t)f:~0ULL;}
static int readf(u64 h,void*p,u32 n,u32*nr,void*t){(void)t;*nr=fread(p,1,n,(FILE*)(uintptr_t)h);return !ferror((FILE*)(uintptr_t)h);}
static int writef(u64 h,const void*p,u32 n,u32*nr,void*t){(void)t;*nr=fwrite(p,1,n,(FILE*)(uintptr_t)h);return *nr==n;}
static int closef(u64 h){return !fclose((FILE*)(uintptr_t)h);}
static int mv(const char*a,const char*b,u32 flags){(void)flags;char x[520],y[520];norm(x,a);norm(y,b);if(!access(y,F_OK))return 0;return !rename(x,y);}
static int del(const char*a){char x[520];norm(x,a);return !unlink(x);}
static u32 attr(const char*a){char x[520];norm(x,a);return access(x,F_OK)?~0u:0x80;}
static u64 timefake(void){return 10000;}
int (*snprint)(char*,usize,const char*,...)=(void*)snprintf;u64 (*findfirst)(const char*,void*)=first;int (*findnext)(u64,void*)=next;int (*findclose)(u64)=closefind;
u64 (*createfile)(const char*,u32,u32,void*,u32,u32,void*)=openf;int (*readfile)(u64,void*,u32,u32*,void*)=readf;int (*writefile)(u64,const void*,u32,u32*,void*)=writef;int (*closefile)(u64)=closef;
int (*movefile)(const char*,const char*,u32)=mv;int (*deletefile)(const char*)=del;u32 (*attributes)(const char*)=attr;u64 (*clockms)(void)=timefake;
void native_input(u8*p,u8*k){int*i=(int*)(p+0x580);if(k[0])*i=(*i+5)%6;if(k[1])*i=(*i+1)%6;}
const char *native_render(void*a,void*b){return "original";}
int main(int argc,char**argv){assert(argc==2);strcpy(directory,argv[1]);init_menu();assert(!strcmp(menu_labels[4],"REPLAYS")&&!strcmp(menu_labels[5],"MAIN MENU"));phase=0;u8 keys_[6]={0};*(int*)(lobby+0x580)=3;keys_[1]=1;menu_input(lobby,keys_);assert(*(int*)(lobby+0x580)==4);memset(keys_,0,6);keys_[4]=1;menu_input(lobby,keys_);assert(library_open&&count==2);printf("Library: %d validated replays, %u and %u frames\n",count,frames[0],frames[1]);char original[520],meta[520];assert(path_for(original,0));record_handle=1;phase=5;record_path(original);try_names();assert(name_saved);names_read(original,replay_names);assert(!strcmp(replay_names[0],localname)&&!strcmp(replay_names[1],remotename));phase=0;start_rename();strcpy(renamebuf,"test-renamed");rename_selected();assert(!strcmp(status,"Replay renamed."));assert(attributes(original)==~0u);scan();for(selection=0;selection<count;selection++)if(!strcmp(files[selection],"test-renamed.tsr"))break;assert(selection<count);assert(path_for(original,selection));names_read(original,replay_names);assert(!strcmp(replay_names[1],remotename));start_rename();strcpy(renamebuf,"../bad");rename_selected();assert(!strcmp(status,"Invalid filename."));dialog=0;choose(selection);assert(request&&consume());assert(!strcmp(selected,original));delete_selected();assert(!strcmp(status,"Replay deleted.")&&count==1);assert(pathcat(meta,original,".names")&&attributes(meta)==~0u);puts("PASS: 6th menu, list, metadata roundtrip, rename with sidecar, traversal rejection, selection/play dispatch, delete with sidecar");return 0;}
