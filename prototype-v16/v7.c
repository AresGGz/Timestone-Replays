#include "transport.h"
typedef unsigned char u8;
typedef unsigned int u32;
typedef unsigned long long u64;
typedef unsigned long long usize;
#define API __attribute__((visibility("hidden")))
#define EX extern API
EX volatile u8 active;
EX volatile u32 takeover, speed;
EX char selected[520], directory[260];
EX volatile u64 record_handle;
EX volatile u32* phasep;
EX volatile u8 *specp, *enabledp, *pausep, *onlinep;
EX u8** lobbyp;
EX u8** teamp;
EX char *localname, *remotename;
EX volatile u8 resultflag;
EX u8** imguipp;
EX int begin(const char*, void*, u32);
EX void end(void);
EX int button(const char*, const float*, u32);
EX void text(const char*, const char*, u32);
EX void original_draw(void);
EX void leave(void);
EX void logger(const char*, ...);
EX int (*snprint)(char*, usize, const char*, ...);
EX u64 (*findfirst)(const char*, void*);
EX int (*findnext)(u64, void*);
EX int (*findclose)(u64);
EX u64 (*createfile)(const char*, u32, u32, void*, u32, u32, void*);
EX int (*readfile)(u64, void*, u32, u32*, void*);
EX int (*writefile)(u64, const void*, u32, u32*, void*);
EX int (*closefile)(u64);
EX short (*getkey)(int);
EX u64 (*clockms)(void);
EX const char *native_labels[5], *native_desc[5];
EX const char* native_render(void*, void*);
EX void native_input(u8*, u8*);
EX int inputtext(const char*, char*, usize, u32, void*, void*);
EX void sameline(float);
EX u64 cursor_screen(void);
EX void setcursor_screen(const float*);
EX int (*movefile)(const char*, const char*, u32);
EX int (*deletefile)(const char*);
EX u32 (*attributes)(const char*);
EX u64 (*foreground)(void);
EX u32 (*windowpid)(u64, u32*);
EX u32 (*processid)(void);
API const char *menu_labels[6], *menu_desc[6];
static int menu_ready, selection, action, dialog;
static char renamebuf[128], status[160];
static u32 input_valid, showinputs;
static u32 inputs[65536][2];
API volatile u32 current, total, paused, request, exit_request, hidden, exiting;
API char replay_names[2][64];
static char recording[520], pending_path[520];
static u64 last_name_attempt;
static int name_saved, library_open, count, page;
static int return_library_pending;
static char files[64][260];
static u32 frames[64];
static char names_a[64][64], names_b[64][64];
static char stamps[64][32], exts[64][8];
static char labels[64][160];
static float size[2] = {0, 0};
static u32 advance, restart_target, reload_wait, seek_pending;
static int last_active;
static unsigned int keys;
API volatile int resim_frame = -1;
API volatile u32 resim_active, resim_count;
static u32 seek_stop, step_once, restore_speed = 1;
static int hud_focus, hud_activate;
EX u8 step_old(int frame, int action, int* extra);
EX int native_frame_start(void);
EX void native_resim(int from, int to);
EX u32 (*xinput_getstate)(u32, void*);
static u32 pad_previous;
EX void font_scale(float);
EX void native_save(int);
EX u8* native_slots;
EX u64* native_mainp;
EX u8* native_busyp;
EX void render_frame(u64,u64,u32,int,float);
EX u64 (*getmodule)(const char*);
EX void* (*getproc)(u64,const char*);
static u32 (*direct_pad)(u32,void*);
static u64 last_probe, next_pad_probe[4];
static int snapshot_tags[16];
static u32 saved_ok, saved_fail;
static int reported_capture_gate;
static int rewind_request;
static int rewind_wanted, rewind_used;
static char replay_notice[160];
static int hud_focus_mode;
static int pad_primed;
/* ImGui frame number, not the frozen gameplay cursor. In 0.6.11 the
 * context field at +0x1b88 is incremented by NewFrame (0x3bd456938)
 * and read by Begin (0x3bd4670e2) to detect repeated Begin calls. */
static u8* hud_draw_context;
static u32 hud_draw_frame;
static int hud_draw_valid;
static int claim_hud_frame(u8* context, u32 frame)
{
    if (hud_draw_valid && hud_draw_context == context && hud_draw_frame == frame)
        return 0;
    hud_draw_context = context;
    hud_draw_frame = frame;
    hud_draw_valid = 1;
    return 1;
}
static void toggle_hud(void) { hidden = !hidden; }
/* Track actual live game draws, independently of UI and combat counters. */
static int clean_pending, clean_frozen, clean_valid, clean_warned, clean_restored, restore_warned;
static void* clean_owned;
static u32 clean_w, clean_h, clean_format;
EX void* native_pause_texture;
EX void native_capture(void* device);
EX void* native_background_list(void);
EX void native_add_image(void*,void*,const float*,const float*,const float*,const float*,u32);
EX void native_submit(void*);
static void clean_reset(void) { clean_pending=clean_frozen=clean_valid=clean_warned=clean_restored=restore_warned=0; }
static int claim_live_scene(void) { if(!clean_pending)return 0;clean_pending=0;return 1; }
static void live_scene(void) { clean_pending=1;clean_frozen=0; }
static int frozen_scene(void) { clean_pending=0;clean_frozen=1;return 255; }

static u32 native_pad_mask(void);
static int snapshot_valid(int f);
static void rewind_frames(int n);
static void clear_history(void) { for(int i=0;i<16;i++) snapshot_tags[i]=-1; }


