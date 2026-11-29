/*
 * Syndicate recomp - host, built once per lifted program (SYND_PROG: main,
 * syndicate, intro).
 *
 * The program's lifted code runs on pcrecomp's DOS/4GW host (runtime/dos32),
 * which answers DOS, DPMI, the BIOS, the VGA, the timer, the keyboard and the
 * mouse. This file is the window around it (pcrecomp's presenter,
 * runtime/present: F12 scaling, F11 fullscreen, F9 color, F10 settings, the
 * pad, syndicate.ini for all three programs), the frame dos32 composes, the
 * keyboard and mouse into it, and the switches test runs use.
 *
 * main is the American Revolt data disk's MAIN.EXE (DATADISK\), syndicate
 * Syndicate's own (SYNDICAT\). Either runs `intro` itself at start; the host
 * answers that exec by running intro.exe beside it.
 *
 * The game runs in a data folder (default `data`), a copy of `game` made on
 * the first run, so saves never touch your copy of the game.
 *
 * Its sound is Miles' AIL/32: the game's own copy of the API loads two
 * drivers, DATA\GAMEFM.DLL (the music, on an AdLib's FM chip) and
 * DATA\GAMEDG.DLL (the effects, on a Sound Blaster's DSP), lifted with it
 * (run_lift.py DRIVERS). pcrecomp's sb.c is the card, at the drivers' 220h,
 * IRQ 7, DMA 1, its FM chip on ymfm's OPL3. --mute (or PCRECOMP_MUTE=1) opens
 * no sound device, and --wav FILE then writes the mix. --nosound takes the
 * card off the bus and passes the game its own /s; so does a headless run
 * unless --wav asks for the sound.
 *
 *   main [--game DIR] [--data DIR] [--args A] [--headless] [--seconds S]
 *        [--shot S FILE]... [--keys "S:key,..."] [--mailbox FILE] [--log]
 *        [--mute] [--wav FILE] [--nosound]
 *        [--scale MODE] [--look natural|vivid] [--fullscreen] [--windowed] [--gdi] [--no-pad]
 *
 * --keys presses a key at S seconds of guest time: enter space esc up down
 * left right ctrl alt shift tab y n f1..f10, 1..9, a..z; key+S holds it S seconds.
 * click@X;Y clicks, rclick@X;Y right-clicks and move@X;Y moves the mouse, in
 * screen pixels.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dos32.h"
#include "audio.h"
#include "sb.h"
#include "present/present.h"

extern const uint32_t recomp_image_base, recomp_image_size, recomp_image_stack, recomp_entry_va;
extern const uint8_t recomp_image[];
extern const dos32_module recomp_modules[];
extern const int recomp_module_count;

static dos32_config cfg;
static int headless, mute, nosound;
static const char* wav;
static double seconds;
static volatile LONG exit_code;

/* ---- test runs ------------------------------------------------------------ */

typedef struct { double at; char what[MAX_PATH]; } due_t;
static due_t shots[256], keys[1024];
static int nshots, nkeys, ishot, ikey, held_key, mouse_x, mouse_y;   /* held_key -1: the mouse button */
static double release_at;
static uint32_t frame[1280 * 1024];


/* A mission draws its 640x400 view 40 lines down the 640x480 screen, with the
 * mouse ranged 0..399 over it: screen pixels to that range. */
