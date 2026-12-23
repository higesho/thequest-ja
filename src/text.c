/* 描画と計測: 1 バイトずつしか扱えないゲームの文字処理に、日本語（自作の 2 バイト）を足す
 *   フォントは TQ_JP\font.bin に「92 字ずつの頁」として入っていて、使われた頁だけをゲーム自身の仕組みで画像にする
 *   文字列は頁ごとに分けて原関数で描く（その頁にない字は空白にし、送り幅は表で渡す）
 */
#include <string.h>
#include <stdio.h>
#include <intrin.h>
#include <stdlib.h>
#include "tqjp.h"
#include "minhook/include/MinHook.h"

uint8_t g_lead[256], g_trail[256];
#define NP 104
#define NC 92
static uint8_t g_leadb[NP], g_trailb[NC], g_slot[NC];
static uint8_t *g_font; static uint32_t g_np, g_adv_u;           /* 全角の送り（千分率・原フォントの em に対して） */
typedef struct { uint16_t ch[NC]; uint32_t off, size; } Page; static Page *g_pg;
static uint16_t *g_code;                                          /* 文字 → 頁*92+番号+1 */
typedef struct { uint8_t *font; void *map; } View;

int font_load(void)
{
    DWORD n; uint32_t i, k; int a = 0;
    static const uint8_t LR[][2] = { {0x80,0x81},{0x89,0x93},{0x95,0x9f},{0xaa,0xaa},{0xac,0xad},{0xaf,0xb4},{0xb7,0xba},{0xbc,0xfe} };
    for (i = 0; i < sizeof LR / 2; i++) for (k = LR[i][0]; k <= LR[i][1]; k++) if (a < NP) { g_leadb[a] = (uint8_t)k; g_lead[k] = (uint8_t)++a; }
    for (a = 0, k = 0xa1; k <= 0xfe; k++) if (k != 0xb5 && k != 0xb6 && a < NC) { g_trailb[a] = (uint8_t)k; g_trail[k] = (uint8_t)++a; }
    for (a = 0, k = 0x21; k <= 0x7e; k++) if (k != 'W' && k != 'x') g_slot[a++] = (uint8_t)k;     /* W と x は大きさの基準なので使わない */
    g_font = read_file("font.bin", &n);
    if (!g_font || n < 16 || memcmp(g_font, "TQJF", 4)) { glog("font.bin がない"); return 0; }
    g_np = *(uint32_t *)(g_font + 4); g_adv_u = *(uint32_t *)(g_font + 8); g_pg = (Page *)(g_font + 16);
    if (g_np > NP || 16 + g_np * sizeof(Page) > n) return 0;
    g_code = (uint16_t *)calloc(65536, 2); if (!g_code) return 0;
    for (i = 0; i < g_np; i++) { if (g_pg[i].off + g_pg[i].size > n) return 0; for (k = 0; k < NC; k++) if (g_pg[i].ch[k]) g_code[g_pg[i].ch[k]] = (uint16_t)(i * NC + k + 1); }
    glog("font %u pages", g_np);
    return 1;
}
int to_code(uint32_t u, uint8_t *o) { uint32_t c; if (u > 65535 || !(c = g_code[u])) return 0; c--; o[0] = g_leadb[c / NC]; o[1] = g_trailb[c % NC]; return 1; }
static int uc(const char *p) { return g_pg[g_lead[(uint8_t)p[0]] - 1 < (int)g_np ? g_lead[(uint8_t)p[0]] - 1 : 0].ch[g_trail[(uint8_t)p[1]] - 1]; }

#ifdef TQJP_TEST
int jp_uc(const char *p) { return uc(p); }
#endif