static void copystr(char* d, const char* s, unsigned n)
{
    unsigned i = 0;
    if (!n)
        return;
    while (i + 1 < n && s[i])
    {
        d[i] = s[i];
        i++;
    }
    d[i] = 0;
}
static int append(char* d, const char* s, unsigned n)
{
    unsigned i = 0, j = 0;
    while (i < n && d[i])
        i++;
    while (i + 1 < n && s[j])
        d[i++] = s[j++];
    if (i >= n)
        return 0;
    d[i] = 0;
    return !s[j];
}
static int equal(const char* a, const char* b)
{
    while (*a && *a == *b)
    {
        a++;
        b++;
    }
    return *a == *b;
}
static const char* extptr(const char* s)
{
    const char* dot = 0;
    while (*s)
    {
        if (*s == '.')
            dot = s;
        s++;
    }
    return dot ? dot + 1 : s;
}
static void civil_from_days(long long z, int* y, unsigned* m, unsigned* d)
{
    z += 719468;
    long long era = (z >= 0 ? z : z - 146096) / 146097;
    unsigned doe = (unsigned)(z - era * 146097);
    unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    int yy = (int)yoe + (int)era * 400;
    unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    unsigned mp = (5 * doy + 2) / 153;
    *d = doy - (153 * mp + 2) / 5 + 1;
    *m = mp + (mp < 10 ? 3 : -9);
    yy += *m <= 2;
    *y = yy;
}
static void format_filetime(char* out, u32 n, u32 low, u32 high)
{
    const u64 EPOCH_DIFF = 116444736000000000ULL;
    u64 ft = ((u64)high << 32) | low;
    if (ft < EPOCH_DIFF)
    {
        copystr(out, "unknown", n);
        return;
    }
    const char* tz="UTC";
#ifndef HOST_TEST
    u64 m0=getmodule("kernel32.dll");
    if(m0){int (*to_local)(const u64*,u64*)=(int(*)(const u64*,u64*))getproc(m0,"FileTimeToLocalFileTime");u64 local;
      if(to_local&&to_local(&ft,&local)){ft=local;tz="local";}}
#endif
    u64 sec = ft / 10000000ULL - 11644473600ULL;
    u64 days = sec / 86400ULL;
    u64 rem = sec % 86400ULL;
    int y;
    unsigned m, d;
    civil_from_days((long long)days, &y, &m, &d);
    snprint(out, n, "%04d-%02u-%02u %02u:%02u %s", y, m, d, (unsigned)(rem / 3600ULL),
            (unsigned)((rem / 60ULL) % 60ULL),tz);
}
static int goodname(const char* s)
{
    return s && *s && !equal(s, "Player 1") && !equal(s, "Player 2") && !equal(s, "Player") &&
           !equal(s, "P1") && !equal(s, "P2");
}
static int focused(void)
{
    u32 pid = 0;
    u64 w = foreground();
    if (!w)
        return 0;
    windowpid(w, &pid);
    return pid == processid();
}
static int battle(void)
{
    return enabledp && *enabledp && phasep && (*phasep == 4 || *phasep == 5) && specp && *specp;
}
static int home(void)
{
    u8* p = lobbyp ? *lobbyp : 0;
    return enabledp && *enabledp && phasep && *phasep == 0 && p && p[0x560] == 0 &&
           (!specp || !*specp) && (!onlinep || !*onlinep);
}
static int pathcat(char* out, const char* base, const char* tail)
{
    copystr(out, base, 520);
    return append(out, tail, 520);
}
static void names_read(const char* path, char out[2][64])
{
    char p[520];
    char buf[132];
    u32 n = 0;
    out[0][0] = out[1][0] = 0;
    if (!pathcat(p, path, ".names"))
        return;
    u64 h = createfile(p, 0x80000000, 3, 0, 3, 0x80, 0);
    if (h == ~0ULL)
        return;
    int ok = readfile(h, buf, 128, &n, 0);
    closefile(h);
    if (!ok || n != 128 || buf[63] || buf[127])
        return;
    for (unsigned i = 0; i < 2; i++)
        copystr(out[i], buf + 64 * i, 64);
}
static void try_names(void);
API void record_path(const char* path)
{
    copystr(recording, path, 520);
    name_saved = 0;
    last_name_attempt = 0;
}
static void try_names(void)
{
    if (name_saved || !recording[0] || record_handle == ~0ULL || record_handle == 0 || active ||
        (specp && *specp))
        return;
    if (!phasep || *phasep < 4 || !goodname(localname) || !goodname(remotename) || !teamp ||
        !*teamp)
        return;
    u64 now = clockms();
    if (last_name_attempt && now - last_name_attempt < 1000)
        return;
    last_name_attempt = now;
    char ns[2][64];
    for (unsigned i = 0; i < 128; i++)
        ((char*)ns)[i] = 0;
    int swap = *(unsigned short*)(*teamp + 12) != 0;
    copystr(ns[0], swap ? remotename : localname, 64);
    copystr(ns[1], swap ? localname : remotename, 64);
    char p[520];
    if (!pathcat(p, recording, ".names"))
        return;
    u64 h = createfile(p, 0x40000000, 1, 0, 2, 0x80, 0);
    if (h == ~0ULL)
    {
        logger("AresReplay V6: names file unavailable\n");
        return;
    }
    u32 n = 0;
    int ok = writefile(h, ns, 128, &n, 0);
    closefile(h);
    if (ok && n == 128)
    {
        name_saved = 1;
        logger("AresReplay V6: names saved P1=%s P2=%s\n", ns[0], ns[1]);
    }
    else
        logger("AresReplay V6: names write failed\n");
}
API void loaded(u32 n)
{
    clean_reset();
    total = n;
    /* Every successfully loaded local replay returns to its library, even
     * if the original native Start/Escape route ends it. */
    return_library_pending = 1;
    current = 0;
    paused = 0;
    hidden = 0;
    exiting = 0;
    exit_request = 0;
    advance = seek_pending && restart_target < n ? restart_target : 0;
    paused = seek_pending && seek_stop && !advance;
    if (!seek_pending)
    {
        seek_stop = 0;
        restore_speed = 1;
    }
    seek_pending = 0;
    step_once = 0;
    resim_frame = -1;
    resim_count = 0;
    resim_active = 0;
    keys = 0;
    saved_ok=0;saved_fail=0;reported_capture_gate=0;pad_previous = 0; pad_primed=0; hud_focus_mode=0; rewind_request=0; rewind_wanted=rewind_used=0; clear_history(); replay_notice[0]=0;
    names_read(selected, replay_names);
    input_valid = 0;
    showinputs = 0;
    hud_focus = 0;
    hud_activate = 0;
    if (n && n <= 65536)
    {
        u64 h = createfile(selected, 0x80000000, 3, 0, 3, 0x80, 0);
        if (h != ~0ULL)
        {
            u8 head[140];
            u32 nr = 0;
            if (readfile(h, head, 140, &nr, 0) && nr == 140 && readfile(h, inputs, n * 8, &nr, 0) &&
                nr == n * 8)
                input_valid = n;
            closefile(h);
        }
    }
}
static void scan(void)
{
    count = 0;
    page = 0;
    char pat[520];
    u8 fd[320];
    if (!pathcat(pat, directory, "\\*.tsr"))
        return;
    u64 h = findfirst(pat, fd);
    if (h == ~0ULL)
        return;
    do
    {
        u32 lo = *(u32*)(fd + 32), hi = *(u32*)(fd + 28);
        if ((*(u32*)fd & 16) || hi || lo < 148 || ((lo - 140) & 7))
            continue;
        copystr(files[count], (char*)fd + 44, 260);
        frames[count] = (lo - 140) / 8;
        char check[520];
        u8 hdr[16];
        u32 nr = 0;
        if (!pathcat(check, directory, "\\") || !append(check, files[count], 520))
            continue;
        u64 fh = createfile(check, 0x80000000, 3, 0, 3, 0x80, 0);
        if (fh == ~0ULL)
            continue;
        int valid = readfile(fh, hdr, 16, &nr, 0);
        closefile(fh);
        if (!valid || nr != 16 || (hdr[7]!=0 || !equal((char*)hdr,"TSARES2")) || *(u32*)(hdr + 8) != 2 ||
            *(u32*)(hdr + 12) != 140)
            continue;
        char p[520], ns[2][64];
        if (pathcat(p, directory, "\\") && append(p, files[count], 520))
            names_read(p, ns);
        else
            ns[0][0] = ns[1][0] = 0;
        copystr(names_a[count], ns[0][0]?ns[0]:"Unknown P1",64);
        copystr(names_b[count], ns[1][0]?ns[1]:"Unknown P2",64);
        format_filetime(stamps[count],32,*(u32*)(fd+20),*(u32*)(fd+24));
        copystr(exts[count],extptr(files[count]),8);
        snprint(labels[count],160,"%-23.23s  VS  %-23.23s     %s     %7u     .%s##r%u",
          names_a[count], names_b[count], stamps[count], frames[count],exts[count],count);
        labels[count][159]=0;
        count++;
    } while (count < 64 && findnext(h, fd));
    findclose(h);
}
static void choose(int i)
{
    if (i < 0 || i >= count || request)
        return;
    if (pathcat(pending_path, directory, "\\") && append(pending_path, files[i], 520))
    {
        request = 1;
        library_open = 0;
    }
}
API int consume(void)
{
    if (!request)
        return 0;
    request = 0;
    if (active || !home())
        return 0;
    copystr(selected, pending_path, 520);
    return 1;
}
static void pos(float x, float y, float px, float py)
{
    u8* g = imguipp ? *imguipp : 0;
    if (!g)
        return;
    float* display = (float*)(g + 0x10);
    *(u32*)(g + 0x1cf0) |= 1;
    *(u32*)(g + 0x1cf4) = 1;
    *(float*)(g + 0x1d00) = display[0] * x;
    *(float*)(g + 0x1d04) = display[1] * y;
    *(float*)(g + 0x1d08) = px;
    *(float*)(g + 0x1d0c) = py;
}
static int btn(const char* s)
{
    return button(s, size, 0) & 1;
}
static void txt(const char* s)
{
    text(s, 0, 1);
}
static int btnsz(const char* s, float w, float h)
{
    float oldw = size[0], oldh = size[1];
    size[0] = w;
    size[1] = h;
    int r = btn(s);
    size[0] = oldw;
    size[1] = oldh;
    return r;
}