static void synd_mouse(int x, int y, int b) {
    if (dos32_video_mode() == 0x12) {
        y -= 40;
        y = y < 0 ? 0 : y > 399 ? 399 : y;
        y = (y * 480 + 399) / 400;
    }
    dos32_mouse(x, y, b);
}
static int key_code(const char* k) {
    static const struct { const char* n; int sc; } t[] = {
        {"enter",0x1C},{"space",0x39},{"esc",0x01},{"up",0xE048},{"down",0xE050},
        {"left",0xE04B},{"right",0xE04D},{"ctrl",0x1D},{"alt",0x38},{"shift",0x2A},
        {"tab",0x0F},{"y",0x15},{"n",0x31},{"f1",0x3B},{"f2",0x3C},{"f3",0x3D},{"f4",0x3E},
        {"f5",0x3F},{"f6",0x40},{"f7",0x41},{"f8",0x42},{"f9",0x43},{"f10",0x44}};
    for (unsigned i = 0; i < sizeof t / sizeof t[0]; i++) if (!_stricmp(k, t[i].n)) return t[i].sc;
    if (k[0] == '0' && k[1] == 'x') return (int)strtol(k, NULL, 16);   /* a raw scancode */
    if (k[0] >= '1' && k[0] <= '9' && !k[1]) return 0x02 + (k[0] - '1');
    if (k[0] == '0' && !k[1]) return 0x0B;
    if (k[0] && !k[1]) {
        static const char row[] = "qwertyuiop\0\0\0\0asdfghjkl\0\0\0\0\0zxcvbnm";
        const char* p = memchr(row, k[0] | 0x20, sizeof row);
        if (p) return 0x10 + (int)(p - row);
    }
    return 0;
}

static void write_bmp(const char* path) {
    int w, h;
    if (!dos32_frame(frame, 1280, 1024, &w, &h)) { printf("[shot] no graphics mode yet (mode %02X)\n", dos32_video_mode()); return; }
    FILE* f = fopen(path, "wb");
    if (!f) return;
    uint32_t stride = ((uint32_t)w * 3 + 3) & ~3u, size = stride * h;
    BITMAPINFOHEADER bh = { sizeof bh, w, h, 1, 24, BI_RGB };
    BITMAPFILEHEADER fh = { 0x4D42, sizeof fh + sizeof bh + size, 0, 0, sizeof fh + sizeof bh };
    fwrite(&fh, sizeof fh, 1, f);
    fwrite(&bh, sizeof bh, 1, f);
    uint8_t* row = calloc(1, stride);
    for (int y = h - 1; y >= 0; y--) {
        for (int x = 0; x < w; x++) {
            uint32_t p = frame[y * w + x];
            row[x * 3] = (uint8_t)p; row[x * 3 + 1] = (uint8_t)(p >> 8); row[x * 3 + 2] = (uint8_t)(p >> 16);
        }
        fwrite(row, stride, 1, f);
    }
    free(row);
    fclose(f);
    printf("[shot] %dx%d mode %02X -> %s\n", w, h, dos32_video_mode(), path);
}

/* At every retrace: what is due. */
static LARGE_INTEGER qpf, qp0;
static double now_s(void) {
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return (double)(t.QuadPart - qp0.QuadPart) / qpf.QuadPart;
}

/* The game's loops (the menus, a mission) ran as fast as a 486 let them:
 * here every frame takes at least 1/SYND_FPS s (default 24, a frame of three
 * of its 72.8 Hz timer ticks, the pace its own speed setting holds a mission
 * to). run_lift.py routes each program's end of frame here (PACED). 0 = flat out. */
static double pace_dt = 1.0 / 24;
void synd_pace(void) {
    static double last;
    double t = now_s();
    if (pace_dt > 0 && t - last < pace_dt) dos32_idle(pace_dt - (t - last));
    last = now_s();
}

/* --mailbox FILE: lines dropped into FILE while the game runs are done at
 * once, 0.4 s apart: a key or mouse action as in --keys, `shot PATH`,
 * `fps F` (frames a second, see synd_pace; 0 = flat out), `burst N DT PREFIX`, `where`
 * (the lifted function running and the code addresses on the guest stack)
 * or `quit`. The file is deleted when read. Drives a headless run step by step. */
