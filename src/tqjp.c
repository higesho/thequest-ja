/* The Quest 日本語化 DLL（winmm.dll の代理）
 *  ゲームのファイルは書き換えない。DLL を消せば英語に戻る。
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define TQJP_SIGS_TABLE
#include "tqjp.h"
#include "minhook/include/MinHook.h"

void proxy_init(void);
char g_dir[MAX_PATH], g_gamedir[MAX_PATH];
int g_en;
uint32_t g_addr[S_COUNT], g_text_lo, g_text_hi, g_img_hi;

#ifdef TQJP_TEST
static FILE *g_log; static CRITICAL_SECTION g_logcs;
void glog(const char *fmt, ...)
{
    va_list ap; EnterCriticalSection(&g_logcs);
    if (!g_log) { char p[MAX_PATH]; sprintf(p, "%stqjp.log", g_dir); g_log = fopen(p, "w"); }
    if (g_log) { va_start(ap, fmt); vfprintf(g_log, fmt, ap); va_end(ap); fputc('\n', g_log); fflush(g_log); }
    LeaveCriticalSection(&g_logcs);
}
#endif

void wr_mem(uint32_t a, const void *p, int n)
{
    DWORD old;
    if (!VirtualProtect((void *)a, n, PAGE_EXECUTE_READWRITE, &old)) return;
    memcpy((void *)a, p, n);
    VirtualProtect((void *)a, n, old, &old);
    FlushInstructionCache(GetCurrentProcess(), (void *)a, n);
}

int iat_hook(HMODULE mod, const char *dll, const char *fn, void *nf, void **old)
{
    uint8_t *b = (uint8_t *)mod;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew);
    IMAGE_DATA_DIRECTORY dd = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    IMAGE_IMPORT_DESCRIPTOR *d = (IMAGE_IMPORT_DESCRIPTOR *)(b + dd.VirtualAddress);
    int hit = 0;
    for (; d->Name; d++) {
        IMAGE_THUNK_DATA *ot, *t;
        if (_stricmp((char *)(b + d->Name), dll) || !d->OriginalFirstThunk) continue;
        ot = (IMAGE_THUNK_DATA *)(b + d->OriginalFirstThunk); t = (IMAGE_THUNK_DATA *)(b + d->FirstThunk);
        for (; ot->u1.AddressOfData; ot++, t++) {
            IMAGE_IMPORT_BY_NAME *ibn;
            if (IMAGE_SNAP_BY_ORDINAL(ot->u1.Ordinal)) continue;
            ibn = (IMAGE_IMPORT_BY_NAME *)(b + ot->u1.AddressOfData);
            if (strcmp((char *)ibn->Name, fn)) continue;
            if (old && !*old) *old = (void *)t->u1.Function;
            { uint32_t v = (uint32_t)nf; wr_mem((uint32_t)&t->u1.Function, &v, 4); }
            hit = 1;
        }
    }
    return hit;
}

/* "8b 54 ?? ..." を .text から探す。一致がちょうど 1 か所のときだけ使う */
static uint32_t sig_find(const Sig *g)
{
    uint8_t b[160], m[160]; int n = 0, hits = 0, k = -1, i; const char *p = g->pat; uint32_t a, hit = 0, r;
    while (*p && n < 160) {
        if (*p == ' ') { p++; continue; }
        if (p[0] == '?') { b[n] = 0; m[n++] = 0; p += 2; continue; }
        { char h[3]; h[0] = p[0]; h[1] = p[1]; h[2] = 0; b[n] = (uint8_t)strtoul(h, 0, 16); m[n++] = 1; p += 2; }
    }
    for (i = 0; i < n; i++) if (m[i]) { k = i; break; }
    if (k < 0) return 0;
    for (a = g_text_lo; a + n <= g_text_hi; a++) {
        const uint8_t *c = (const uint8_t *)a;
        if (c[k] != b[k]) continue;
        for (i = 0; i < n; i++) if (m[i] && c[i] != b[i]) break;
        if (i < n) continue;
        if (++hits > 1) break;
        hit = a;
    }
    if (hits != 1) { glog("sig %s: %d hits", g->name, hits); return 0; }
    r = hit + g->off;
    if (g->kind == 1) return *(uint32_t *)r;
    if (g->kind == 2) {
        if (*(uint8_t *)r != 0xe8) return 0;
        r = r + 5 + *(int32_t *)(r + 1);
        return (r >= g_text_lo && r < g_text_hi) ? r : 0;
    }
    return r;
}
static int resolve(void)
{
    HMODULE exe = GetModuleHandleA(0);
    IMAGE_NT_HEADERS *h = (IMAGE_NT_HEADERS *)((char *)exe + ((IMAGE_DOS_HEADER *)exe)->e_lfanew);
    IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(h); int i, ok = 1;
    for (i = 0; i < h->FileHeader.NumberOfSections; i++)
        if (!strncmp((char *)sec[i].Name, ".text", 8)) { g_text_lo = (uint32_t)exe + sec[i].VirtualAddress; g_text_hi = g_text_lo + sec[i].Misc.VirtualSize; }
    g_img_hi = (uint32_t)exe + h->OptionalHeader.SizeOfImage;
    if (!g_text_lo) return 0;
    for (i = 0; i < S_COUNT; i++) {
        g_addr[i] = sig_find(&g_sigs[i]); glog("sig %-7s %08x (rva %06x)", g_sigs[i].name, g_addr[i], g_addr[i] - (uint32_t)exe);
        if (!g_addr[i]) ok = 0;
    }
    return ok;
}