/* Colors are local to replay rendering: never change the global lobby theme. */
static float saved_colors[24][4];
static float saved_style[3];
static void color(int idx,float r,float g,float b,float a)
{
    float* c=(float*)(*imguipp+0x1620+idx*16);
    c[0]=r;c[1]=g;c[2]=b;c[3]=a;
}
static void replay_style_begin(void)
{
    float* c=(float*)(*imguipp+0x1620);
    for(int i=0;i<24;i++) for(int j=0;j<4;j++) saved_colors[i][j]=c[i*4+j];
    float* st=(float*)(*imguipp+0x1594);
    for(int i=0;i<3;i++) saved_style[i]=st[i];
    st[0]=10.f;st[1]=6.f;st[2]=0.f;
    color(0,.96f,.96f,.94f,1); color(1,.66f,.67f,.69f,1);
    color(2,.025f,.028f,.038f,.82f);color(3,.025f,.028f,.038f,.82f);
    color(4,.07f,.075f,.09f,.98f);color(5,.42f,.39f,.29f,.95f);
    color(7,.13f,.14f,.16f,1);color(8,.23f,.24f,.27f,1);color(9,.38f,.34f,.22f,1);
    color(10,.10f,.11f,.14f,1);color(11,.15f,.16f,.20f,1);color(12,.10f,.11f,.14f,1);
    color(21,.18f,.19f,.22f,.95f);color(22,.36f,.34f,.27f,1);color(23,.48f,.41f,.22f,1);
}
static void replay_style_end(void)
{
    float* c=(float*)(*imguipp+0x1620);
    for(int i=0;i<24;i++) for(int j=0;j<4;j++) c[i*4+j]=saved_colors[i][j];
    float* st=(float*)(*imguipp+0x1594);
    for(int i=0;i<3;i++)st[i]=saved_style[i];
}
static void gold_text(const char* t)
{
    color(0,1.f,.81f,.30f,1);txt(t);color(0,.96f,.96f,.94f,1);
}
/* Lobby-inspired slate ribbons: the silhouette is drawn separately from the
 * invisible hit target; white selection and red chevron echo the native menu. */
typedef union {u64 raw;float xy[2];} ReplayPoint;
static void rect(float x,float y,float w,float h,u32 rgba)
{
    if(w<=0||h<=0)return;
    ReplayPoint a,b;a.xy[0]=x;a.xy[1]=y;b.xy[0]=x+w;b.xy[1]=y+h;
    render_frame(a.raw,b.raw,rgba,0,0.f);
}
static void ribbon(float x,float y,float w,float h,int focus)
{
    const float cut=h*.35f;
    const u32 base=focus?0xfff3f3f5:0xe754504c;
    const u32 top=focus?0xffffffff:0xe78a8580;
    for(int i=0;i<16;i++){
        const float yy=h*i/16.f,hh=h*(i+1)/16.f-yy;
        const float l=cut*i/16.f,r=cut*(15-i)/16.f;
        rect(x+l,y+yy,w-l-r,hh,i<2?top:base);
    }
    if(focus){
        rect(x+cut,y+h-2,w-2*cut,2,0xff3d36e9);
        /* Native-menu-like red pointer, tucked against the slanted left edge. */
        for(int i=0;i<12;i++){
            float k=(float)i/11.f;float q=k<=.5f?k*2:(1-k)*2;
            rect(x+cut+3,y+h*.31f+i*h*.032f,2+q*h*.16f,h*.032f+0.5f,0xff3d36e9);
        }
    }
}
static int replay_button(const char* label,float w,float h,int focus)
{
    ReplayPoint p;p.raw=cursor_screen();
    ribbon(p.xy[0],p.xy[1],w,h,focus);
    color(21,0,0,0,0);color(22,1,1,1,.10f);color(23,1,1,1,.16f);
    if(focus)color(0,.045f,.045f,.055f,1);
    int r=btnsz(label,w,h);
    color(21,.18f,.19f,.22f,.95f);color(22,.36f,.34f,.27f,1);color(23,.48f,.41f,.22f,1);color(0,.96f,.96f,.94f,1);
    return r;
}
static void window_size(float w,float h)
{
    u8* g=*imguipp;*(u32*)(g+0x1cf0)|=2;*(u32*)(g+0x1cf8)=1;
    *(float*)(g+0x1d10)=w;*(float*)(g+0x1d14)=h;
}
static void set_status(const char* s)
{
    copystr(status, s, 160);
}
static int path_for(char* out, int i)
{
    return i >= 0 && i < count && pathcat(out, directory, "\\") && append(out, files[i], 520);
}
static void fix_selection(void)
{
    if (selection >= count)
        selection = count - 1;
    if (selection < 0)
        selection = 0;
    page = selection / 8;
}
static void open_library(void)
{
    scan();
    selection = 0;
    action = 0;
    dialog = 0;
    status[0] = 0;
    library_open = 1;
}
/* Restore selection only after the native transition is over. A reload
 * for Restart or Watch must retain priority over returning to the library. */