static char mailbox[MAX_PATH];
static void read_mailbox(double t) {
    FILE* f = fopen(mailbox, "r");
    if (!f) return;
    char line[MAX_PATH];
    double at = t;
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        if (!strncmp(line, "shot ", 5)) write_bmp(line + 5);
        else if (!strncmp(line, "burst ", 6)) {   /* burst N DT PREFIX: N shots DT s apart, PREFIX00.bmp.. */
            int n; double dt; char pre[MAX_PATH];
            if (sscanf(line + 6, "%d %lf %259s", &n, &dt, pre) == 3)
                for (int k = 0; k < n && nshots < 256; k++, nshots++) {
                    shots[nshots].at = t + k * dt;
                    snprintf(shots[nshots].what, MAX_PATH, "%s%02d.bmp", pre, k);
                }
        }
        else if (!strcmp(line, "quit")) dos32_quit = 1;
        else if (!strcmp(line, "vga")) dos32_vga_dump();
        else if (!strncmp(line, "peek ", 5)) {   /* peek ADDR N: N guest dwords */
            unsigned a = 0, n = 1;
            sscanf(line + 5, "%x %u", &a, &n);
            printf("[peek] %08X:", a);
            for (unsigned k = 0; k < n && k < 64; k++) printf(" %08X", *(uint32_t*)dos32_mem(a + 4 * k));
            printf("\n");
        }
        else if (!strncmp(line, "fps ", 4)) pace_dt = atof(line + 4) > 0 ? 1.0 / atof(line + 4) : 0;
        else if (!strcmp(line, "where")) {   /* the lifted function running, and code addresses on the stack */
            extern uint32_t g_cur_func, g_esp;
            printf("[where] in 0x%08X, esp 0x%08X:", g_cur_func, g_esp);
            for (int k = 0; k < 64; k++) {
                uint32_t v = *(uint32_t*)dos32_mem(g_esp + 4 * k);
                if (v >= recomp_image_base && v < recomp_image_base + 0x50000) printf(" %08X", v);
            }
            printf("\n");
        }
        else if (line[0] && nkeys < 1024) {
            keys[nkeys].at = at;
            strcpy(keys[nkeys++].what, line);
            at += 0.4;
        }
    }
    fclose(f);
    remove(mailbox);
}

static void on_retrace(void) {
    double t = now_s();
    static int tick;
    if (mailbox[0] && ++tick % 14 == 0) read_mailbox(t);
    while (ishot < nshots && t >= shots[ishot].at) write_bmp(shots[ishot++].what);
    if (held_key && t >= release_at) {
        if (held_key < 0) synd_mouse(mouse_x, mouse_y, 0); else dos32_key(held_key, 0);
        held_key = 0;
    }
    while (!held_key && ikey < nkeys && t >= keys[ikey].at) {
        char* hold = strchr(keys[ikey].what, '+');   /* key+S: hold it S seconds */
        double dur = hold ? (*hold = 0, atof(hold + 1)) : 0.15;
        int mx, my;
        const char* w = keys[ikey].what;
        if (sscanf(w, "click@%d;%d", &mx, &my) == 2 || sscanf(w, "rclick@%d;%d", &mx, &my) == 2 ||
            sscanf(w, "move@%d;%d", &mx, &my) == 2) {
            int click = w[0] == 'c' ? 1 : w[0] == 'r' ? 2 : 0;   /* screen pixels of the 320x200 frame */
            printf("[keys] %.1fs %s\n", t, keys[ikey].what);
            ikey++;
            synd_mouse(mx, my, click);
            if (click) { held_key = -1; release_at = t + dur; mouse_x = mx; mouse_y = my; }
            continue;
        }
        int sc = key_code(keys[ikey].what);
        printf("[keys] %.1fs %s\n", t, keys[ikey].what);
        ikey++;
        if (sc) { dos32_key(sc, 1); held_key = sc; release_at = t + dur; }
    }
    if (seconds > 0 && t >= seconds) { printf("[synd] %.0f s: done\n", seconds); dos32_quit = 1; }
}