/* ---- 頁の字形: 原フォントを作ったときの設定で同じ関数に作らせる ---- */
typedef uint8_t *(__fastcall *BLD_t)(uint8_t *, int, void *, uint32_t, uint32_t); static BLD_t o_bld;
typedef struct { uint8_t *font, *b; uint8_t prm[0x24], f94; uint8_t *pg[NP]; int w[256]; uint8_t wok[256]; } Base;
static Base *g_bs[32]; static int g_nb;
static uint8_t *__fastcall h_bld(uint8_t *b, int d, void *blob, uint32_t size, uint32_t x)
{
    uint8_t prm[0x24], f = b[0x94], *r; Base *s = 0; int i;
    memcpy(prm, b + 8, 0x24); r = o_bld(b, d, blob, size, x);
    for (i = 0; i < g_nb; i++) if (g_bs[i]->font == r) s = g_bs[i];
    if (!s && g_nb < 32 && (s = (Base *)malloc(sizeof *s))) g_bs[g_nb++] = s;
    if (s) { memset(s, 0, sizeof *s); s->font = r; s->b = b; memcpy(s->prm, prm, 0x24); s->f94 = f; }
    glog("font %p size %f ppem %f outline %d", r, *(float *)(prm + 4), *(float *)(r + 0x38), *(int *)(prm + 0x10));
    return r;
}
static Base *base(uint8_t *f) { int i; for (i = 0; i < g_nb; i++) if (g_bs[i]->font == f) return g_bs[i]; return 0; }
static uint8_t *page(Base *s, int p)
{
    uint8_t sv[0x24], f, *cur, *r;
    if (s->pg[p]) return s->pg[p];
    memcpy(sv, s->b + 8, 0x24); f = s->b[0x94]; cur = *(uint8_t **)(s->b + 0x34);
    memcpy(s->b + 8, s->prm, 0x24); s->b[0x94] = s->f94;
    r = o_bld(s->b, 0, g_font + g_pg[p].off, g_pg[p].size, 0);
    memcpy(s->b + 8, sv, 0x24); s->b[0x94] = f; *(uint8_t **)(s->b + 0x34) = cur;
    glog("page %d -> %p ppem %f", p, r, *(float *)(r + 0x38));
    return s->pg[p] = r;
}

/* ---- 計測（フォントの単位） ---- */
typedef int(__fastcall *MS_t)(View *, int, const char *, const char *); static MS_t o_w, o_lb, o_rb;
#define FU(f) (*(int *)((f) + 8))
#define PPEM(f) (*(float *)((f) + 0x38))
static int jpu(View *v) { return (int)((g_adv_u * (uint32_t)FU(v->font) + 500) / 1000); }
static const char *firstjp(const char *a, const char *e) { for (; a + 1 < e; a++) if (ISJP(a)) return a; return 0; }
static int __fastcall h_w(View *v, int d, const char *a, const char *e)
{
    const char *p = firstjp(a, e); int w = 0;
    if (!p) return o_w(v, d, a, e);
    while (p) { if (p > a) w += o_w(v, d, a, p); w += jpu(v); a = p + 2; p = firstjp(a, e); }
    return a < e ? w + o_w(v, d, a, e) : w;
}
static int g_on, g_i; static float g_adv[4096];
static int __fastcall h_lb(View *v, int d, const char *a, const char *e)
{
    const char *p;
    if (g_on) return 0;
    p = firstjp(a, e); return !p ? o_lb(v, d, a, e) : p == a ? 0 : o_lb(v, d, a, p);
}
static int __fastcall h_rb(View *v, int d, const char *a, const char *e)
{
    const char *p, *t = a, *l = 0;
    while ((p = firstjp(t, e)) != 0) l = t = p + 2;
    return !l ? o_rb(v, d, a, e) : l >= e ? 0 : o_rb(v, d, l, e);
}