static int return_to_library(void)
{
    if(!return_library_pending || active || reload_wait || seek_pending || request || !home())
        return 0;
    return_library_pending=0;
    open_library();
    char path[520];
    for(int i=0;i<count;i++)if(path_for(path,i)&&equal(path,selected)){selection=i;break;}
    fix_selection();
    if(lobbyp&&*lobbyp){*(int*)(*lobbyp+0x580)=4;*(u32*)(*lobbyp+0x574)|=3;}
    logger("Replay V12: returned to replay library\n");
    return 1;
}
static void start_rename(void)
{
    if (selection >= count)
        return;
    copystr(renamebuf, files[selection], 128);
    unsigned i = 0;
    while (renamebuf[i])
        i++;
    if (i > 4 && equal(renamebuf + i - 4, ".tsr"))
        renamebuf[i - 4] = 0;
    dialog = 1;
    status[0] = 0;
}
static int valid_filename(const char* s)
{
    unsigned n = 0;
    for (; s[n]; n++)
    {
        unsigned char ch = s[n];
        if (ch < 32 || ch == '<' || ch == '>' || ch == ':' || ch == '"' || ch == '/' ||
            ch == '\\' || ch == '|' || ch == '?' || ch == '*')
            return 0;
    }
    return n && n < 120 && s[0] != '.' && s[n - 1] != '.' && s[n - 1] != ' ';
}
static void rename_selected(void)
{
    char old[520], dest[520], on[520], dn[520];
    if (!path_for(old, selection) || !valid_filename(renamebuf))
    {
        set_status("Invalid filename.");
        return;
    }
    if (!pathcat(dest, directory, "\\") || !append(dest, renamebuf, 520) ||
        !append(dest, ".tsr", 520))
    {
        set_status("Path too long.");
        return;
    }
    if (equal(old, dest))
    {
        dialog = 0;
        return;
    }
    if (!pathcat(on, old, ".names") || !pathcat(dn, dest, ".names"))
    {
        set_status("Path too long.");
        return;
    }
    if (attributes(dest) != ~0u || attributes(dn) != ~0u)
    {
        set_status("Name already exists.");
        return;
    }
    int meta = attributes(on) != ~0u;
    if (meta && !movefile(on, dn, 0))
    {
        set_status("Could not rename metadata.");
        return;
    }
    if (!movefile(old, dest, 0))
    {
        if (meta && !movefile(dn, on, 0))
            set_status("Rename failed; metadata recovery needed.");
        else
            set_status("Could not rename replay.");
        return;
    }
    dialog = 0;
    scan();
    fix_selection();
    set_status("Replay renamed.");
}
static void delete_selected(void)
{
    char p[520], meta[520];
    if (!path_for(p, selection))
        return;
    if (!deletefile(p))
    {
        set_status("Could not delete replay.");
        return;
    }
    int ok = 1;
    if (pathcat(meta, p, ".names") && attributes(meta) != ~0u)
        ok = deletefile(meta);
    dialog = 0;
    scan();
    fix_selection();
    set_status(ok ? "Replay deleted." : "Replay deleted; metadata could not be removed.");
}
static void run_action(void)
{
    if (selection >= count)
        return;
    if (action == 0)
        choose(selection);
    else if (action == 1)
        start_rename();
    else
    {
        dialog = 2;
        status[0] = 0;
    }
}
static void init_menu(void)
{
    if (menu_ready)
        return;
    for (int i = 0; i < 4; i++)
    {
        menu_labels[i] = native_labels[i];
        menu_desc[i] = native_desc[i];
    }
    menu_labels[4] = "REPLAYS";
    menu_desc[4] = "Watch, rename or delete saved local replays.";
    menu_labels[5] = native_labels[4];
    menu_desc[5] = native_desc[4];
    menu_ready = 1;
}
API const char* menu_render(void* a, void* b)
{
    init_menu();
    if (library_open)
        return "Select a replay. Play, rename or delete. Back to return.";
    return native_render(a, b);
}
API void menu_input(u8* p, u8* k)
{
    if (!p || !k)
        return;
    if(return_to_library())return; /* do not dispatch the exit button to the library */
    if (library_open)
    {
        if (k[5])
        {
            if (dialog)
                dialog = 0;
            else
                library_open = 0;
            return;
        }
        if (dialog)
        {
            if (k[4])
            {
                if (dialog == 2)
                    delete_selected();
                else if (dialog == 1)
                    rename_selected();
            }
            return;
        }
        if (k[0] && count)
        {
            selection = (selection + count - 1) % count;
            fix_selection();
        }
        else if (k[1] && count)
        {
            selection = (selection + 1) % count;
            fix_selection();
        }
        if (k[2])
            action = (action + 2) % 3;
        else if (k[3])
            action = (action + 1) % 3;
        if (k[4])
            run_action();
        return;
    }
    int i = *(int*)(p + 0x580);
    if (i < 0 || i > 5)
        i = 0;
    if (k[0] && !k[1])
        i = (i + 5) % 6;
    else if (k[1] && !k[0])
        i = (i + 1) % 6;
    if (i == 4 && k[4] && !k[5])
    {
        *(int*)(p + 0x580) = 4;
        *(u32*)(p + 0x574) |= 3;
        open_library();
        return;
    }
    native_input(p, k);
}
static void line(void)
{
    sameline(-1.f);
}
static void table_cell(float x,float y,const char* v)
{
    float pt[2]={x,y};setcursor_screen(pt);txt(v);
}
static int replay_row(int i,float row,float z)
{
    union{u64 raw;float xy[2];} origin,after;
    origin.raw=cursor_screen();char key[24],name[64],num[24];
    snprint(key,24,"##r%d",i);
    int chosen=i==selection;
    int hit=replay_button(key,row,44*z,chosen);
    after.raw=cursor_screen();
    if(chosen)color(0,.07f,.07f,.09f,1);
    float x=origin.xy[0], y=origin.xy[1]+12*z;
    snprint(name,64,"%.23s",names_a[i]);table_cell(x+27*z,y,name);
    snprint(name,64,"%.23s",names_b[i]);table_cell(x+row*.30f,y,name);
    table_cell(x+row*.54f,y,stamps[i]);snprint(num,24,"%u",frames[i]);table_cell(x+row*.79f,y,num);
    snprint(num,24,".%s",exts[i]);table_cell(x+row*.91f,y,num);
    color(0,.96f,.96f,.94f,1);setcursor_screen(after.xy);
    return hit;
}
static void table_headers(float row,float z)
{
    union{u64 raw;float xy[2];} origin,after;
    origin.raw=cursor_screen();gold_text("PLAYER 1");after.raw=cursor_screen();
    float x=origin.xy[0],y=origin.xy[1];color(0,1.f,.81f,.30f,1);
    table_cell(x+row*.30f,y,"PLAYER 2");table_cell(x+row*.54f,y,"DATE / TIME");table_cell(x+row*.79f,y,"FRAMES");table_cell(x+row*.91f,y,"TYPE");
    color(0,.96f,.96f,.94f,1);setcursor_screen(after.xy);
}
static void draw_library(void)
{
    u8* g=*imguipp;float* w=(float*)(g+0x10);float scale=w[1]/1080.f;
    if(scale<.65f)scale=.65f; if(scale>2.f)scale=2.f;
    float width=w[0]*.86f, row=width-32*scale;
    replay_style_begin();pos(.5f,.51f,.5f,.5f);window_size(width,w[1]*.77f);
    if(begin("##ReplayLibraryV11",0,0x103)&1)
    {
        font_scale(2.55f*scale);txt("REPLAYS");
        font_scale(1.50f*scale);char l[256];
        snprint(l,256,"LOCAL REPLAY LIBRARY     /     %d MATCHES     /     PAGE %d OF %d",count,page+1,count?(count+7)/8:1);txt(l);
        table_headers(row,scale);
        if(!count)txt("No saved replays.");
        for(int i=page*8;i<count&&i<(page+1)*8;i++)
        {
            if(replay_row(i,row,scale)){selection=i;dialog=0;}
        }
        if(page>0&&replay_button("PREVIOUS",144*scale,36*scale,0)){page--;selection=page*8;}line();
        if((page+1)*8<count&&replay_button("NEXT",144*scale,36*scale,0)){page++;selection=page*8;}line();
        if(replay_button("REFRESH",144*scale,36*scale,0)){scan();fix_selection();}line();
        if(replay_button("BACK",144*scale,36*scale,0)){library_open=0;dialog=0;}
        if(count){
            gold_text("SELECTED MATCH");
            snprint(l,256,"%.46s  vs  %.46s    |    %s    |    %u frames",names_a[selection],names_b[selection],stamps[selection],frames[selection]);txt(l);
            font_scale(1.15f*scale);snprint(l,256,"File: %.200s",files[selection]);txt(l);font_scale(1.40f*scale);
            if(!dialog){
                if(replay_button("PLAY",row/3-10*scale,44*scale,action==0)){action=0;run_action();}line();
                if(replay_button("RENAME",row/3-10*scale,44*scale,action==1)){action=1;run_action();}line();
                if(replay_button("DELETE",row/3-10*scale,44*scale,action==2)){action=2;run_action();}
            }
        }
        if(dialog==1){txt("Rename replay (without .tsr)");inputtext("##rename",renamebuf,128,0,0,0);if(replay_button("SAVE",150*scale,36*scale,1))rename_selected();line();if(replay_button("CANCEL",150*scale,36*scale,0))dialog=0;}
        else if(dialog==2){gold_text("Permanently delete this replay?");if(replay_button("CONFIRM DELETE",220*scale,36*scale,0))delete_selected();line();if(replay_button("CANCEL",150*scale,36*scale,1))dialog=0;}
        if(status[0])txt(status);
        font_scale(1.15f*scale);txt("D-PAD  Select match / action     A  Confirm     B  Back");
    }
    end();replay_style_end();
}
/* A seek backwards must restore the initial state and replay every input.
 * Do not rewind by writing a frame index or restoring a stale online slot. */