static int parse_due(const char* s, due_t* d, int n, int max) {
    while (s && *s && n < max) {
        char* end;
        d[n].at = strtod(s, &end);
        if (*end != ':') break;
        s = end + 1;
        int k = 0;
        while (*s && *s != ',' && k < MAX_PATH - 1) d[n].what[k++] = *s++;
        d[n].what[k] = 0;
        n++;
        if (*s == ',') s++;
    }
    return n;
}

/* ---- the sound drivers ----------------------------------------------------- */

/* The game's DLL_load(source, flags, dest) (run_lift.py DLL_LOAD): handed one
 * of the drivers lifted with the game (its file's bytes in memory, flags
 * DLLSRC_MEM), it lays the driver out at the base the lifted copy has instead
 * of in a block of its own (DLLMEM_ALLOC off, dest = that base), so the
 * game's calls into it reach the lifted code. Any other DLL loads as before. */
extern const dos32_module synd_driver_files[], synd_driver_images[];
extern const int synd_driver_count;
extern uint32_t g_esp, g_eax;
void synd_dll_load(void (*lifted)(void)) {
    uint32_t* arg = (uint32_t*)dos32_mem(g_esp + 4);   /* cdecl: source, flags, dest */
    for (int i = 0; i < synd_driver_count && (arg[1] & 1); i++) {
        const dos32_module* f = &synd_driver_files[i];
        if (memcmp(dos32_mem(arg[0]), f->bytes, f->size)) continue;
        arg[1] &= ~4u;
        arg[2] = f->vbase;
        lifted();
        const dos32_module* im = &synd_driver_images[i];
        int same = g_eax == im->vbase && !memcmp(dos32_mem(im->vbase), im->bytes, im->size);
        printf("[synd] sound driver %d laid out at %08X%s\n", i, im->vbase, same ? "" : ": NOT as lifted");
        return;
    }
    lifted();
}

static void synd_mute(int on) { audio_master(on ? 0 : 127); }

/* ---- the window: pcrecomp's presenter --------------------------------------- */

static uint32_t* shown;          /* dos32's screen through the palette, on the heap */
static int shown_w = 320, shown_h = 200;

static int synd_frame(present_frame* f) {
    int w, h;
    if (!shown && !(shown = calloc(1280 * 1024, 4))) return 0;
    if (dos32_frame(shown, 1280, 1024, &w, &h)) { shown_w = w; shown_h = h; }
    memset(f, 0, sizeof *f);
    f->px = shown; f->w = shown_w; f->h = shown_h; f->bpp = 32;
    f->aspect_w = 4; f->aspect_h = 3;   /* 320x200 (tall pixels) and the missions' 640x480, at 4:3 */
    return 1;
}

/* The pad (pcrecomp's mapper, controller.ini beside the exe): the game is played
 * with the mouse, so the left stick is the pointer and A and B its buttons. */
#define PAD_KEYS "; Syndicate's Xbox controller (pcrecomp's mapper)\r\npointer = left_stick\r\na = MOUSE1\r\nb = MOUSE2\r\n"

present_hooks present_title = {
    .name = "Syndicate",
    .ini = "syndicate.ini",
    .section = "display",
    .frame = synd_frame,
    .key = dos32_key,
    .mouse = synd_mouse,
    .mute = synd_mute,
};

static const char* prog_args = NULL;

static const char* dos_dir(void) { return !strcmp(SYND_PROG, "syndicate") ? "\\SYNDICAT" : "\\DATADISK"; }

/* MAIN.EXE's system("intro >nul:") comes here: intro.exe beside this one, with
 * the same --game/--data/--headless/--log (--nointro skips it). */
