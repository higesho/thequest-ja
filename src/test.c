/* テスト版だけの機能（TQJP_TEST）
 *  - 窓は画面の外に作り、フォーカスを渡さない。前面化・実カーソルの操作はしない。窓の名前は「TQJP-TEST <pid>」
 *  - TQ_JP\\cmd.txt の命令を実行する: shot 名前 / key VK [ms] / down VK / up VK / click x y / rclick x y / move x y / wait ms / char c / wheel n
 */
#ifdef TQJP_TEST
#define CINTERFACE
#define COBJMACROS
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "tqjp.h"
#include "minhook/include/MinHook.h"
HWND g_hwnd; static wchar_t g_title[64]; static volatile LONG g_req; static char g_name[MAX_PATH]; static int g_mx = 320, g_my = 240;
static volatile LONG g_frames; static volatile uint8_t g_down[256]; static WNDPROC o_wp;
/* 窓が無いデスクトップでは活性化されないので、非活性の知らせを捨てる */
/* スクリプト命令を直接呼ぶ（会話・場面・カード・品物・戦闘の画面を出すため）。0xca090 はこの版だけの位置 */
typedef void(__fastcall *NA_t)(void *, int, int, void *, void *, void *, void **); static NA_t o_na; static void *g_eng;
static void __fastcall h_na(void *t, int d, int id, void *a, void *b, void *c, void **o) { if (g_eng != t) glog("engine %p (was %p)", t, g_eng); g_eng = t; o_na(t, d, id, a, b, c, o); }
typedef void *(__fastcall *IN_t)(void *, int); static IN_t o_in; static void *__fastcall h_in(void *t, int d) { g_eng = t; return o_in(t, d); }
static char g_scr[512];
/* 押した扉に鍵と罠を付ける（鍵開けの画面を出すため）: lock 鍵0..15 罠0..15 */
/* エラーの窓は出さず、記録して終わる */
static int WINAPI h_mba(HWND h, LPCSTR t, LPCSTR c, UINT f) { glog("MessageBox: %s", t ? t : ""); TerminateProcess(GetCurrentProcess(), 3); return 0; }
static int WINAPI h_mbw(HWND h, LPCWSTR t, LPCWSTR c, UINT f) { glog("MessageBoxW: %ls", t ? t : L""); TerminateProcess(GetCurrentProcess(), 3); return 0; }
static int g_lk, g_tr; typedef int(__fastcall *DO_t)(void *, int, void *, uint8_t *, uint8_t *, void *, void *, void *); static DO_t o_do;
static int __fastcall h_do(void *t, int d, void *a, uint8_t *dr, uint8_t *df, void *x, void *y, void *z)
{
    if (g_lk && dr && df) { *(uint16_t *)(dr + 8) = (uint16_t)((*(uint16_t *)(dr + 8) & ~0x3fc0) | g_lk << 6 | g_tr << 10); dr[0xc] |= 2; df[0x3e] = (uint8_t)((df[0x3e] & ~0x7c) | 4 | 0x10); g_lk = 0; glog("lock set"); }
    return o_do(t, d, a, dr, df, x, y, z);
}
static void setv(uint8_t *v, const char *s)
{
    int n = (int)strlen(s), num = *s == '-' || (*s >= '0' && *s <= '9'); memset(v, 0, 0x20); *(uint32_t *)(v + 0x14) = 15;
    if (num) { *(int *)(v + 0x18) = atoi(s); return; }
    if (n < 16) strcpy((char *)v, s); else { *(char **)v = _strdup(s); *(uint32_t *)(v + 0x14) = 0x7fffffff; }
    *(uint32_t *)(v + 0x10) = n; v[0x1c] = 1;
}
typedef int(__fastcall *OU_t)(void *, int, const char *, int, void *, void *, void *, void **);
const char *test_scr(const char *);
static void runscr(void) /* scr 対象 命令(16進) 引数… */
{
    static uint8_t v[3][0x20]; char ob[100] = "player", a[3][400] = { "", "", "" }; int id = 0, r = -1; void *out = 0;
    sscanf(g_scr, "%99s %x %399s %399s %399s", ob, &id, a[0], a[1], a[2]); setv(v[0], a[0]); setv(v[1], a[1]); setv(v[2], a[2]);
    for (char *q = a[1]; *q; q++) if (*q == 0x7e) *q = 0x20; setv(v[1], id == 0xfe ? test_scr(a[1]) : a[1]); /* 文の中の空白は ~ で渡す */
    if (g_eng) r = ((OU_t)((char *)GetModuleHandleW(0) + 0xc9d60))(g_eng, 0, ob, id, v[0], v[1], v[2], &out);
    glog("scr %s eng %p -> %d", g_scr, g_eng, r);
}
static LRESULT CALLBACK wp(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == WM_KILLFOCUS || (m == WM_ACTIVATE && !LOWORD(w)) || (m == WM_ACTIVATEAPP && !w) || m == WM_MOUSELEAVE) return 0;
    if (m == WM_APP + 77) { runscr(); return 0; }
    return CallWindowProcW(o_wp, h, m, w, l);
}
static int offx(void) { return GetSystemMetrics(SM_XVIRTUALSCREEN) - 4000; }
static BOOL WINAPI h_sw(HWND h, int c) { if (h == g_hwnd && g_hwnd) c = c == SW_HIDE ? SW_HIDE : SW_SHOWNOACTIVATE; return ShowWindow(h, c); }
static BOOL WINAPI h_swp(HWND h, HWND a, int x, int y, int w, int hh, UINT f) { if (h == g_hwnd && g_hwnd) { x = offx(); y = 0; f |= SWP_NOACTIVATE | SWP_NOZORDER; } return SetWindowPos(h, a, x, y, w, hh, f); }
static BOOL WINAPI h_mw(HWND h, int x, int y, int w, int hh, BOOL r) { return MoveWindow(h, offx(), 0, w, hh, r); }
static BOOL WINAPI h_swpl(HWND h, const WINDOWPLACEMENT *p) { glog("SetWindowPlacement"); return TRUE; }
static BOOL WINAPI h_yes(HWND h) { return TRUE; }
static HWND WINAPI h_me(HWND h) { return h; }
static HWND WINAPI h_fg(void) { return g_hwnd; }
static DWORD g_main; static HMONITOR(WINAPI *o_mon)(HWND, DWORD); static HMONITOR WINAPI h_mon(HWND h, DWORD f) { POINT p = { 0, 0 }; return MonitorFromPoint(p, MONITOR_DEFAULTTOPRIMARY); }
static LRESULT CALLBACK cbt(int c, WPARAM w, LPARAM l) { if (c == HCBT_ACTIVATE || c == HCBT_SETFOCUS) return 1; return CallNextHookEx(0, c, w, l); }
typedef HWND(WINAPI *CW_t)(DWORD, LPCWSTR, LPCWSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, LPVOID); static CW_t o_cw;
static HWND WINAPI h_cw(DWORD ex, LPCWSTR c, LPCWSTR n, DWORD st, int x, int y, int w, int h, HWND p, HMENU m, HINSTANCE hi, LPVOID l)
{
    HWND r; if (!p) { ex |= WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW; st &= ~(WS_VISIBLE | WS_MAXIMIZE); x = offx(); y = 0; }
    r = o_cw(ex, c, p ? n : g_title, st, x, y, w, h, p, m, hi, l);
    glog("CreateWindow '%ls' %dx%d st=%x ex=%x -> %p err %d", n ? n : L"", w, h, st, ex, r, r ? 0 : GetLastError());
    if (r && !p && !g_hwnd) { g_hwnd = r; o_wp = (WNDPROC)SetWindowLongW(r, GWL_WNDPROC, (LONG)wp); ShowWindow(r, SW_SHOWNOACTIVATE); PostMessageW(r, WM_ACTIVATEAPP, 1, 0); PostMessageW(r, WM_ACTIVATE, 1, 0); PostMessageW(r, WM_SETFOCUS, 0, 0); }
    return r;
}
static SHORT WINAPI h_gks(int k) { return g_down[k & 255] ? (SHORT)0x8000 : 0; }