/* ---- 折り返し ---- */
static float scale(void) { return **(float **)(*(uint8_t **)g_addr[S_SCALE] + 0x30); }
static int px(View *v, float u) { double f = u * PPEM(v->font) / FU(v->font) / scale(); int i = (int)f; return f > i ? i + 1 : i; }
static int cw(View *v, const char *p)
{
    Base *s = base(v->font); int c = (uint8_t)*p;
    if (!s) return o_w(v, 0, p, p + 1);
    if (!s->wok[c]) { s->w[c] = o_w(v, 0, p, p + 1); s->wok[c] = 1; }
    return s->w[c];
}
static int in(const uint16_t *t, int c) { while (*t) if (*t++ == c) return 1; return 0; }
static const uint16_t NOHEAD[] = { 0x3001,0x3002,0xff0c,0xff0e,0x30fb,0xff1a,0xff1b,0xff1f,0xff01,0x30fc,0x3005,0x2019,0x201d,0xff09,0x3015,0xff3d,0xff5d,0x3009,0x300b,0x300d,0x300f,0x3011,
    0x3041,0x3043,0x3045,0x3047,0x3049,0x3063,0x3083,0x3085,0x3087,0x308e,0x30a1,0x30a3,0x30a5,0x30a7,0x30a9,0x30c3,0x30e3,0x30e5,0x30e7,0x30ee,0x30f5,0x30f6,0x2026,0x2025,0x2015,0x2014,0xff05,0x3000,
    ',','.','!','?',':',';',')',']','%',0 };
static const uint16_t NOTAIL[] = { 0x2018,0x201c,0xff08,0x3014,0xff3b,0xff5b,0x3008,0x300a,0x300c,0x300e,0x3010,'(','[',0 };
/* start から maxw に収まる所まで。戻り値 = 次の行の始まり、*ow = その行の幅 */
static int brk(uint8_t *sf, const char *t, int len, int st, int maxw, int *ow, int word, uint8_t *lf)
{
    View *v = (View *)(sf + 0x28); int i = st, u = 0, best = -1, bu = 0, ju = jpu(v), prev = 0, lim;
    float k = PPEM(v->font) / FU(v->font) / scale(); lim = (int)((maxw + 1) / k) + 1;          /* 入れ物の幅は切り捨てで決まるので 1 ドットの余裕を見る */
    if (!ISJP(t + st)) lim += o_lb(v, 0, t + st, t + st + 1);
    *ow = 0; *lf = 0;
    while (i < len) {
        int c = (uint8_t)t[i], j = i + 1 < len && ISJP(t + i), n = j ? 2 : 1, ch, w;
        if (c == '\r' || c == '\n') { *lf = c == '\n'; break; }
        ch = j ? uc(t + i) : c; w = j ? ju : cw(v, t + i);
        if (i > st && (c == ' ' || ((j || prev >= 0x100) && prev != ' ' && !in(NOHEAD, ch) && !in(NOTAIL, prev)))) { best = i; bu = u; }
        if (u + w > lim && i > st && c != ' ' && (j || u + w - o_rb(v, 0, t + i, t + i + 1) > lim)) {
            if (!word) { *ow = px(v, (float)(u + w)); return i; }
            if (best > st) { *ow = px(v, (float)bu); return best; }
            if (j || prev >= 0x100) { *ow = px(v, (float)u); return i; }
        }
        u += w; i += n; prev = ch;
    }
    *ow = px(v, (float)u);
    return i;
}
typedef int(__fastcall *BR_t)(uint8_t *, int, const char *, int, int, int, int *, int, uint8_t *); static BR_t o_br;
static int __fastcall h_br(uint8_t *s, int d, const char *t, int len, int st, int maxw, int *ow, int word, uint8_t *lf)
{
    if (!*(uint32_t *)(s + 4) || st >= len || !firstjp(t + st, t + len)) return o_br(s, d, t, len, st, maxw, ow, word, lf);
    { int r = brk(s, t, len, st, maxw, ow, word & 255, lf);
#ifdef TQJP_TEST
    { char g[96]; uint32_t b = (uint32_t)GetModuleHandleA(0); extern void test_line(const char *, const char *, int); sprintf(g, "B maxw=%d st=%d e=%d/%d ret=%x", maxw, st, r, len, (uint32_t)_ReturnAddress() - b); test_line(g, t, len); }
#endif
    return r; }
}
typedef void(__fastcall *MM_t)(uint8_t *, int, const char *, int, int *, int *); static MM_t o_mm;
static void __fastcall h_mm(uint8_t *s, int d, const char *t, int maxw, int *ow, int *ol)
{
    int len, p = 0;
    if (!t || !maxw || !*(uint32_t *)(s + 4) || !firstjp(t, t + (len = (int)strlen(t)))) { o_mm(s, d, t, maxw, ow, ol); return; }
    *ow = 0; *ol = 0;
    while (p < len) {
        int w; uint8_t lf; int e = brk(s, t, len, p, maxw, &w, 1, &lf);
        if (w) { if (w > *ow) *ow = w + 1; ++*ol; if (lf) return; }
        else if (e == len) return;
        if (t[e] == '\r' || t[e] == '\n') { e++; if (!w) ++*ol; }
        else while (t[e] == ' ') e++;
        if (e <= p) e = p + 1;
        p = e;
    }
}

