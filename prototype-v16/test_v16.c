#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <stdarg.h>
#include <assert.h>
#define HOST_TEST 1
#include "v7.c"
volatile u8 active;
volatile u32 takeover, speed;
char selected[520], directory[260];
volatile u64 record_handle;
volatile u32 phase = 5, *phasep = &phase;
volatile u8 spec = 0, enabled = 1, online = 0, pausevar = 0, *specp = &spec, *enabledp = &enabled,
            *onlinep = &online, *pausep = &pausevar;
static u8 team[32], lobby[0x600];
static u8 *tp = team, *lp = lobby;
u8 **teamp = &tp, **lobbyp = &lp;
char *localname = "Test local", *remotename = "Test remote";
const char *native_labels[5] = {"SEARCH LOBBY", "CREATE LOBBY", "TEAM SETUP", "SETTINGS",
                                "MAIN MENU"},
           *native_desc[5] = {"a", "b", "c", "d", "e"};
void logger(const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
}
static void norm(char* d, const char* p)
{
    while (*p)
    {
        *d++ = *p == '\\' ? '/' : *p;
        p++;
    }
    *d = 0;
}
static DIR* dir;
static char root[520];
static int next(u64 h, void* ptr)
{
    (void)h;
    struct dirent* e;
    while ((e = readdir(dir)))
    {
        char p[1024];
        struct stat st;
        size_t n = strlen(e->d_name);
        if (n < 4 || strcmp(e->d_name + n - 4, ".tsr"))
            continue;
        snprintf(p, sizeof p, "%s/%s", root, e->d_name);
        if (stat(p, &st))
            continue;
        memset(ptr, 0, 320);
        *(u32*)((char*)ptr + 32) = st.st_size;
        u64 ft=116444736000000000ULL+1795842300ULL*10000000ULL;
        *(u32*)((char*)ptr+20)=(u32)ft;*(u32*)((char*)ptr+24)=(u32)(ft>>32);
        strcpy((char*)ptr + 44, e->d_name);
        return 1;
    }
    return 0;
}
static u64 first(const char* p, void* ptr)
{
    norm(root, p);
    char* last = strrchr(root, '/');
    *last = 0;
    dir = opendir(root);
    if (!dir)
        return ~0ULL;
    if (!next(1, ptr))
    {
        closedir(dir);
        return ~0ULL;
    }
    return 1;
}
static int closefind(u64 h)
{
    (void)h;
    return !closedir(dir);
}
static u64 openf(const char* p, u32 access, u32 sh, void* a, u32 mode, u32 flags, void* t)
{
    (void)sh;
    (void)a;
    (void)mode;
    (void)flags;
    (void)t;
    char b[520];
    norm(b, p);
    FILE* f = fopen(b, access == 0x40000000 ? "wb" : "rb");
    return f ? (u64)(uintptr_t)f : ~0ULL;
}
static int readf(u64 h, void* p, u32 n, u32* nr, void* t)
{
    (void)t;
    *nr = fread(p, 1, n, (FILE*)(uintptr_t)h);
    return !ferror((FILE*)(uintptr_t)h);
}
static int writef(u64 h, const void* p, u32 n, u32* nr, void* t)
{
    (void)t;
    *nr = fwrite(p, 1, n, (FILE*)(uintptr_t)h);
    return *nr == n;
}
static int closef(u64 h)
{
    return !fclose((FILE*)(uintptr_t)h);
}
static int mv(const char* a, const char* b, u32 flags)
{
    (void)flags;
    char x[520], y[520];
    norm(x, a);
    norm(y, b);
    if (!access(y, F_OK))
        return 0;
    return !rename(x, y);
}
static int del(const char* a)
{
    char x[520];
    norm(x, a);
    return !unlink(x);
}
static u32 attr(const char* a)
{
    char x[520];
    norm(x, a);
    return access(x, F_OK) ? ~0u : 0x80;
}
static u64 timefake(void)
{
    return 10000;
}
int (*snprint)(char*, usize, const char*, ...) = (void*)snprintf;
u64 (*findfirst)(const char*, void*) = first;
int (*findnext)(u64, void*) = next;
int (*findclose)(u64) = closefind;
u64 (*createfile)(const char*, u32, u32, void*, u32, u32, void*) = openf;
int (*readfile)(u64, void*, u32, u32*, void*) = readf;
int (*writefile)(u64, const void*, u32, u32*, void*) = writef;
int (*closefile)(u64) = closef;
int (*movefile)(const char*, const char*, u32) = mv;
int (*deletefile)(const char*) = del;
u32 (*attributes)(const char*) = attr;
u64 (*clockms)(void) = timefake;
void native_input(u8* p, u8* k)
{
    int* i = (int*)(p + 0x580);
    if (k[0])
        *i = (*i + 5) % 6;
    if (k[1])
        *i = (*i + 1) % 6;
}
const char* native_render(void* a, void* b)
{
    return "original";
}
static int native_frame, calls, resims;
static u8 native_step = 1;
u8 step_old(int frame, int action, int* extra)
{
    (void)frame;
    (void)action;
    calls++;
    if (extra)
        *extra = 99;
    return native_step;
}
int native_frame_start(void)
{
    return native_frame;
}
static u8 fake_slots[16*0x1c110];
u8* native_slots=fake_slots;
static u64 fake_main=1;u64* native_mainp=&fake_main;
static u8 fake_busy=0;u8* native_busyp=&fake_busy;
static int saves=0;
void native_save(int f){u8* sl=fake_slots+(f&15)*0x1c110;*(int*)sl=f;*(u64*)(sl+8)=1;*(u64*)(sl+16)=64;*(int*)(sl+0x1c028)=1;saves++;}
static u32 test_pad_bits;static u8 test_rt;static u64 fake_clock=10000;
static u32 fake_pad(u32 i,void* p){if(i!=0)return 1167;memset(p,0,16);*(unsigned short*)((char*)p+4)=test_pad_bits;((u8*)p)[7]=test_rt;return 0;}
static u64 fake_module(const char* name){(void)name;return 1;}
static void* fake_proc(u64 m,const char* name){(void)m;return !strcmp(name,"XInputGetState")?(void*)fake_pad:0;}
u64 (*getmodule)(const char*)=fake_module;
void* (*getproc)(u64,const char*)=fake_proc;
void native_resim(int from, int to)
{
    assert(to >= from);
    resims++;
    if (active){assert(resim_active);resim_frame=from;resim_count+=to-from;}
}
volatile u8 resultflag;
static u64 fake_window(void)
{
    return 1;
}
static u32 fake_windowpid(u64 w, u32* p)
{
    (void)w;
    *p = 7;
    return 1;
}
static u32 fake_process(void)
{
    return 7;
}
u64 (*foreground)(void) = fake_window;
u32 (*windowpid)(u64, u32*) = fake_windowpid;
u32 (*processid)(void) = fake_process;
u32 (*xinput_getstate)(u32, void*) = 0;
static short fake_key(int vk){(void)vk;return 0;}
short (*getkey)(int) = fake_key;
static int leave_calls;
void leave(void) {leave_calls++;}
static void transport_tests(void)
{
    int extra = 0;
    active = 0;
    total = 6571;
    current = 111;
    paused = 1;
    assert(step_decide(90, 5, &extra) == 1 && extra == 99 && current == 111);
    native_frame = 120;
    assert(frame_start_hook() == 120 && current == 111);
    active = 1;
    phase = 5;
    spec = 1;
    paused = 0;
    exiting = 0;
    exit_request = 0;
    advance = 0;
    speed = 8;
    takeover = 0;
    assert(frame_start_hook() == 120 && current == 120);
    assert(step_decide(120, 5, &extra) == 1 && extra == 7);
    assert(step_decide(6569, 5, &extra) == 1 && extra == 1);
    assert(step_decide(6571, 5, &extra) == 3 && extra == 0);
    current = 1000;
    paused = 1;
    int oldcalls = calls;
    assert(step_decide(1000, 5, &extra) == 255 && extra == 0 && calls == oldcalls);
    step_once = 1;
    assert(step_decide(1000, 5, &extra) == 1 && extra == 0 && paused && !step_once);
    assert(step_decide(1001, 5, &extra) == 255);
    paused = 0;
    seek_to(1004, 0, 1);
    assert(advance == 1004 && speed == 8);
    assert(step_decide(1001, 5, &extra) == 1 && extra == 2);
    assert(step_decide(1004, 5, &extra) == 255 && paused && !advance);
    current = 1300;
    seek_to(replay_target(current, total, -300), 1, 1);
    assert(reload_wait && restart_target == 1000 && exit_request);
    reload_wait = 0;
    exit_request = 0;
    seek_pending = 1;
    loaded(total);
    assert(advance == 1000 && !seek_pending && !paused);
    assert(step_decide(999, 5, &extra) == 1 && extra == 0);
    assert(step_decide(1000, 5, &extra) == 255 && paused && !advance);
    paused = 0;
    take_side(2);
    assert(takeover == 2 && speed == 1);
    speed = 8;
    assert(step_decide(1200, 5, &extra) == 1 && extra == 0);
    seek_to(1200, 1, 0);
    assert(takeover == 0 && restart_target == 1200 && reload_wait && exit_request);
    exit_request = 0;
    reload_wait = 0;
    advance = 0;
    exiting = 0;
    paused = 0;
    resim_hook(1200, 1207);
    assert(!resim_active && resims == 1);
    native_frame = 1207;
    assert(frame_start_hook() == 1207 && current == 1207);
    assert(replay_target(0, 6571, -300) == 0 && replay_target(6550, 6571, 300) == 6570);
    for (u32 t = 1; t < 100; t++)
        for (u32 f = 0; f < t; f++)
            for (u32 target = f + 1; target <= t; target++)
            {
                u32 e = replay_extra(f, t, target, 8, 0);
                assert(e + 1 <= target - f && e + 1 <= t - f && e <= 7);
            }
    /* True rewind: requested frame remains in battle and redraws a single frame. */
    clear_history(); takeover=0; speed=1; paused=0;advance=0;rewind_request=0;
    /* Spectator connection can be active; only actual resimulation blocks capture. */
    online=1;fake_busy=1;int prev_saves=saves;
    assert(step_decide(1989,5,&extra)==1 && saves==prev_saves);
    fake_busy=0;
    assert(step_decide(1989,5,&extra)==1 && saves==prev_saves+1);
    assert(snapshot_valid(1989));
    online=0;clear_history();
    for(int f=1990;f<2001;f++)assert(step_decide(f,5,&extra)==1);
    assert(current==2000 && snapshot_valid(1997) && retained_depth(2000)==8);
    rewind_frames(1);assert(rewind_request==2000 && paused && !exit_request && !reload_wait);
    assert(step_decide(2000,5,&extra)==255 && current==1998 && step_once && !exit_request);
    assert(step_decide(1998,5,&extra)==1 && !step_once && paused);
    assert(step_decide(1999,5,&extra)==255 && current==1999);
    rewind_frames(8);assert(rewind_request==1993 && rewind_used==7 && !exit_request); /* fallback: 1990 is the oldest anchor */
    assert(step_decide(1999,5,&extra)==255 && current==1991 && step_once);
    assert(step_decide(1991,5,&extra)==1 && paused && !step_once);
    assert(step_decide(1992,5,&extra)==255 && current==1992 && strstr(replay_notice,"7/8F"));
    /* Reproduce V12 screenshot: 5/8 available, request eight, move five. */
    clear_history();paused=0;for(int f=1271;f<=1278;f++)assert(step_decide(f,5,&extra)==1);
    char label[64];assert(retained_depth(1278)==5 && !strcmp(transport_label(12,label),"-5F MAX"));
    rewind_frames(8);assert(rewind_request==1274 && rewind_used==5 && !exit_request);
    rewind_frames(1);assert(rewind_request==1274); /* queued action is not replaced */
    assert(step_decide(1278,5,&extra)==255 && current==1272 && step_once);
    assert(step_decide(1272,5,&extra)==1 && paused && !step_once);
    assert(step_decide(1273,5,&extra)==255 && current==1273 && strstr(replay_notice,"5/8F"));
    rewind_frames(8);assert(!rewind_request && !exit_request && !reload_wait);
    /* A gap in newer history must not hide an exact older anchor. */
    clear_history();paused=0;for(int f=2090;f<=2100;f++)assert(step_decide(f,5,&extra)==1);
    snapshot_tags[2097&15]=-1;
    assert(retained_depth(2100)==8 && available_rewind(2100,1)==0);
    rewind_frames(8);assert(rewind_request==2093 && rewind_used==8);
    assert(step_decide(2100,5,&extra)==255 && current==2091 && step_once);
    assert(step_decide(2091,5,&extra)==1 && !step_once);
    assert(step_decide(2092,5,&extra)==255 && current==2092);
    puts("PASS: partial 5/8 and 7/8 rewind, exact older anchor despite a newer gap, no reload, no queued overwrite");
    clear_history();paused=0;for(int f=2990;f<=3000;f++)assert(step_decide(f,5,&extra)==1);
    rewind_frames(8);assert(rewind_request==2993 && !exit_request);
    assert(step_decide(3000,5,&extra)==255 && current==2991 && step_once);
    assert(step_decide(2991,5,&extra)==1 && paused && !step_once);
    assert(step_decide(2992,5,&extra)==255 && current==2992 && !exit_request);
    assert(retained_depth(2992)==0);
    /* Both banks expose each original action exactly once. */
    unsigned ids=0;for(int i=0;i<14;i++){int id=transport_id(i);assert(id>=0&&id<14);ids|=1u<<id;}assert(ids==0x3fff);
    assert(transport_id(0)==0 && transport_id(1)==1 && transport_id(7)==6);
    puts("PASS: capture during connected spectator playback, busy gating, retained depth, and both HUD banks");
    /* input edges work while paused; controller can navigate and confirm */
    pad_primed=0;hidden=0;advance=0;reload_wait=0;exit_request=0;exiting=0;takeover=0;
    test_pad_bits=0;pad_transport();test_pad_bits=0x4000;pad_transport();assert(!paused);
    pad_transport();assert(!paused);test_pad_bits=0;pad_transport();test_pad_bits=0x4000;pad_transport();assert(paused);
    test_pad_bits=0;pad_transport();test_pad_bits=8;hud_focus=0;pad_transport();assert(hud_focus==1);
    test_pad_bits=0;pad_transport();test_pad_bits=0x1000;pad_transport();assert(step_once);
    puts("PASS: bounded in-battle rewind request/restore/redraw, missing history refuses without restart, controller edges while paused");
    /* Hidden transport: A/B/Y reveal only, X toggles while hidden. */
    test_pad_bits=0;pad_transport();hidden=1;paused=1;step_once=0;
    test_pad_bits=0x4000;pad_transport();assert(hidden && !paused);
    pad_transport();assert(hidden && !paused);
    test_pad_bits=0;pad_transport();test_pad_bits=0x4000;pad_transport();assert(hidden && paused);
    for (u32 key=0x1000;key<=0x8000;key*=2) {
        if(key==0x4000)continue;
        test_pad_bits=0;pad_transport();hidden=1;step_once=0;
        test_pad_bits=key;pad_transport();assert(!hidden && paused && !step_once);
        pad_transport();assert(!hidden && paused && !step_once);
    }
    /* Y toggles both ways without affecting pause, and is edge-triggered. */
    for (int p=0;p<=1;p++) {
        paused=p; hidden=0; step_once=0;
        test_pad_bits=0;pad_transport();test_pad_bits=0x8000;pad_transport();
        assert(hidden && paused==(u32)p && !step_once);
        pad_transport();assert(hidden);
        test_pad_bits=0;pad_transport();test_pad_bits=0x8000;pad_transport();
        assert(!hidden && paused==(u32)p && !step_once);
        pad_transport();assert(!hidden);
    }
    /* A second draw callback in the same ImGui frame may not append the
       miniature layout to the full one, even after a mouse hides it.
       The next ImGui frame draws the new layout at the same battle cursor. */
    u8 context_a=0,context_b=0;hud_draw_valid=0;paused=1;hidden=0;
    u32 battle_frame=current;
    assert(claim_hud_frame(&context_a,100));
    do_transport(10,current);assert(hidden && paused);
    assert(!claim_hud_frame(&context_a,100));
    assert(claim_hud_frame(&context_a,101) && current==battle_frame);
    toggle_hud();assert(!hidden && paused);
    assert(!claim_hud_frame(&context_a,101));
    assert(claim_hud_frame(&context_a,102));
    assert(claim_hud_frame(&context_b,102));
    assert(!claim_hud_frame(&context_b,102));
    puts("PASS: Y toggles HUD both ways while paused/playing; one HUD submission per ImGui frame after hide/reveal");
    /* RB queues one frame; a held button does not queue a second one. */
    test_pad_bits=0;pad_transport();hidden=1;paused=0;step_once=0;
    test_pad_bits=0x200;pad_transport();assert(hidden && paused && step_once);
    step_once=0;pad_transport();assert(!step_once);
    /* RT works on a real retained anchor, via the XInput analog byte. */
    test_pad_bits=0;pad_transport();clear_history();paused=0;
    for(int f=3990;f<=4000;f++)assert(step_decide(f,5,&extra)==1);
    assert(available_rewind(current,1)==1);
    test_rt=127;pad_transport();assert(!rewind_request);
    test_rt=128;pad_transport();assert(hidden && paused && rewind_request==4000);
    assert(step_decide(4000,5,&extra)==255 && current==3998 && step_once);
    assert(step_decide(3998,5,&extra)==1 && !step_once && paused);
    assert(step_decide(3999,5,&extra)==255 && current==3999);
    pad_transport();assert(!rewind_request);
    test_rt=0;pad_transport();
    assert(replay_native_rt(0x800)==REPLAY_PAD_RT && replay_native_rt(0x400)==0);
    assert(replay_xinput_rt(255)==REPLAY_PAD_RT && replay_xinput_rt(0)==0);
    /* Takeover's buttons remain combat inputs. */
    takeover=1;hidden=1;paused=0;test_pad_bits=0;pad_transport();
    test_pad_bits=0x4000|0x200;test_rt=255;pad_transport();assert(hidden && takeover==1 && !paused && !step_once && !rewind_request);
    takeover=0;test_rt=0;test_pad_bits=0;pad_transport();
    puts("PASS: hidden A/B/Y reveal; X pause/play; RB single step; analog RT rewind; native RT mapping; held-edge and takeover isolation");
    assert(hud_width(1920,hud_scale(1920,1080),0)==1024.f);
    assert(hud_height(1,0,0,0)==102.f && hud_height(1,1,0,0)==36.f);
    assert(hud_width(1280,hud_scale(1280,720),0)<700.f);
    assert(hud_height(hud_scale(1280,720),1,0,0)>28.f);
    puts("PASS: compact HUD sizing at 1080p and 720p");

    active = 0;
    spec = 0;
    phase = 0;
    puts("PASS: online pass-through; native cursor; bounded resimulation; pause/single step; exact "
         "seek; reload target; takeover isolation; resim lifecycle; exhaustive seek bounds");
}
/* Exercise the real draw() dispatch, with a mocked ImGui context and
 * drawing APIs. No native Windows/game rendering is claimed. */