#include <d3d9.h>
typedef HRESULT(WINAPI *PR_t)(IDirect3DDevice9 *, const RECT *, const RECT *, HWND, const RGNDATA *); static PR_t o_pr;
typedef HRESULT(WINAPI *CDV_t)(IDirect3D9 *, UINT, D3DDEVTYPE, HWND, DWORD, D3DPRESENT_PARAMETERS *, IDirect3DDevice9 **); static CDV_t o_cdv;
typedef HRESULT(WINAPI *RS_t)(IDirect3DDevice9 *, D3DPRESENT_PARAMETERS *); static RS_t o_rs;
typedef IDirect3D9 *(WINAPI *D9_t)(UINT); static D9_t o_d9;
static void cap9(IDirect3DDevice9 *dev)
{
    IDirect3DSurface9 *bb = 0, *rt = 0, *im = 0; D3DSURFACE_DESC d; D3DLOCKED_RECT lr; UINT y; HRESULT r;
    if (FAILED(IDirect3DDevice9_GetBackBuffer(dev, 0, 0, D3DBACKBUFFER_TYPE_MONO, &bb))) return;
    IDirect3DSurface9_GetDesc(bb, &d);
    r = IDirect3DDevice9_CreateRenderTarget(dev, d.Width, d.Height, d.Format, D3DMULTISAMPLE_NONE, 0, FALSE, &rt, 0);
    if (SUCCEEDED(r)) r = IDirect3DDevice9_StretchRect(dev, bb, 0, rt, 0, D3DTEXF_NONE);
    if (SUCCEEDED(r)) r = IDirect3DDevice9_CreateOffscreenPlainSurface(dev, d.Width, d.Height, d.Format, D3DPOOL_SYSTEMMEM, &im, 0);
    if (SUCCEEDED(r)) r = IDirect3DDevice9_GetRenderTargetData(dev, rt, im);
    if (SUCCEEDED(r) && SUCCEEDED(IDirect3DSurface9_LockRect(im, &lr, 0, D3DLOCK_READONLY))) {
        BITMAPFILEHEADER fh = {0}; BITMAPINFOHEADER bi = {0}; FILE *f = fopen(g_name, "wb");
        bi.biSize = 40; bi.biWidth = d.Width; bi.biHeight = -(LONG)d.Height; bi.biPlanes = 1; bi.biBitCount = 32;
        fh.bfType = 0x4d42; fh.bfOffBits = 54; fh.bfSize = 54 + d.Width * d.Height * 4;
        if (f) { fwrite(&fh, 14, 1, f); fwrite(&bi, 40, 1, f); for (y = 0; y < d.Height; y++) fwrite((char *)lr.pBits + y * lr.Pitch, 4, d.Width, f); fclose(f); }
        IDirect3DSurface9_UnlockRect(im);
    } else glog("cap9 failed %x fmt %d", r, d.Format);
    if (im) IDirect3DSurface9_Release(im); if (rt) IDirect3DSurface9_Release(rt); IDirect3DSurface9_Release(bb); g_req = 0;
}