static int g_argc, no_intro;
static char** g_argv;
static int on_exec(const char* path, const char* tail) {
    (void)path;
    if (!strstr(tail, "intro") && !strstr(tail, "INTRO")) return -1;
    if (no_intro) return 0;
    char exe[MAX_PATH], cmd[4096];
    GetModuleFileNameA(NULL, exe, MAX_PATH);
    char* sl = strrchr(exe, '\\');
    strcpy(sl ? sl + 1 : exe, "intro.exe");
    int n = snprintf(cmd, sizeof cmd, "\"%s\"", exe);
    /* the switches MAIN.EXE passes on (its own /s, no sound): "intro >nul: /s" */
    char sw[130] = "";
    for (const char* p = strstr(tail, " /"); p; p = strstr(p + 1, " /"))
        snprintf(sw + strlen(sw), sizeof sw - strlen(sw), "%s%.*s", sw[0] ? " " : "",
                 (int)strcspn(p + 1, " "), p + 1);
    if (sw[0]) n += snprintf(cmd + n, sizeof cmd - n, " --args \"%s\"", sw);
    for (int i = 1; i < g_argc; i++) {
        const char* a = g_argv[i];
        if ((!strcmp(a, "--game") || !strcmp(a, "--data")) && i + 1 < g_argc)
            n += snprintf(cmd + n, sizeof cmd - n, " %s \"%s\"", a, g_argv[++i]);
        else if (!strcmp(a, "--headless") || !strcmp(a, "--log") || !strcmp(a, "--mute") || !strcmp(a, "--nosound"))
            n += snprintf(cmd + n, sizeof cmd - n, " %s", a);
    }
    STARTUPINFOA si = { sizeof si };
    PROCESS_INFORMATION pi;
    printf("[synd] exec %s -> %s\n", tail, cmd);
    if (!CreateProcessA(NULL, cmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) return -1;
    if (present_window()) ShowWindowAsync((HWND)present_window(), SW_HIDE);   /* the intro's window instead */
    WaitForSingleObject(pi.hProcess, INFINITE);
    if (present_window()) ShowWindowAsync((HWND)present_window(), SW_SHOW);
    DWORD rc = 0;
    GetExitCodeProcess(pi.hProcess, &rc);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return (int)rc;
}

static DWORD WINAPI game_thread(LPVOID p) {
    (void)p;
    /* /s, the game's own "no sound", where there is no card */
    int card = !nosound && (!headless || wav);
    cfg.args = prog_args ? prog_args : card ? "" : "/s";
    exit_code = dos32_run(&cfg);
    printf("[synd] %s exited (%ld)\n", SYND_PROG, exit_code);
    if (!headless) present_close();
    return 0;
}

/* The data folder: a copy of the game, made the first time. */
static void copy_tree(const char* from, const char* to) {
    char pat[MAX_PATH], a[MAX_PATH], b[MAX_PATH];
    WIN32_FIND_DATAA fd;
    CreateDirectoryA(to, NULL);
    snprintf(pat, MAX_PATH, "%s\\*", from);
    HANDLE f = FindFirstFileA(pat, &fd);
    if (f == INVALID_HANDLE_VALUE) return;
    do {
        if (fd.cFileName[0] == '.') continue;
        snprintf(a, MAX_PATH, "%s\\%s", from, fd.cFileName);
        snprintf(b, MAX_PATH, "%s\\%s", to, fd.cFileName);
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) copy_tree(a, b);
        else CopyFileA(a, b, TRUE);
    } while (FindNextFileA(f, &fd));
    FindClose(f);
}