uint8_t *read_file(const char *name, DWORD *n)
{
    char p[MAX_PATH]; HANDLE h; uint8_t *b; DWORD k = 0;
    _snprintf(p, sizeof p, "%s%s", g_dir, name); p[MAX_PATH - 1] = 0;
    h = CreateFileA(p, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
    if (h == INVALID_HANDLE_VALUE) return 0;
    *n = GetFileSize(h, 0); b = (uint8_t *)malloc(*n + 4);
    if (b && (!ReadFile(h, b, *n, &k, 0) || k != *n)) { free(b); b = 0; }
    CloseHandle(h);
    if (b) memset(b + *n, 0, 4);
    return b;
}

/* SteamStub が .text を復号したあと、CRT の初期化が始まる前に 1 回だけ動かす */
static void late(void)
{
    static LONG once;
    if (InterlockedExchange(&once, 1)) return;
    if (!resolve()) { glog("unknown exe, patch disabled"); return; }
#ifdef TQJP_TEST
    test_late(GetModuleHandleA(0));
#endif
    if (g_en) { glog("english"); return; }
    if (!font_load() || !data_init() || !text_init()) { glog("init failed"); return; }
    MH_EnableHook(MH_ALL_HOOKS);
    glog("patch enabled");
}
typedef void(WINAPI *GST_t)(void *); static GST_t o_gst, o_gsi;
typedef void *(WINAPI *GCL_t)(void); static GCL_t o_gcl; static GCL_t o_ght;
/* 復号前にスタブ自身が呼ぶこともあるので、呼び出し元が .text の中のときだけ動く */
static int from_text(void *ra)
{
    static uint32_t lo, hi;
    if (!lo) {
        HMODULE exe = GetModuleHandleA(0); IMAGE_NT_HEADERS *h = (IMAGE_NT_HEADERS *)((char *)exe + ((IMAGE_DOS_HEADER *)exe)->e_lfanew);
        IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(h); int i;
        for (i = 0; i < h->FileHeader.NumberOfSections; i++) if (!strncmp((char *)s[i].Name, ".text", 8)) { hi = (uint32_t)exe + s[i].VirtualAddress + s[i].Misc.VirtualSize; lo = (uint32_t)exe + s[i].VirtualAddress; }
    }
    return (uint32_t)ra >= lo && (uint32_t)ra < hi;
}
#include <intrin.h>
static void WINAPI h_gst(void *p) { if (from_text(_ReturnAddress())) late(); o_gst(p); }
static void WINAPI h_gsi(void *p) { if (from_text(_ReturnAddress())) late(); o_gsi(p); }
static void *WINAPI h_gcl(void) { if (from_text(_ReturnAddress())) late(); return o_gcl(); }
static void *WINAPI h_ght(void) { if (from_text(_ReturnAddress())) late(); return o_ght(); }

BOOL WINAPI DllMain(HINSTANCE h, DWORD r, LPVOID x)
{
    if (r == DLL_PROCESS_ATTACH) {
        char *p; HMODULE exe = GetModuleHandleA(0);
        DisableThreadLibraryCalls(h);
        proxy_init();
        GetModuleFileNameA(exe, g_gamedir, MAX_PATH - 16);
        p = strrchr(g_gamedir, '\\'); if (p) p[1] = 0;
        sprintf(g_dir, "%sTQ_JP\\", g_gamedir);
        MH_Initialize();
#ifdef TQJP_TEST
        InitializeCriticalSection(&g_logcs);
        if (p && _stricmp(strrchr(g_gamedir, 0) - 1, "\\") == 0) {
            char e[MAX_PATH]; GetModuleFileNameA(exe, e, MAX_PATH);
            if (_stricmp(strrchr(e, '\\') + 1, "TheQuest.exe")) return TRUE;
        }
        test_init();
        { char e[MAX_PATH]; sprintf(e, "%sen", g_dir); g_en = GetFileAttributesA(e) != INVALID_FILE_ATTRIBUTES; }
#endif
        iat_hook(exe, "kernel32.dll", "GetSystemTimeAsFileTime", h_gst, (void **)&o_gst);
        iat_hook(exe, "kernel32.dll", "GetStartupInfoW", h_gsi, (void **)&o_gsi);
        iat_hook(exe, "kernel32.dll", "GetCommandLineA", h_gcl, (void **)&o_gcl);
        iat_hook(exe, "kernel32.dll", "GetProcessHeap", h_ght, (void **)&o_ght);
    }
    return TRUE;
}