static union {u64 alignment;u8 bytes[0x2200];} mock_gui;
static u8* mock_gui_ptr=mock_gui.bytes;
u8** imguipp=&mock_gui_ptr;
static int draw_begins,draw_ends,full_buttons,mini_buttons;
static int click_hide,click_show;
static float last_width,last_height;
static ReplayPoint mock_cursor;
void original_draw(void){}
int begin(const char* label,void* open,u32 flags){(void)label;(void)open;(void)flags;draw_begins++;last_width=*(float*)(mock_gui.bytes+0x1d10);last_height=*(float*)(mock_gui.bytes+0x1d14);return 1;}
void end(void){draw_ends++;}
int button(const char* label,const float* sz,u32 flags){(void)sz;(void)flags;
    if(strstr(label,"Y HUD   A MENU")){mini_buttons++;if(click_show){click_show=0;return 1;}}
    if(strstr(label,"HIDE HUD###")){full_buttons++;if(click_hide){click_hide=0;return 1;}}
    return 0;
}
void text(const char* a,const char* b,u32 flags){(void)a;(void)b;(void)flags;}
void font_scale(float z){(void)z;}
void render_frame(u64 a,u64 b,u32 c,int d,float e){(void)a;(void)b;(void)c;(void)d;(void)e;}
void sameline(float z){(void)z;}
u64 cursor_screen(void){return mock_cursor.raw;}
void setcursor_screen(const float* a){mock_cursor.xy[0]=a[0];mock_cursor.xy[1]=a[1];}
int inputtext(const char*a,char*b,usize c,u32 d,void*e,void*f){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;return 0;}
static void draw_transition_test(void){
    active=1;spec=1;phase=5;paused=1;hidden=0;hud_focus=11;hud_draw_valid=0;showinputs=0;
    *(float*)(mock_gui.bytes+0x10)=1920.f;*(float*)(mock_gui.bytes+0x14)=1080.f;
    *(u32*)(mock_gui.bytes+0x1b88)=1000;
    click_hide=1;draw();assert(hidden&&paused&&draw_begins==1&&draw_ends==1&&full_buttons==1&&!mini_buttons&&last_width==1024.f);
    draw();assert(draw_begins==1&&!mini_buttons);
    ++*(u32*)(mock_gui.bytes+0x1b88);draw();assert(draw_begins==2&&mini_buttons==1&&last_width==420.f&&last_height==36.f);
    ++*(u32*)(mock_gui.bytes+0x1b88);click_show=1;draw();assert(!hidden&&paused&&draw_begins==3&&mini_buttons==2);
    draw();assert(draw_begins==3&&full_buttons==1);
    ++*(u32*)(mock_gui.bytes+0x1b88);draw();assert(draw_begins==4&&draw_ends==4&&full_buttons==2&&last_width==1024.f);
    active=0;spec=0;phase=0;paused=0;hidden=0;hud_draw_valid=0;
    puts("PASS: actual draw dispatch with mocked ImGui: mouse hide/reveal while paused, no duplicate Begin, correct layout size on next GUI frame");
}
/* Mock COM surfaces and D3D9 device: a pixel tag stands for the entire
 * backbuffer, so an old overlay is detected if a frozen frame is recaptured. */