static void seek_to(u32 target, int reload, int stop)
{
    if (!total || exiting || reload_wait || exit_request)
        return;
    rewind_request=0;replay_notice[0]=0;
    if (target >= total)
        target = total - 1;
    if (!advance)
        restore_speed = speed >= 1 && speed <= 8 ? speed : 1;
    seek_stop = stop;
    step_once = 0;
    paused = 0;
    if (reload || takeover)
    {
        takeover = 0;
        restart_target = target;
        advance = 0;
        reload_wait = 1;
        exit_request = 1;
    }
    else if(target<current){copystr(replay_notice,"Backward seek limited to retained frames; use Rewind",160);paused=1;}
    else if (target == current)
    {
        advance = 0;
        speed = restore_speed;
        paused = stop;
    }
    else
    {
        advance = target;
        speed = 8;
    }
}

static void take_side(u32 side)
{
    if (advance || reload_wait || exit_request || exiting)
        return;
    clear_history();
    takeover = side;
    speed = 1;
    paused = 0;
    step_once = 0;
}

/* Native 16-slot ring, conservatively allow eight frames of history. */
static int snapshot_valid(int f)
{
    if(f<0||snapshot_tags[f&15]!=f||!native_slots)return 0;
    u8* sl=native_slots+(f&15)*0x1c110;
    return *(int*)sl==f && *(u64*)(sl+8) && *(u64*)(sl+16) && *(int*)(sl+0x1c028)>0;
}
/* Every candidate is checked against the native slot AND the local replay
 * tag. An isolated missing slot does not make older valid states unusable:
 * restore + one headless tick + one drawn tick needs only that anchor. */
static int available_rewind(u32 frame,int wanted)
{
    if(wanted>8)wanted=8;
    for(int n=wanted;n>0;--n)
        if(frame>(u32)n+1 && snapshot_valid((int)frame-n-2))return n;
    return 0;
}
static int retained_depth(u32 frame)
{
    return available_rewind(frame,8);
}
static void rewind_frames(int n)
{
    if(!active||!battle()||takeover||advance||reload_wait||exit_request||exiting||rewind_request)return;
    if(n<1||n>8)return;
    int actual=available_rewind(current,n);
    if(!actual){
        copystr(replay_notice,"No saved frames yet | Play at x1",160);
        logger("Replay V13: no rewind anchor current=%u request=%d saved=%u failed=%u\n",current,n,saved_ok,saved_fail);
        return;
    }
    rewind_wanted=n;rewind_used=actual;
    rewind_request=(int)current-actual+1; paused=1;step_once=0;
    replay_notice[0]=0;
}
static int apply_rewind(int frame,int* extra)
{
    int target=rewind_request-1;rewind_request=0;
    int start=target-2, draw_at=target-1;
    if(target>=frame||(!native_mainp||!*native_mainp)||(!native_busyp||*native_busyp)||!snapshot_valid(start)){
        copystr(replay_notice,"Rewind unavailable: no valid native state",160);return 0;
    }
#ifndef HOST_TEST
    u8* replay=*(u8**)0x140d4d9d8ULL;
    if(!replay){copystr(replay_notice,"Replay state unavailable",160);return 0;}
#endif
    u32 before=resim_count;
    resim_active=1;resim_frame=-1;
    native_resim(start,draw_at);
    resim_active=0;
    if(resim_count!=before+1 || resim_frame!=start){copystr(replay_notice,"Native rewind did not complete",160);return 0;}
#ifndef HOST_TEST
    *(int*)(replay+0x54)=draw_at;
#endif
    /* Draw exactly one live tick after the headless restore, then freeze at target. */
    current=draw_at;paused=1;step_once=1;speed=1;
    for(int i=0;i<16;i++)if(snapshot_tags[i]>=draw_at)snapshot_tags[i]=-1;
    if(rewind_used<rewind_wanted)
        snprint(replay_notice,160,"Rewind %d/%dF | History limit",rewind_used,rewind_wanted);
    else replay_notice[0]=0;
    logger("Replay V13: restored frame %d; draw next %d; target %d; requested %d; available %d\n",start,draw_at,target,rewind_wanted,rewind_used);
    if(extra)*extra=0;
    return 1;
}
/* Refresh only from the engine's cursor. This also runs after the native
 * catch-up loop and Rollback_ReSimulate, unlike the old UI counter. */
API int frame_start_hook(void)
{
    int frame = native_frame_start();
    if (active && frame >= 0 && (u32)frame <= total)
        current = (u32)frame;
    return frame;
}

/* Only the spectator call site is redirected. Online rollback stays native.
 * The assembly hook captures the engine's actual per-resimulation frame. */
API void resim_hook(int from, int to)
{
    if (!active)
    {
        native_resim(from, to);
        return;
    }
    resim_active = 1;
    resim_frame = -1;
    native_resim(from, to);
    resim_active = 0;
}

