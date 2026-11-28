#define _GNU_SOURCE
#include <sys/mman.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <stdlib.h>
#define MS __attribute__((ms_abi))
static const char *exe; static char calls[2][300], logline[500]; static int n, init, logs; static unsigned attr, err;
static void MS init_stub(void){init++;}
static unsigned MS get_module(void *mod,char *buf,unsigned cap){assert(!mod && cap==260 && init); unsigned l=strlen(exe); if(l>=cap)return cap; memcpy(buf,exe,l+1);return l;}
static int MS mkdir_stub(const char *s,void *sec){assert(!sec && n<2);strcpy(calls[n++],s);return attr==16;}
static unsigned MS attr_stub(const char *s){assert(n==2 && !strcmp(s,calls[1]));return attr;}
static unsigned MS err_stub(void){return err;}
static void MS log_stub(const char *fmt,const char *path,unsigned e){logs++; if(strstr(fmt,"%s"))snprintf(logline,sizeof(logline),fmt,path,e);else snprintf(logline,sizeof(logline),"%s",fmt);}
static void jump(unsigned char *p,void *fn){p[0]=0x48;p[1]=0xb8;memcpy(p+2,&fn,8);p[10]=0xff;p[11]=0xe0;}
static void iat(unsigned char *p,void *fn){memcpy(p,&fn,8);}
static void check(const char *name,const char *path,const char *expected,unsigned a,unsigned e,const char *msg,int lc){
 unsigned char *m=mmap(NULL,0x942000,PROT_READ|PROT_WRITE|PROT_EXEC,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);assert(m!=MAP_FAILED);
 FILE *f=fopen("/mnt/data/Timestone.asi","rb");assert(f);fseek(f,0x3cc600,SEEK_SET);assert(fread(m+0x940600,1,1256,f)==1256);fclose(f);
 jump(m+0xdd50,init_stub);jump(m+0x5000,log_stub);iat(m+0x915448,get_module);iat(m+0x9152f8,mkdir_stub);iat(m+0x915418,attr_stub);iat(m+0x915438,err_stub);
 exe=path;attr=a;err=e;n=init=logs=0;memset(logline,0,sizeof(logline));
 ((void (MS *)(void))(m+0x940600))();
 assert(init==1 && n==2 && logs==lc);assert(!strcmp(calls[1],expected));assert(strstr(logline,msg));
 assert(!strcmp((char*)m+0x940944,expected));char prefix[200];snprintf(prefix,sizeof(prefix),"%s\\Ares_",expected);assert(!strcmp((char*)m+0x940a48,prefix));char parent[300];strcpy(parent,expected);*strrchr(parent,'\\')=0;assert(!strcmp(calls[0],parent));
 printf("PASS %s: %s\n",name,logline);munmap(m,0x942000);
}
int main(){const char *p="C:\\Program Files (x86)\\Steam\\steamapps\\common\\ULTIMATE MARVEL VS. CAPCOM 3 Timestone\\umvc3.exe";const char *d="C:\\Program Files (x86)\\Steam\\steamapps\\common\\ULTIMATE MARVEL VS. CAPCOM 3 Timestone\\Timestone\\replays";check("normal/existing",p,d,16,0,"ready",1);check("denied",p,d,-1,5,"error 5",1);check("file collision",p,d,32,0,"error 267",1);check("no path","","Timestone\\replays",16,0,"ready",2);char longp[300];memset(longp,'x',sizeof(longp));longp[0]='C';longp[1]=':';longp[2]='\\';strcpy(longp+130,"\\umvc3.exe");check("long path fallback",longp,"Timestone\\replays",16,0,"ready",2);}