typedef struct { void** methods; int pixel; } MockSurface;
static void* device_vt[42],*surface_vt[13],*texture_vt[19];
static MockSurface device={device_vt,0},backbuffer={surface_vt,0},clean_surface={surface_vt,0},texture={texture_vt,0};
void* native_pause_texture;
static int copies,restores,creates,releases,begin_scenes,native_captures,submits,bg_draws,fail_copy,fail_restore;
static u32 release_mock(void* x){(void)x;releases++;return 1;}
static int get_back_mock(void* x,u32 a,u32 b,u32 c,void** out){(void)x;(void)a;(void)b;(void)c;*out=&backbuffer;return 0;}
static int desc_mock(void* x,u32* desc){(void)x;desc[0]=22;desc[6]=1920;desc[7]=1080;return 0;}
static int create_mock(void*x,u32 w,u32 h,u32 levels,u32 usage,u32 format,u32 pool,void**out,void*shared){(void)x;(void)shared;assert(w==1920&&h==1080&&levels==1&&usage==1&&format==22&&pool==0);creates++;*out=&texture;return 0;}
static int surface_mock(void*x,u32 level,void**out){assert(x==&texture&&level==0);*out=&clean_surface;return 0;}
static int stretch_mock(void*x,void*src,void*a,void*dst,void*b,u32 filter){(void)x;(void)a;(void)b;(void)filter;
    if(src==&backbuffer){assert(dst==&clean_surface);copies++;if(fail_copy)return -1;}
    else {assert(src==&clean_surface&&dst==&backbuffer);restores++;if(fail_restore)return -1;}
    ((MockSurface*)dst)->pixel=((MockSurface*)src)->pixel;return 0;
}
static int begin_scene_mock(void*x){assert(x==&device);begin_scenes++;return 0;}
void native_capture(void* x){(void)x;native_captures++;}
void native_submit(void* x){(void)x;submits++;backbuffer.pixel+=100;}
void* native_background_list(void){return &device;}
void native_add_image(void* list,void* tex,const float*lo,const float*hi,const float*uv0,const float*uv1,u32 color){assert(list==&device&&tex==&texture&&lo[0]==0&&hi[0]==1920&&uv0[0]==0&&uv1[0]==1&&color==0xffffffffu);bg_draws++;backbuffer.pixel=clean_surface.pixel;}
static void frozen_background_test(void){
    device_vt[18]=get_back_mock;device_vt[23]=create_mock;device_vt[34]=stretch_mock;device_vt[41]=begin_scene_mock;
    surface_vt[2]=release_mock;surface_vt[12]=desc_mock;texture_vt[2]=release_mock;texture_vt[18]=surface_mock;
    active=1;spec=1;phase=5;clean_reset();hidden=0;paused=0;
    backbuffer.pixel=7;live_scene();capture_hook(&device);assert(clean_valid&&copies==1&&creates==1&&clean_surface.pixel==7);
    native_submit(0);assert(backbuffer.pixel==107);
    paused=1;frozen_scene();assert(frozen_begin_hook(&device)==0&&backbuffer.pixel==7&&restores==1);
    /* A frozen scene is presented repeatedly with cached draw data: no capture of old HUD. */
    cached_submit(0,&device);assert(backbuffer.pixel==107&&copies==1);
    hidden=1;assert(frozen_begin_hook(&device)==0&&backbuffer.pixel==7);capture_hook(&device);assert(copies==1&&clean_valid);
    native_submit(0);assert(backbuffer.pixel==107);hidden=0;assert(frozen_begin_hook(&device)==0&&backbuffer.pixel==7);
    /* Single step captures new pixels once, even on cached rendering. */
    backbuffer.pixel=8;live_scene();cached_submit(0,&device);assert(clean_surface.pixel==8&&copies==2&&creates==1);
    frozen_scene();frozen_begin_hook(&device);assert(backbuffer.pixel==8);
    /* Driver failure: fallback draw restores the clean image without capturing old pixels. */
    fail_restore=1;backbuffer.pixel=108;frozen_begin_hook(&device);assert(!clean_restored);draw_clean_background();assert(bg_draws==1&&backbuffer.pixel==8);fail_restore=0;
    /* Native Reset invalidates shared pause texture; do not use stale pointer. */
    native_pause_texture=0;int n=restores;frozen_begin_hook(&device);draw_clean_background();assert(restores==n&&bg_draws==1);
    backbuffer.pixel=9;live_scene();capture_hook(&device);assert(clean_valid&&creates==2&&clean_surface.pixel==9);
    /* Failed capture never advertises an old snapshot as clean. */
    fail_copy=1;live_scene();capture_hook(&device);assert(!clean_valid);fail_copy=0;
    active=0;spec=0;phase=0;capture_hook(&device);assert(!native_pause_texture&&!clean_owned&&!clean_valid);n=copies;
    live_scene();capture_hook(&device);assert(copies==n);paused=0;hidden=0;
    puts("PASS: clean D3D9 frame capture on full/cached render; frozen backbuffer restore before BeginScene; no recapture of overlay; single-step refresh; fallback, device reset, failure, and online isolation (mock COM)");
}