/* Called at a native frame boundary. 255 is our private sentinel; the
 * trampoline presents a frozen frame instead of entering SpectateStep. */
API int step_decide(int frame, int action_step, int* extra)
{
    if (!active)
        return step_old(frame, action_step, extra);
    if (frame < 0)
        return step_old(frame, action_step, extra);
    current = (u32)frame;
    if(rewind_request&&action_step==5){apply_rewind(frame,extra);if(extra)*extra=0;return frozen_scene();}
    if (advance && current >= advance)
    {
        advance = 0;
        speed = restore_speed;
        paused = seek_stop;
        seek_stop = 0;
    }
    if (exit_request || exiting)
    {
        if (extra)
            *extra = 0;
        return frozen_scene();
    }
    if (paused && !step_once)
    {
        if (extra)
            *extra = 0;
        return frozen_scene();
    }
    if (current >= total)
    {
        if (extra)
            *extra = 0;
        return 3;
    }
    int result = step_old(frame, action_step, extra);
    if (extra && result == 1)
    {
        *extra = (int)replay_extra(current, total, advance, step_once ? 1 : (advance ? 8 : speed),
                                   takeover != 0);
    }
    if(result==1 && action_step==5 && !takeover && !advance && (speed==1||step_once)){
        if(native_mainp && *native_mainp && native_busyp && !*native_busyp){
            if(!snapshot_valid(frame)){
                native_save(frame);snapshot_tags[frame&15]=frame;
                if(snapshot_valid(frame)){
                    ++saved_ok;
                    if(saved_ok==1)logger("Replay V11: first valid snapshot at frame %d\n",frame);
                }else{
                    snapshot_tags[frame&15]=-1;++saved_fail;
                    if(saved_fail==1)logger("Replay V11: native save did not retain frame %d\n",frame);
                }
            }
        }else if(!reported_capture_gate){
            reported_capture_gate=1;
            logger("Replay V11: capture gate main=%d busy=%d\n",native_mainp&&*native_mainp?1:0,native_busyp&&*native_busyp?1:0);
        }
    }
    else if(result==1 && (takeover||advance||speed!=1))clear_history();
    if (step_once && result == 1)
    {
        step_once = 0;
        paused = 1;
    }
    if(result==1)live_scene();
    return result;
}

static void input_label(char* out, u32 n, u32 bits)
{
#define ADD_LABEL(token)                do                                  {                                       if (out[0])                             append(out, " ", n);           append(out, token, n);          } while (0)
    out[0] = 0;
    if (bits & 0x10u)
        ADD_LABEL("L");
    if (bits & 0x20u)
        ADD_LABEL("M");
    if (bits & 0x40u)
        ADD_LABEL("H");
    if (bits & 0x80u)
        ADD_LABEL("S");
    if (bits & 0x100u)
        ADD_LABEL("A1");
    if (bits & 0x200u)
        ADD_LABEL("A2");
    if (bits & 0x400u)
        ADD_LABEL("L+M");
    if (bits & 0x800u)
        ADD_LABEL("L+H");
    if (bits & 0x1000u)
        ADD_LABEL("M+H");
    if (bits & 0x2000u)
        ADD_LABEL("L+M+H");
    if (!out[0])
        copystr(out, "-", n);
#undef ADD_LABEL
}

static int transport_btn(int id, const char* text)
{
    char label[160];
    snprint(label, 160, "%s%s##t%d", hud_focus == id ? "> " : "", text, id);
    return btnsz(label, 88.f, 24.f);
}

static void do_transport(int id, u32 c)
{
    switch (id)
    {
        case 0:
            if (!advance && !reload_wait)
            {
                paused = !paused;
                step_once = 0;
                if(!paused)replay_notice[0]=0;
            }
            break;
        case 1:
            if (!advance && !reload_wait)
            {
                paused = 1;
                step_once = 1;
            }
            break;
        case 2:
            rewind_frames(1);
            break;
        case 3:
            seek_to(replay_target(c, total, 300), 0, 1);
            break;
        case 4:
            seek_to(0, 1, 0);
            break;
        case 5:
            if (!takeover && !advance)
                speed = speed >= 8 ? 1 : speed * 2;
            break;
        case 6:
            take_side(1);
            break;
        case 7:
            take_side(2);
            break;
        case 8:
            if (takeover)
                seek_to(c, 1, 0);
            break;
        case 9:
            showinputs = !showinputs;
            break;
        case 10:
            hidden = 1;
            break;
        case 12:
            rewind_frames(8);
            break;
        case 13:
            if(!takeover&&!advance)seek_to(replay_target(c,total,8),0,1);
            break;
        case 11:
            reload_wait = 0;
            advance = 0;
            rewind_request = 0;
            clear_history();
            exit_request = 1;
            paused = 0;
            break;
    }
}

/* XInput shortcuts are deliberately inactive during Take Over, except for
 * Back+X (return to recorded playback). A non-XInput device can use the
 * native replay-library navigation and the keyboard/mouse HUD. */