/* ---- 描画 ---- */
typedef struct { char *p; uint32_t x[3], n, cap; } Str;
typedef void(__fastcall *DR_t)(void *, int, Str *, float *, View *, void *, void *, void *, void *); static DR_t o_dr;
static void *o_adv;
static __declspec(naked) void h_adv(void)
{
    __asm {
        cmp g_on, 0
        jne L1
        jmp dword ptr [o_adv]
    L1: mov eax, g_i
        inc g_i
        and eax, 4095
        movss xmm0, dword ptr g_adv[eax * 4]
        ret 4
    }
}
static void __fastcall h_dr(void *t, int d, Str *s, float *pos, View *v, void *a, void *b, void *c, void *e)
{
    static char en[4096], buf[4096]; static uint8_t pg[4096], cd[4096]; uint8_t used[NP] = { 0 };
    const char *p = s->cap >= 16 ? s->p : (char *)s, *z = p + s->n; Base *bs; int n = 0, i, k; float q[2], f; View pv; Str st;
#ifdef TQJP_TEST
    test_line("D", p, s->n);
#endif
    if (!firstjp(p, z) || !(bs = base(v->font)) || g_on) { o_dr(t, d, s, pos, v, a, b, c, e); return; }
    f = PPEM(v->font) / FU(v->font);
    q[0] = pos[0] - h_lb(v, 0, p, z) * f; q[1] = pos[1];
    while (p < z && n < 4095) {
        if (p + 1 < z && ISJP(p) && g_lead[(uint8_t)*p] <= g_np) { pg[n] = g_lead[(uint8_t)p[0]]; cd[n] = g_slot[g_trail[(uint8_t)p[1]] - 1]; used[pg[n] - 1] = 1; en[n] = ' '; g_adv[n] = jpu(v) * f; p += 2; }
        else { pg[n] = 0; en[n] = g_lead[(uint8_t)*p] ? ' ' : *p; g_adv[n] = cw(v, en + n) * f; p++; }
        n++;
    }
    memset(&st, 0, sizeof st); st.n = n; st.cap = 0x7fff; pv.map = v->map;
    for (i = 0; i < (int)g_np; i++) if (used[i]) {
        for (k = 0; k < n; k++) buf[k] = pg[k] == i + 1 ? cd[k] : ' ';
        buf[n] = 0; st.p = buf; pv.font = page(bs, i);
        g_on = 1; g_i = 0; o_dr(t, d, &st, q, &pv, a, b, c, e); g_on = 0;
    }
    for (k = 0; k < n && en[k] == ' '; k++);
    if (k < n) { en[n] = 0; st.p = en; g_on = 1; g_i = 0; o_dr(t, d, &st, q, v, a, b, c, e); g_on = 0; }
}

#define HK(s, h, o) (MH_CreateHook((void *)g_addr[s], h, (void **)&o) == MH_OK)
int text_init(void)
{
    return HK(S_WIDTH, h_w, o_w) && HK(S_LBEAR, h_lb, o_lb) && HK(S_RBEAR, h_rb, o_rb) && HK(S_ADV, h_adv, o_adv) && HK(S_BREAK, h_br, o_br)
        && HK(S_MEAS, h_mm, o_mm) && HK(S_BUILD, h_bld, o_bld) && HK(S_DRAW, h_dr, o_dr);
}