int main(int argc, char** argv)
{
    assert(argc == 2);
    strcpy(directory, argv[1]);
    init_menu();
    assert(!strcmp(menu_labels[4], "REPLAYS") && !strcmp(menu_labels[5], "MAIN MENU"));
    phase = 0;
    u8 keys_[6] = {0};
    *(int*)(lobby + 0x580) = 3;
    keys_[1] = 1;
    menu_input(lobby, keys_);
    assert(*(int*)(lobby + 0x580) == 4);
    memset(keys_, 0, 6);
    keys_[4] = 1;
    menu_input(lobby, keys_);
    assert(library_open && count == 2);
    assert(!strcmp(exts[0],"tsr") && strstr(stamps[0],"2026-") && strstr(stamps[0],"UTC"));
    printf("Library: %d validated replays, %u and %u frames\n", count, frames[0], frames[1]);
    char original[520], meta[520];
    assert(path_for(original, 0));
    record_handle = 1;
    phase = 5;
    record_path(original);
    try_names();
    assert(name_saved);
    names_read(original, replay_names);
    assert(!strcmp(replay_names[0], localname) && !strcmp(replay_names[1], remotename));
    phase = 0;
    start_rename();
    strcpy(renamebuf, "test-renamed");
    rename_selected();
    assert(!strcmp(status, "Replay renamed."));
    assert(attributes(original) == ~0u);
    scan();
    for (selection = 0; selection < count; selection++)
        if (!strcmp(files[selection], "test-renamed.tsr"))
            break;
    assert(selection < count);
    assert(path_for(original, selection));
    names_read(original, replay_names);
    assert(!strcmp(replay_names[1], remotename));
    assert(!strcmp(names_a[selection],localname)&&!strcmp(names_b[selection],remotename)&&!strcmp(exts[selection],"tsr"));
    start_rename();
    strcpy(renamebuf, "../bad");
    rename_selected();
    assert(!strcmp(status, "Invalid filename."));
    dialog = 0;
    choose(selection);
    assert(request && consume());
    assert(!strcmp(selected, original));
    loaded(frames[selection]);
    assert(input_valid == frames[selection]);
    assert(!strcmp(replay_names[0], localname));
    delete_selected();
    assert(!strcmp(status, "Replay deleted.") && count == 1);
    assert(pathcat(meta, original, ".names") && attributes(meta) == ~0u);
    puts("PASS: 6th menu, list, metadata roundtrip, rename with sidecar, traversal rejection, "
         "selection/play dispatch, delete with sidecar");
    transport_tests();
    draw_transition_test();
    frozen_background_test();
    /* Return to the same local replay without interrupting native transition
       or consuming the internal reload used by Restart / Watch. */
    phase=0;spec=0;online=0;active=0;reload_wait=0;seek_pending=0;request=0;
    scan();assert(count==1 && path_for(selected,0));
    loaded(frames[0]);active=1;spec=1;phase=5;library_open=0;
    assert(!return_to_library());
    int old_leaves=leave_calls;do_transport(11,0);tick_extra();assert(leave_calls==old_leaves+1 && return_library_pending && !library_open);
    active=0;phase=4;tick_extra();assert(!library_open && return_library_pending);
    phase=0;spec=0;online=1;tick_extra();assert(!library_open && return_library_pending);
    online=0;tick_extra();assert(library_open && !return_library_pending && selection==0 && *(int*)(lobby+0x580)==4);
    library_open=0;tick_extra();assert(!library_open);
    loaded(frames[0]);active=1;spec=1;phase=5;seek_to(0,1,0);tick_extra();
    active=0;spec=0;phase=0;tick_extra();assert(request && seek_pending && !library_open && return_library_pending);
    assert(consume());loaded(frames[0]);active=1;spec=1;phase=5;
    assert(!return_to_library());
    /* End through native path (Esc/Start or natural end) without HUD exit. */
    active=0;spec=0;phase=0;tick_extra();assert(library_open && !return_library_pending);
    puts("PASS: exit returns to library after safe home transition, selected replay preserved; internal restart does not reopen; native exit also returns");
    return 0;
}