/* Logical bit outside the XInput wButtons field: right analog trigger. */
#define REPLAY_PAD_RT 0x10000u
static u32 replay_native_rt(u32 raw) { return (raw & 0x0800u) ? REPLAY_PAD_RT : 0; }
static u32 replay_xinput_rt(u8 rt) { return rt >= 128 ? REPLAY_PAD_RT : 0; }
static u32 native_pad_mask(void)
{
    u32 now=0;int has_native_di=0;
#ifndef HOST_TEST
    u8* pad=((u8*(*)(void))0x140001b00ULL)();
    if(pad){
        /* Frozen playback skips the normal game move. Poll an active DirectInput slot
           at that same game-thread boundary so its UI can resume without keyboard. */
        if(paused&&!takeover&&!step_once){
            int directinput=0;for(int i=0;i<4;i++){u8* slot=pad+0x58+i*0x2e0;if(slot[8]&&slot[0xb]==2)directinput=1;}
            if(directinput)((void(*)(void*))0x140514570ULL)(pad);
        }
        u32 raw=0;
        for(int i=0;i<4;i++){u8* slot=pad+0x58+i*0x2e0;if(slot[8]&&slot[0xb]){raw|=*(u32*)(slot+0x164);if(slot[0xb]==2)has_native_di=1;}}
        if(raw&0x10010)now|=1;if(raw&0x40040)now|=2;if(raw&0x80080)now|=4;if(raw&0x20020)now|=8;
        if(raw&((u32(*)(void*))0x140001a70ULL)(pad))now|=0x1000;
        if(raw&((u32(*)(void*))0x140001a50ULL)(pad))now|=0x2000;
        if(raw&0x8000)now|=0x4000;if(raw&0x1000)now|=0x8000;
        if(raw&0x100)now|=0x100;if(raw&0x200)now|=0x200;if(raw&1)now|=0x20;
        now|=replay_native_rt(raw);
    }
#endif
    if(!direct_pad && (!last_probe||clockms()-last_probe>1000)){
        last_probe=clockms();u64 m=getmodule("XINPUT1_3.dll");if(!m)m=getmodule("XINPUT1_4.dll");if(!m)m=getmodule("XINPUT9_1_0.dll");
        if(m)direct_pad=(u32(*)(u32,void*))getproc(m,"XInputGetState");
    }
    if(direct_pad){
        struct{u32 packet;unsigned short buttons;u8 lt,rt;short lx,ly,rx,ry;}p;
        u32 direct=0;int found=0;
        u64 ms=clockms();
        for(u32 i=0;i<4;i++)if(ms>=next_pad_probe[i]){
          if(!direct_pad(i,&p)){found=1;next_pad_probe[i]=0;direct|=p.buttons|replay_xinput_rt(p.rt);if(p.lx<-16000)direct|=4;else if(p.lx>16000)direct|=8;if(p.ly>16000)direct|=1;else if(p.ly<-16000)direct|=2;}
          else next_pad_probe[i]=ms+1000;
        }
        /* Independent hardware polling wins, so frozen native pad state cannot keep a key stuck. */
        if(found)now=has_native_di?(now|direct):direct;
    }
    return now;
}
static int transport_id(int i);
static void pad_transport(void)
{
    if(!focused()||!battle()||*phasep!=5||(pausep&&*pausep)){pad_primed=0;return;}
    u32 now=native_pad_mask();
    if(!pad_primed){pad_previous=now;pad_primed=1;return;}
    u32 pressed=now&~pad_previous;pad_previous=now;
    if(takeover){if((now&0x20)&&(pressed&0x4000))do_transport(8,current);return;}
    /* The compact HUD is a transport mode of its own. A/B/Y open the
     * full controls; X/RB/RT operate without opening it. Only one action
     * per edge, and a reveal never also confirms the selected item. */
    if(hidden){
        if(pressed&0x8000){toggle_hud();return;}
        if(pressed&(0x1000|0x2000)){hidden=0;return;}
        if(pressed&0x4000)do_transport(0,current);
        else if(pressed&REPLAY_PAD_RT)rewind_frames(1);
        else if(pressed&0x200)do_transport(1,current);
        return;
    }
    if(pressed&0x8000){toggle_hud();return;}
    if(pressed&0x4000)do_transport(0,current);
    if(pressed&(0x100|REPLAY_PAD_RT))rewind_frames(1);
    else if(pressed&0x200)do_transport(1,current);
    if(pressed&1)hud_focus=(hud_focus+7)%14;
    else if(pressed&2)hud_focus=(hud_focus+7)%14;
    else if(pressed&4)hud_focus=(hud_focus+13)%14;
    else if(pressed&8)hud_focus=(hud_focus+1)%14;
    if(pressed&0x1000)do_transport(transport_id(hud_focus),current);
}
static int transport_id(int i)
{
    switch(i){case 0:return 0;case 1:return 1;case 2:return 2;case 3:return 12;case 4:return 13;case 5:return 3;case 6:return 5;
    case 7:return 6;case 8:return 7;case 9:return 8;case 10:return 9;case 11:return 10;case 12:return 4;default:return 11;}
}
static const char* transport_label(int id,char* buf)
{
    switch(id){case 0:return paused?"RESUME":"PAUSE";case 1:return "+1F";case 2:return "-1F";case 3:return "+5S";
    case 4:return "RESTART";case 5:snprint(buf,64,"SPEED x%u",speed);return buf;case 6:return "TAKE P1";case 7:return "TAKE P2";
    case 8:return "WATCH";case 9:return showinputs?"HIDE INPUTS":"INPUTS";case 10:return "HIDE HUD";case 11:return "EXIT";case 12:{int n=retained_depth(current);if(n==8)return "-8F";if(!n)return "-8F --";snprint(buf,64,"-%dF MAX",n);return buf;}default:return "+8F";}
}
/* Compact overlay, scaled for the viewport; library keeps its V11 design. */
static float hud_scale(float w,float h)
{
    float z=h/1080.f;
    if(w/1920.f<z)z=w/1920.f;
    if(z<.45f)z=.45f;if(z>2.f)z=2.f;
    return z;
}
static float hud_width(float w,float z,int mini)
{
    float desired=(mini?420.f:1024.f)*z;
    if(desired>w*.94f)desired=w*.94f;
    return desired;
}
static float hud_height(float z,int mini,int has_inputs,int notice)
{
    (void)notice;
    return (mini?14.f:20.f)+z*(mini?22.f:82.f+(has_inputs?18.f:0.f));
}
static void draw_transport(int mini)
{
    float* w=(float*)(*imguipp+0x10);float z=hud_scale(w[0],w[1]);
    float width=hud_width(w[0],z,mini),inside=width-20.f;
    char l[256],a[96],b[96],rate[64];u32 c=current<total?current:total;
    if(mini){
        font_scale(1.05f*z);
        snprint(l,256,"Y HUD   A MENU   |   X %s   |   RB +1   RT -1",paused?"PLAY":"PAUSE");
        if(replay_button(l,inside,22*z,1))hidden=0;
        return;
    }
    int bank=hud_focus/7;
    ReplayPoint origin;origin.raw=cursor_screen();
    rect(origin.xy[0],origin.xy[1],inside,23*z,0xb5222226);
    font_scale(1.18f*z);
    if(replay_button("PLAYBACK",103*z,23*z,!bank))hud_focus=0;
    line();if(replay_button("OPTIONS",95*z,23*z,bank))hud_focus=7;
    const char* mode=reload_wait?"LOAD":advance?"SEEK":paused?"PAUSED":takeover==1?"TAKE P1":takeover==2?"TAKE P2":"PLAY";
    snprint(l,256,"%s  x%u   |   %02u:%02u/%02u:%02u   |   %u/%u F   |   H %d/8",mode,speed,c/3600,c/60%60,total/3600,total/60%60,c,total,retained_depth(c));
    font_scale(1.18f*z);
    table_cell(origin.xy[0]+220*z,origin.xy[1]+4*z,l);
    ReplayPoint p=origin;p.xy[1]+=27*z;
    rect(p.xy[0],p.xy[1],inside,3*z,0xff55555b);
    if(total&&c)rect(p.xy[0],p.xy[1],inside*(float)c/(float)total,3*z,0xff3d36e9);
    p.xy[1]+=7*z;setcursor_screen(p.xy);
    bank=hud_focus/7;
    float bw=(inside-6*8.f-8.f)/7.f;
    font_scale(1.22f*z);
    for(int i=bank*7;i<bank*7+7;i++){
        int id=transport_id(i);const char* label=transport_label(id,rate);
        snprint(l,256,"%s###control%d",label,id);
        if(replay_button(l,bw,26*z,i==hud_focus)){hud_focus=i;do_transport(id,c);}
        if(i%7!=6)line();
    }
    if(showinputs&&input_valid&&c>0&&c<=input_valid){font_scale(1.12f*z);input_label(a,96,inputs[c-1][0]);input_label(b,96,inputs[c-1][1]);snprint(l,256,"P1 %s   |   P2 %s",a,b);txt(l);}
    font_scale(1.05f*z);
    if(replay_notice[0])gold_text(replay_notice);
    else txt("D-PAD Select   A Confirm   X Pause   RT -1   RB +1   Y HUD");
}