static HRESULT WINAPI h_pr(IDirect3DDevice9 *t, const RECT *a, const RECT *b, HWND w, const RGNDATA *r) { InterlockedIncrement(&g_frames); if (g_req) cap9(t); Sleep(8); return o_pr(t, a, b, w, r); }
static void pp(D3DPRESENT_PARAMETERS *p)
{
    glog("params %dx%d fmt %d windowed %d swap %d", p->BackBufferWidth, p->BackBufferHeight, p->BackBufferFormat, p->Windowed, p->SwapEffect);
    p->Windowed = TRUE; p->MultiSampleType = 0; p->MultiSampleQuality = 0; p->FullScreen_RefreshRateInHz = 0; if (!p->BackBufferFormat) p->BackBufferFormat = D3DFMT_X8R8G8B8;
}
static HRESULT WINAPI h_rs(IDirect3DDevice9 *t, D3DPRESENT_PARAMETERS *p) { HRESULT r; pp(p); r = o_rs(t, p); glog("Reset -> %x", r); return r; }
static HRESULT WINAPI h_cdv(IDirect3D9 *t, UINT a, D3DDEVTYPE ty, HWND w, DWORD f, D3DPRESENT_PARAMETERS *p, IDirect3DDevice9 **o)
{
    HRESULT r; pp(p); r = o_cdv(t, a, ty, w, f, p, o); glog("CreateDevice -> %x", r);
    if (SUCCEEDED(r) && !o_pr) { void **v = *(void ***)*o; MH_CreateHook(v[17], h_pr, (void **)&o_pr); MH_CreateHook(v[16], h_rs, (void **)&o_rs); MH_EnableHook(v[17]); MH_EnableHook(v[16]); }
    return r;
}
static IDirect3D9 *WINAPI h_d9(UINT v)
{
    IDirect3D9 *d = o_d9(v); glog("Direct3DCreate9 -> %p", d);
    if (d && !o_cdv) { void *k = (*(void ***)d)[16]; MH_CreateHook(k, h_cdv, (void **)&o_cdv); MH_EnableHook(k); }
    return d;
}
/* ---- 記録（同じ文は 1 回だけ） ---- */
static uint32_t g_seen[1 << 16];
int jp_uc(const char *p);
static void rec(const char *file, const char *tag, const char *s, int n)
{
    char q[MAX_PATH], u[16384]; uint32_t h = 2166136261u; int i, k = 0; const char *t; FILE *f;
    for (t = tag; *t; t++) h = (h ^ (uint8_t)*t) * 16777619u;
    for (i = 0; i < n; i++) h = (h ^ (uint8_t)s[i]) * 16777619u;
    if (g_seen[h >> 16] == h) return; g_seen[h >> 16] = h;
    for (i = 0; i < n && k < 16000; i++) {
        uint8_t c = s[i];
        if (i + 1 < n && ISJP(s + i)) { int w = jp_uc(s + i); u[k++] = (char)(0xe0 | w >> 12); u[k++] = (char)(0x80 | (w >> 6 & 63)); u[k++] = (char)(0x80 | (w & 63)); i++; }
        else if (c == '\r') { u[k++] = '\\'; u[k++] = 'r'; } else if (c == '\n') { u[k++] = '\\'; u[k++] = 'n'; }
        else if (c < 32 || c > 126) k += sprintf(u + k, "<%02x>", c); else u[k++] = c;
    }
    u[k] = 0; { static struct { const char *n; FILE *f; } fs[4]; for (i = 0; i < 4 && fs[i].n && fs[i].n != file; i++); if (i == 4) return;
      if (!fs[i].n) { fs[i].n = file; sprintf(q, "%s%s", g_dir, file); fs[i].f = fopen(q, "ab"); } f = fs[i].f; }
    if (f) { fprintf(f, "%s\t%s\n", tag, u); if (file[0] != 'm') fflush(f); }
}
void test_line(const char *tag, const char *s, int n) { rec(tag[0] == 66 ? "brk.txt" : "drawn.txt", tag, s, n); }
void test_miss(const char *tag, const char *s) { int i, a = 0; if (!strncmp(s, "bres_", 5) || !strncmp(s, "base_", 5) || !strncmp(s, "isle_", 5) || !strncmp(s, "bmus_", 5) || !strncmp(s, "bsnd_", 5)) return; for (i = 0; s[i]; i++) if ((s[i] | 32) >= 'a' && (s[i] | 32) <= 'z') a++; if (a > 2) rec("miss.txt", tag, s, i); }
void test_over(const char *s, int have, int need) { char t[40]; sprintf(t, "OVER %d<%d", have, need); rec("over.txt", t, s, (int)strlen(s)); }

