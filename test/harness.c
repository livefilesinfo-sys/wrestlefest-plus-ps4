// headless libretro harness: h core.so rom frames script outdir
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <dlfcn.h>
#include <time.h>
#include "libretro.h"
static int fmt=0,frame,W,H;static char*out;static const char*script;static FILE*wav;static long asum,an;static int peak;
static uint16_t btn[4];static int shot;static int verbose;
static void lg(enum retro_log_level l,const char*f,...){if(l<RETRO_LOG_INFO&&!verbose)return;va_list a;va_start(a,f);vprintf(f,a);va_end(a);}
static struct{char k[96],v[96];}op[400];static int nop;
static bool env(unsigned c,void*d){switch(c){
case RETRO_ENVIRONMENT_GET_CORE_OPTIONS_VERSION:*(unsigned*)d=1;return 1;
case RETRO_ENVIRONMENT_SET_CORE_OPTIONS_INTL:case RETRO_ENVIRONMENT_SET_CORE_OPTIONS:{const struct retro_core_option_definition*o=c==RETRO_ENVIRONMENT_SET_CORE_OPTIONS?d:((struct retro_core_options_intl*)d)->us;for(nop=0;o->key&&nop<400;o++,nop++){snprintf(op[nop].k,96,"%s",o->key);snprintf(op[nop].v,96,"%s",o->default_value?o->default_value:o->values[0].value);}printf("options v1: %d\n",nop);return 1;}
case RETRO_ENVIRONMENT_SET_VARIABLES:{nop=0;for(const struct retro_variable*r=d;r->key&&nop<400;r++){const char*q=strchr(r->value,';');if(!q)continue;q+=2;const char*e=strchr(q,'|');int n=e?e-q:(int)strlen(q);snprintf(op[nop].k,96,"%s",r->key);snprintf(op[nop].v,96,"%.*s",n,q);const char*o=getenv(r->key);if(o)snprintf(op[nop].v,96,"%s",o);if(getenv("OPTS"))printf("opt %s=%s\n",op[nop].k,op[nop].v);nop++;}return 1;}
case RETRO_ENVIRONMENT_GET_VARIABLE:{struct retro_variable*r=d;for(int i=0;i<nop;i++)if(!strcmp(op[i].k,r->key)){r->value=op[i].v;return 1;}r->value=0;return 0;}
case RETRO_ENVIRONMENT_GET_LOG_INTERFACE:((struct retro_log_callback*)d)->log=lg;return 1;
case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:fmt=*(int*)d;return 1;
case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:*(const char**)d=out;return 1;
case RETRO_ENVIRONMENT_SET_GEOMETRY:{struct retro_game_geometry*g=d;printf("[%d] geometry %ux%u aspect %.3f\n",frame,g->base_width,g->base_height,g->aspect_ratio);return 1;}
case RETRO_ENVIRONMENT_SET_SYSTEM_AV_INFO:{printf("[%d] av info fps %.4f\n",frame,((struct retro_system_av_info*)d)->timing.fps);return 1;}
case RETRO_ENVIRONMENT_SHUTDOWN:printf("SHUTDOWN\n");exit(3);
case RETRO_ENVIRONMENT_SET_MESSAGE:printf("MSG %s\n",((struct retro_message*)d)->msg);return 1;}return 0;}
static int dup,dups,onl=-1;static void vid(const void*d,unsigned w,unsigned h,size_t p){if(!d){dup=1;dups++;}W=w;H=h;if(!shot||!d)return;char n[300];sprintf(n,"%s/f%06d.ppm",out,frame);FILE*f=fopen(n,"wb");fprintf(f,"P6\n%u %u\n255\n",w,h);
for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){unsigned char c[3];if(fmt==1){uint32_t v=((uint32_t*)((char*)d+y*p))[x];c[0]=v>>16;c[1]=v>>8;c[2]=v;}else{uint16_t v=((uint16_t*)((char*)d+y*p))[x];c[0]=(v>>11)<<3;c[1]=(v>>5&63)<<2;c[2]=(v&31)<<3;}fwrite(c,1,3,f);}fclose(f);}
static size_t ab(const int16_t*d,size_t n){if(wav)fwrite(d,4,n,wav);for(size_t i=0;i<2*n;i++){int v=abs(d[i]);asum+=v;if(v>peak)peak=v;}an+=2*n;return n;}
static void as(int16_t l,int16_t r){int16_t b[2]={l,r};ab(b,1);}
static void poll(void){}
static int16_t inp(unsigned p,unsigned dv,unsigned i,unsigned id){if(p>3||(dv&255)!=RETRO_DEVICE_JOYPAD)return 0;if(id==256)return btn[p];return btn[p]>>id&1;}
int main(int c,char**v){void*h=dlopen(v[1],RTLD_NOW);if(!h){puts(dlerror());return 1;}int N=atoi(v[3]);script=v[4];out=v[5];verbose=getenv("V")!=0;setbuf(stdout,0);
#define S(n) __typeof__(n)*p_##n=dlsym(h,#n)
S(retro_set_environment);S(retro_set_video_refresh);S(retro_set_audio_sample);S(retro_set_audio_sample_batch);S(retro_set_input_poll);S(retro_set_input_state);S(retro_init);S(retro_load_game);S(retro_run);S(retro_get_system_av_info);S(retro_unload_game);S(retro_deinit);S(retro_serialize_size);S(retro_serialize);S(retro_unserialize);
p_retro_set_environment(env);p_retro_set_video_refresh(vid);p_retro_set_audio_sample(as);p_retro_set_audio_sample_batch(ab);p_retro_set_input_poll(poll);p_retro_set_input_state(inp);p_retro_init();
struct retro_game_info g={v[2]};struct timespec a,b;clock_gettime(CLOCK_MONOTONIC,&a);if(!p_retro_load_game(&g)){puts("LOAD FAILED");return 2;}clock_gettime(CLOCK_MONOTONIC,&b);printf("load %.2fs\n",b.tv_sec-a.tv_sec+(b.tv_nsec-a.tv_nsec)/1e9);
struct retro_system_av_info i;p_retro_get_system_av_info(&i);printf("%ux%u max %ux%u fps %.4f sr %.0f\n",i.geometry.base_width,i.geometry.base_height,i.geometry.max_width,i.geometry.max_height,i.timing.fps,i.timing.sample_rate);
if(getenv("WAV"))wav=fopen(getenv("WAV"),"wb");int every=getenv("EVERY")?atoi(getenv("EVERY")):300;
void*st=0;size_t sz=0;double worst=0;clock_gettime(CLOCK_MONOTONIC,&a);struct timespec q,r;
int pace=getenv("PACE")?atoi(getenv("PACE")):0;const char*os=getenv("ONL");int rs=getenv("RND")?atoi(getenv("RND")):0,rf=getenv("RNDF")?atoi(getenv("RNDF")):0,on=getenv("ONLN")?atoi(getenv("ONLN")):1<<30;uint16_t rb=0;int rlast=-1;const char*sc0=script;struct timespec nx;clock_gettime(CLOCK_MONOTONIC,&nx);
for(frame=0;frame<N&&onl<on;frame++){if(pace){nx.tv_nsec+=pace*1000L;if(nx.tv_nsec>=1000000000){nx.tv_nsec-=1000000000;nx.tv_sec++;}struct timespec w;clock_gettime(CLOCK_MONOTONIC,&w);double late=w.tv_sec-nx.tv_sec+(w.tv_nsec-nx.tv_nsec)/1e9;if(late>0.1)nx=w;else clock_nanosleep(CLOCK_MONOTONIC,TIMER_ABSTIME,&nx,0);}
int rfr=frame;script=sc0;if(onl>=0&&os){script=os;frame=onl;}// script: "frame-frame:pad:id;..." S@f save L@f load P@f picture
 memset(btn,0,sizeof btn);shot=frame%every==0;for(const char*s=script;*s;){int x,y,p,id;if(sscanf(s,"%d-%d:%d:%d",&x,&y,&p,&id)==4){if(frame>=x&&frame<=y)btn[p]|=1<<id;}else if(sscanf(s,"S%d",&x)==1){if(x==frame){sz=p_retro_serialize_size();st=realloc(st,sz);printf("[%d] save %zu %d\n",frame,sz,p_retro_serialize(st,sz));}}else if(sscanf(s,"L%d",&x)==1){if(x==frame)printf("[%d] load %d\n",frame,p_retro_unserialize(st,sz));}else if(sscanf(s,"P%d",&x)==1){if(x==frame)shot=1;}
  s=strchr(s,';');if(!s)break;s++;}
if(onl>=0&&rs&&onl>=rf){if(onl/7!=rlast){rlast=onl/7;srand(rs*7919+rlast);rb=0;int d=rand()%12;if(d<8)rb|=1<<(4+d%4);if(rand()%3==0)rb|=1;if(rand()%3==0)rb|=1<<8;if(rand()%40==0)rb|=1<<3;}btn[0]|=rb;}
 dup=0;clock_gettime(CLOCK_MONOTONIC,&q);p_retro_run();if(onl<0?dup:!dup)onl++;clock_gettime(CLOCK_MONOTONIC,&r);double t=r.tv_sec-q.tv_sec+(r.tv_nsec-q.tv_nsec)/1e9;if(frame>60&&t>worst)worst=t;
 if(frame%every==0){printf("[%d] %dx%d audio avg %ld peak %d worst %.2fms\n",frame,W,H,an?asum/an:0,peak,worst*1e3);asum=an=peak=0;worst=0;}frame=rfr;}printf("online frames %d repeated %d\n",onl,dups);
clock_gettime(CLOCK_MONOTONIC,&b);double T=b.tv_sec-a.tv_sec+(b.tv_nsec-a.tv_nsec)/1e9;printf("%d frames %.2fs = %.1f fps\n",N,T,N/T);p_retro_unload_game();p_retro_deinit();return 0;}