/* Mirror the native training pause capture, but reuse the GPU texture.
 * Both full and cached EndScene submissions can be the first to see a
 * newly simulated game frame. Never capture an already-overlaid freeze. */
static void** com_methods(void* object) { return *(void***)object; }
static void release_com(void* object) { if(object)((u32(*)(void*))com_methods(object)[2])(object); }
static void forget_clean_texture(void)
{
    if(clean_owned && native_pause_texture==clean_owned){release_com(clean_owned);native_pause_texture=0;}
    clean_owned=0;clean_valid=0;clean_w=clean_h=clean_format=0;
}
static int copy_clean_scene(void* device,int can_resize)
{
    void* back=0;void* surface=0;u32 desc[8]={0};int ok=0;
    if(!device)return 0;
    void** d=com_methods(device);
    if(((int(*)(void*,u32,u32,u32,void**))d[18])(device,0,0,0,&back)<0||!back)goto done;
    if(((int(*)(void*,u32*))com_methods(back)[12])(back,desc)<0||!desc[6]||!desc[7])goto done;
    if(native_pause_texture!=clean_owned){clean_owned=0;clean_valid=0;}
    if(!clean_owned||clean_w!=desc[6]||clean_h!=desc[7]||clean_format!=desc[0]){
        /* Cached ImGui data may still reference the old texture. Only replace
           it when the overlay is about to build a new frame. */
        if(!can_resize && (clean_owned||native_pause_texture))goto done;
        forget_clean_texture();
        if(native_pause_texture)goto done; /* Don't replace a native training texture. */
        if(((int(*)(void*,u32,u32,u32,u32,u32,u32,void**,void*))d[23])(device,desc[6],desc[7],1,1,desc[0],0,&native_pause_texture,0)<0||!native_pause_texture)goto done;
        clean_owned=native_pause_texture;clean_w=desc[6];clean_h=desc[7];clean_format=desc[0];
    }
    if(((int(*)(void*,u32,void**))com_methods(clean_owned)[18])(clean_owned,0,&surface)<0||!surface)goto done;
    ok=((int(*)(void*,void*,void*,void*,void*,u32))d[34])(device,back,0,surface,0,0)>=0;
 done:
    release_com(surface);release_com(back);return ok;
}
static int local_scene(void){return active&&battle()&&*phasep==5;}
static void capture_replay_scene(void* device,int can_resize)
{
    if(!local_scene()){
        if(can_resize){forget_clean_texture();clean_reset();}
        return;
    }
    if(!claim_live_scene())return;
    clean_valid=copy_clean_scene(device,can_resize);
    if(!clean_valid&&!clean_warned){clean_warned=1;logger("Replay V16: clean D3D9 capture failed; frozen background unavailable\n");}
    else if(clean_valid&&clean_warned){clean_warned=0;logger("Replay V16: clean D3D9 capture recovered\n");}
}
API void capture_hook(void* device)
{
    native_capture(device);
    capture_replay_scene(device,1);
}
API void cached_submit(void* draw_data,void* device)
{
    capture_replay_scene(device,0);
    native_submit(draw_data);
}
/* Restore the clean image outside BeginScene. This also cleans the buffer
 * when the native renderer reuses its cached ImGui draw data at high FPS. */
API int frozen_begin_hook(void* device)
{
    void** d=com_methods(device);
    clean_restored=0;
    if(local_scene()&&clean_frozen&&clean_valid&&clean_owned&&native_pause_texture==clean_owned){
        void* back=0;void* surface=0;
        if(((int(*)(void*,u32,u32,u32,void**))d[18])(device,0,0,0,&back)>=0&&back&&
           ((int(*)(void*,u32,void**))com_methods(clean_owned)[18])(clean_owned,0,&surface)>=0&&surface)
            clean_restored=((int(*)(void*,void*,void*,void*,void*,u32))d[34])(device,surface,0,back,0,0)>=0;
        release_com(surface);release_com(back);
        if(!clean_restored&&!restore_warned){restore_warned=1;logger("Replay V16: frozen StretchRect failed; using ImGui background fallback\n");}
    }
    return ((int(*)(void*))d[41])(device);
}
static void draw_clean_background(void)
{
    if(clean_restored||!clean_frozen||!clean_valid||!clean_owned||native_pause_texture!=clean_owned)return;
    void* bg=native_background_list();if(!bg)return;
    float zero[2]={0,0},uv1[2]={1,1};
    native_add_image(bg,clean_owned,zero,(float*)(*imguipp+0x10),zero,uv1,0xffffffffu);
}
API void draw(void)
{
    original_draw();
    if (!enabledp || !*enabledp || !imguipp || !*imguipp)
        return;
    if (active && battle() && *phasep == 5)
    {
        u8* context = *imguipp;
        if (!claim_hud_frame(context, *(u32*)(context + 0x1b88)))
            return;
        /* Latch the mode once: a mouse click changes the next render frame,
         * never the geometry of an already submitted ImGui window. */
        int mini = hidden != 0;
        draw_clean_background();
        replay_style_begin();
        float* w=(float*)(context+0x10);
        float z=hud_scale(w[0],w[1]);
        pos(.5f,.885f,.5f,1.f);
        window_size(hud_width(w[0],z,mini),hud_height(z,mini,showinputs,replay_notice[0]!=0));
        if(begin("##ReplayHUDV15",0,0x103)&1)draw_transport(mini);
        end();replay_style_end();
        return;
    }
    if (!home() || active)
    {
        library_open = 0;
        return;
    }
    return_to_library();
    if (library_open)
        draw_library();
}
API void tick_extra(void)
{
    if (!active)
    {
        last_active = 0;
        paused = 0;
        step_once = 0;
        if (!seek_pending)
            advance = 0;
        try_names();
        if (reload_wait && home() && !request)
        {
            copystr(pending_path, selected, 520);
            seek_pending = 1;
            request = 1;
            reload_wait = 0;
            logger("Replay V7: reloading to frame %u\n", restart_target);
        }
        return_to_library();
        return;
    }
    if (!battle())
        return;
    last_active = 1;
    if (advance)
        speed = 8;
    unsigned k = 0;
    if (getkey(0x20) & 0x8000)
        k |= 1;
    if (getkey(0x48) & 0x8000)
        k |= 2;
    if (getkey(0x25) & 0x8000)
        k |= 4;
    if (getkey(0x27) & 0x8000)
        k |= 8;
    if (focused())
    {
        unsigned pressed = k & ~keys;
        if ((pressed & 1) && *phasep == 5 && !advance && !reload_wait)
        {
            paused = !paused;
            step_once = 0;
            if(!paused)replay_notice[0]=0;
        }
        if (pressed & 2)
            toggle_hud();
        if (pressed & 4)
            rewind_frames(1);
        if (pressed & 8)
            do_transport(1,current);
    }
    keys = k;
    pad_transport();
    if (exiting)
        return;
    if (exit_request || (total && current >= total) || (resultflag && current > 0))
    {
        paused = 0;
        exit_request = 0;
        exiting = 1;
        if (pausep)
            *pausep = 0;
        logger("Replay V7: local exit at frame %u / %u\n", current, total);
        leave();
    }
}