/* ---- 命令 ---- */
static void key(int vk, int down)
{
    UINT sc = MapVirtualKeyA(vk, 0); LPARAM lp = 1 | (sc << 16);
    if ((vk >= VK_PRIOR && vk <= VK_DOWN) || vk == VK_INSERT || vk == VK_DELETE) lp |= 1 << 24;
    if (!down) lp |= 0xC0000000;
    g_down[vk] = (uint8_t)down; PostMessageW(g_hwnd, down ? WM_KEYDOWN : WM_KEYUP, vk, lp);
}
static void mouse(UINT m, WPARAM w) { PostMessageW(g_hwnd, m, w, MAKELPARAM(g_mx, g_my)); }
static DWORD WINAPI th(LPVOID x)
{
    char p[MAX_PATH], d[MAX_PATH]; sprintf(p, "%scmd.txt", g_dir); sprintf(d, "%scmd.done", g_dir);
    for (;;) {
        FILE *f; char l[512]; Sleep(40);
        if (GetFileAttributesA(p) == INVALID_FILE_ATTRIBUTES || !(f = fopen(p, "r"))) continue;
        while (fgets(l, sizeof l, f)) {
            char c[32] = "", a[256] = ""; int n = 0; sscanf(l, "%31s %255s %d", c, a, &n);
            if (!strcmp(c, "shot")) { int i; sprintf(g_name, "%scapture\\%s.bmp", g_dir, a); g_req = 1; for (i = 0; i < 100 && g_req; i++) Sleep(40); if (g_req) glog("shot timeout"); }
            else if (!strcmp(c, "key")) { int v = strtol(a, 0, 0); key(v, 1); Sleep(n ? n : 70); key(v, 0); Sleep(70); }
            else if (!strcmp(c, "down")) key(strtol(a, 0, 0), 1);
            else if (!strcmp(c, "up")) key(strtol(a, 0, 0), 0);
            else if (!strcmp(c, "char")) PostMessageW(g_hwnd, WM_CHAR, (uint8_t)a[0], 1);
            else if (!strcmp(c, "move")) { g_mx = atoi(a); g_my = n; mouse(WM_MOUSEMOVE, 0); }
            else if (!strcmp(c, "click")) { g_mx = atoi(a); g_my = n; mouse(WM_MOUSEMOVE, 0); Sleep(80); mouse(WM_LBUTTONDOWN, MK_LBUTTON); Sleep(100); mouse(WM_LBUTTONUP, 0); Sleep(80); }
            else if (!strcmp(c, "rclick")) { g_mx = atoi(a); g_my = n; mouse(WM_MOUSEMOVE, 0); Sleep(80); mouse(WM_RBUTTONDOWN, MK_RBUTTON); Sleep(100); mouse(WM_RBUTTONUP, 0); Sleep(80); }
            else if (!strcmp(c, "wheel")) { POINT q; q.x = g_mx; q.y = g_my; ClientToScreen(g_hwnd, &q); PostMessageW(g_hwnd, WM_MOUSEWHEEL, (WPARAM)(atoi(a) * 120) << 16, MAKELPARAM(q.x, q.y)); Sleep(80); }
            else if (!strcmp(c, "scr")) { strcpy(g_scr, l + 4); g_scr[strcspn(g_scr, "\r\n")] = 0; PostMessageW(g_hwnd, WM_APP + 77, 0, 0); Sleep(300); }
            else if (!strcmp(c, "lock")) sscanf(l + 5, "%d %d", &g_lk, &g_tr);
            else if (!strcmp(c, "wait")) Sleep(atoi(a));
            else if (!strcmp(c, "where")) { HANDLE t = OpenThread(THREAD_ALL_ACCESS, 0, g_main); CONTEXT x; uint32_t b = (uint32_t)GetModuleHandleA(0), *sp; int i, k = 0; HMODULE m = 0; char mn[MAX_PATH] = ""; static uint32_t st[3000];
                SuspendThread(t); x.ContextFlags = CONTEXT_FULL; GetThreadContext(t, &x); sp = (uint32_t *)x.Esp; for (i = 0; i < 3000; i++) st[i] = IsBadReadPtr(sp + i, 4) ? 0 : sp[i]; ResumeThread(t);
                GetModuleHandleExA(6, (char *)x.Eip, &m); GetModuleFileNameA(m, mn, MAX_PATH); glog("where eip %s+%x", mn, x.Eip - (uint32_t)m);
                for (i = 0; i < 3000 && k < 90; i++) { HMODULE q = 0; if (st[i] > 0x10000 && GetModuleHandleExA(6, (char *)st[i], &q) && q) { char z[MAX_PATH]; GetModuleFileNameA(q, z, MAX_PATH); if (i < 700 || q == (HMODULE)b) { k++; glog("  sp+%x %s+%x", i * 4, strrchr(z, 92) + 1, st[i] - (uint32_t)q); } } } }
            else if (!strcmp(c, "quit")) PostMessageW(g_hwnd, WM_CLOSE, 0, 0);
            else if (!strcmp(c, "active")) { PostMessageW(g_hwnd, WM_ACTIVATEAPP, 1, 0); PostMessageW(g_hwnd, WM_ACTIVATE, 1, 0); PostMessageW(g_hwnd, WM_SETFOCUS, 0, 0); }
        }
        fclose(f); fflush(0); DeleteFileA(p); f = fopen(d, "w"); if (f) { fprintf(f, "ok %ld", g_frames); fclose(f); }
    }
}
/* 試験中は音を出さない（このプロセスの音声セッションだけをミュートする）。前面に出てしまったら記録する */
#pragma comment(lib, "ole32.lib")
#include <mmdeviceapi.h>
#include <audiopolicy.h>
static DWORD WINAPI mute(LPVOID x)
{
    static const GUID CE = { 0xBCDE0395, 0xE52F, 0x467C, { 0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E } }, IE = { 0xA95664D2, 0x9614, 0x4F35, { 0xA7, 0x46, 0xDE, 0x8D, 0xB6, 0x36, 0x17, 0xE6 } }, IM = { 0xBFA971F1, 0x4D5E, 0x40BB, { 0x93, 0x5E, 0x96, 0x70, 0x39, 0xBF, 0xBE, 0xE4 } };
    IMMDeviceEnumerator *en; IMMDevice *dv; IAudioSessionManager *sm; ISimpleAudioVolume *v; int fg = 0;
    Sleep(300); CoInitialize(0);
    if (SUCCEEDED(CoCreateInstance(&CE, 0, CLSCTX_ALL, &IE, (void **)&en)) && SUCCEEDED(IMMDeviceEnumerator_GetDefaultAudioEndpoint(en, eRender, eConsole, &dv)) &&
        SUCCEEDED(IMMDevice_Activate(dv, &IM, CLSCTX_ALL, 0, (void **)&sm)) && SUCCEEDED(IAudioSessionManager_GetSimpleAudioVolume(sm, 0, 0, &v))) glog("mute %x", ISimpleAudioVolume_SetMute(v, 1, 0));
    for (;;) { DWORD p = 0; Sleep(100); GetWindowThreadProcessId(GetForegroundWindow(), &p); if (p == GetCurrentProcessId() && fg++ < 5) glog("!!! 前面に出た"); }
}