int main(int argc, char** argv) {
    const char* game = "game";
    const char* data = "data";
    setvbuf(stdout, NULL, _IONBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);   /* the presenter's lines, in order, in a redirected log */
    present_load_settings();             /* syndicate.ini; the options below override it */
    g_argc = argc;
    g_argv = argv;
    dos32_on_exec = on_exec;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--headless")) headless = 1;
        else if (present_arg(argc, argv, &i)) {}   /* --scale, --fullscreen, --gdi... */
        else if (!strcmp(argv[i], "--nointro")) no_intro = 1;
        else if (!strcmp(argv[i], "--log")) cfg.log = 1;
        else if (!strcmp(argv[i], "--mute")) mute = 1;
        else if (!strcmp(argv[i], "--nosound")) nosound = 1;
        else if (!strcmp(argv[i], "--wav") && i + 1 < argc) wav = argv[++i];
        else if (!strcmp(argv[i], "--game") && i + 1 < argc) game = argv[++i];
        else if (!strcmp(argv[i], "--data") && i + 1 < argc) data = argv[++i];
        else if (!strcmp(argv[i], "--args") && i + 1 < argc) prog_args = argv[++i];
        else if (!strcmp(argv[i], "--seconds") && i + 1 < argc) seconds = atof(argv[++i]);
        else if (!strcmp(argv[i], "--shot") && i + 2 < argc && nshots < 256) {
            shots[nshots].at = atof(argv[++i]);
            GetFullPathNameA(argv[++i], MAX_PATH, shots[nshots++].what, NULL);
        } else if (!strcmp(argv[i], "--keys") && i + 1 < argc) nkeys = parse_due(argv[++i], keys, nkeys, 1024);
        else if (!strcmp(argv[i], "--mailbox") && i + 1 < argc) GetFullPathNameA(argv[++i], MAX_PATH, mailbox, NULL);
        else {
            printf("usage: %s [--game DIR] [--data DIR] [--args A] [--headless] [--seconds S] [--shot S FILE]\n"
                   "       [--keys \"S:key,...\"] [--mailbox FILE] [--nointro] [--log] [--mute] [--wav FILE] [--nosound]\n"
                   "       [--scale MODE] [--look natural|vivid] [--fullscreen] [--windowed] [--gdi] [--no-pad]\n", SYND_PROG);
            return 1;
        }
    }
    static char root[MAX_PATH], src[MAX_PATH], probe[MAX_PATH];
    GetFullPathNameA(data, MAX_PATH, root, NULL);
    GetFullPathNameA(game, MAX_PATH, src, NULL);
    snprintf(probe, MAX_PATH, "%s\\DATADISK\\DATA", root);
    if (GetFileAttributesA(probe) == INVALID_FILE_ATTRIBUTES) {
        printf("Syndicate recomp: making the data folder %s from %s\n", root, src);
        copy_tree(src, root);
    }
    cfg.root = root;
    static char prog[64];
    snprintf(prog, sizeof prog, "C:%s\%s", dos_dir(), !strcmp(SYND_PROG, "intro") ? "INTRO.EXE" : "MAIN.EXE");
    cfg.cwd = dos_dir();
    cfg.progname = prog;
    cfg.image = recomp_image;
    cfg.image_base = recomp_image_base;
    cfg.image_size = recomp_image_size;
    cfg.entry = recomp_entry_va;
    cfg.stack = recomp_image_stack;
    cfg.modules = recomp_modules;
    cfg.module_count = recomp_module_count;
    QueryPerformanceFrequency(&qpf);
    QueryPerformanceCounter(&qp0);
    dos32_on_retrace = on_retrace;
    if (getenv("SYND_FPS")) pace_dt = atof(getenv("SYND_FPS")) > 0 ? 1.0 / atof(getenv("SYND_FPS")) : 0;
    printf("Syndicate recomp (%s): %s as C:\\\n", SYND_PROG, root);

    if (getenv("PCRECOMP_MUTE") && atoi(getenv("PCRECOMP_MUTE"))) mute = 1;
    audio_init(headless || mute);        /* a sound device unless headless or muted */
    audio_pump(wav);                     /* without one, the mix at the clock's pace (and --wav) */
    if (!nosound && (!headless || wav)) sb_init(0x220, 7, 1);   /* the drivers' card */

    HANDLE t = CreateThread(NULL, 256u << 20, game_thread, NULL, STACK_SIZE_PARAM_IS_A_RESERVATION, NULL);
    if (headless) { WaitForSingleObject(t, INFINITE); return (int)exit_code; }
    present_pad_keys(PAD_KEYS);
    present_run();                       /* until the window closes, or the game ends */
    dos32_quit = 1;
    WaitForSingleObject(t, 5000);
    return (int)exit_code;
}