static LONG WINAPI veh(EXCEPTION_POINTERS *e)
{
    static int n; DWORD c = e->ExceptionRecord->ExceptionCode; uint32_t *sp = (uint32_t *)e->ContextRecord->Esp, b = (uint32_t)GetModuleHandleA(0); int i;
    if ((c == 0xC0000005 || c == 0xC0000094 || c == 0xC0000409) && n++ < 10) { glog("EXC %x at rva %06x eax=%08x ecx=%08x edx=%08x", c, e->ContextRecord->Eip - b, e->ContextRecord->Eax, e->ContextRecord->Ecx, e->ContextRecord->Edx);
        for (i = 0; i < 200; i++) if (!IsBadReadPtr(sp + i, 4) && sp[i] > b + 0x1000 && sp[i] < b + 0x2b8000) glog("  sp+%x %06x", i * 4, sp[i] - b); }
    return EXCEPTION_CONTINUE_SEARCH;
}
/* 設定とセーブは試験用のフォルダへ（遊ぶ人の Saved Games を変えない） */
void test_init(void)
{
    char p[MAX_PATH]; swprintf(g_title, 64, L"TQJP-TEST %lu", GetCurrentProcessId()); CreateDirectoryA(g_dir, 0); sprintf(p, "%scapture", g_dir); CreateDirectoryA(p, 0);
    glog("test start pid %lu", GetCurrentProcessId()); SetWindowsHookExA(WH_CBT, cbt, 0, GetCurrentThreadId());
    AddVectoredExceptionHandler(1, veh);
}
void test_late(HMODULE e)
{
    iat_hook(e, "user32.dll", "CreateWindowExW", h_cw, (void **)&o_cw); iat_hook(e, "user32.dll", "GetKeyState", h_gks, 0); iat_hook(e, "user32.dll", "GetAsyncKeyState", h_gks, 0);
    iat_hook(e, "user32.dll", "ShowWindow", h_sw, 0); iat_hook(e, "user32.dll", "SetWindowPos", h_swp, 0); iat_hook(e, "user32.dll", "MoveWindow", h_mw, 0); iat_hook(e, "user32.dll", "SetWindowPlacement", h_swpl, 0);
    iat_hook(e, "user32.dll", "SetForegroundWindow", h_yes, 0); iat_hook(e, "user32.dll", "BringWindowToTop", h_yes, 0); iat_hook(e, "user32.dll", "SetFocus", h_me, 0); iat_hook(e, "user32.dll", "SetActiveWindow", h_me, 0); iat_hook(e, "user32.dll", "SetCapture", h_me, 0);
    iat_hook(e, "user32.dll", "GetForegroundWindow", h_fg, 0); iat_hook(e, "user32.dll", "GetFocus", h_fg, 0); iat_hook(e, "user32.dll", "GetActiveWindow", h_fg, 0); iat_hook(e, "user32.dll", "ClipCursor", h_yes, 0); iat_hook(e, "user32.dll", "MonitorFromWindow", h_mon, 0);
    glog("d3d9 %d", iat_hook(e, "d3d9.dll", "Direct3DCreate9", h_d9, (void **)&o_d9));
    { void *k = (void *)MessageBoxA; MH_CreateHook(k, h_mba, 0); MH_EnableHook(k); k = (void *)MessageBoxW; MH_CreateHook(k, h_mbw, 0); MH_EnableHook(k); }
    MH_CreateHook((char *)e + 0xf9080, h_do, (void **)&o_do); MH_EnableHook((char *)e + 0xf9080);
    MH_CreateHook((char *)e + 0xca090, h_na, (void **)&o_na); MH_EnableHook((char *)e + 0xca090); MH_CreateHook((char *)e + 0xc7610, h_in, (void **)&o_in); MH_EnableHook((char *)e + 0xc7610);
    g_main = GetCurrentThreadId(); CloseHandle(CreateThread(0, 0, mute, 0, 0, 0)); CloseHandle(CreateThread(0, 0, th, 0, 0, 0));
}
#endif
