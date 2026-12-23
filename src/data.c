/* 訳文: TQ_JP\text.tsv を読み、ゲームが読み込む文字列と exe の中の文字列を差し替える
 *   1 行 = 英文のハッシュ（FNV1a 64bit の 16 進 16 桁） <TAB> 訳文（UTF-8。\r \n \t \g は制御文字）
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "tqjp.h"
#include "minhook/include/MinHook.h"

#define HN (1 << 15)
typedef struct Ent { uint64_t h; char *jp; int len; char *en; struct Ent *nx, *nj; } Ent;   /* en = 実際に見た英文（セーブに書き戻すため） */
static Ent *g_h[HN], *g_j[HN];
static char *g_pool; static uint32_t g_plo, g_phi;
#define MAGIC 0x4a515431u

static uint64_t fnv(const char *s, int exe)
{
    uint64_t h = 0xcbf29ce484222325ull;
    if (exe) h = (h ^ 'E') * 0x100000001b3ull;
    while (*s) h = (h ^ (uint8_t)*s++) * 0x100000001b3ull;
    return h;
}
static uint32_t sh(const char *s) { uint32_t h = 2166136261u; while (*s) h = (h ^ (uint8_t)*s++) * 16777619u; return h & (HN - 1); }
static Ent *find(uint64_t h) { Ent *e = g_h[(uint32_t)h & (HN - 1)]; while (e && e->h != h) e = e->nx; return e; }

static int load(void)
{
    DWORD n; uint8_t *f = read_file("text.tsv", &n), *p, *e; char *o; int cnt = 0, miss = 0;
    if (!f) { glog("text.tsv がない"); return 0; }
    g_pool = (char *)malloc(n * 2 + 4096); if (!g_pool) return 0;
    o = g_pool; g_plo = (uint32_t)g_pool; e = f + n; p = f;
    if (n > 3 && p[0] == 0xef) p += 3;
    while (p < e) {
        uint8_t *q = p, *t; uint64_t h = 0; int i; Ent *x;
        while (q < e && *q != '\n') q++;
        t = q; while (t > p && t[-1] == '\r') t--;
        *t = 0;
        for (i = 0; i < 16; i++) { int c = p[i]; c = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 87 : -1; if (c < 0) break; h = h << 4 | c; }
        if (i == 16 && p[16] == '\t') {
            uint8_t *s = p + 17; char *st;
            o = (char *)(((uint32_t)o + 3) & ~3); ((uint32_t *)o)[0] = MAGIC; ((uint32_t *)o)[1] = 0; o += 8; st = o;
            while (*s) {
                uint32_t u = *s; int k = u < 0x80 ? 1 : u < 0xe0 ? 2 : u < 0xf0 ? 3 : 4;
                if (k == 1) {
                    if (u == '\\' && s[1]) { s++; *o++ = *s == 'r' ? '\r' : *s == 'n' ? '\n' : *s == 't' || *s == 'g' ? '\t' : *s == 'x' ? '\x01' : *s; s++; continue; }
                    *o++ = (char)u; s++; continue;
                }
                u &= 0x7f >> k; for (i = 1; i < k && (s[i] & 0xc0) == 0x80; i++) u = u << 6 | (s[i] & 0x3f); s += i;
                if (u >= 0xe000 && u < 0xe100) { *o++ = (char)(u & 255); continue; }        /* ゲームの特殊文字（金貨など） */
                { uint8_t c[2]; if (to_code(u, c)) { *o++ = c[0]; *o++ = c[1]; } else { *o++ = '?'; miss++; } }
            }
            *o++ = 0;
            if (!find(h) && (x = (Ent *)calloc(1, sizeof *x))) {
                uint32_t k = (uint32_t)h & (HN - 1), j = sh(st);
                x->h = h; x->jp = st; x->len = (int)strlen(st); x->nx = g_h[k]; g_h[k] = x; x->nj = g_j[j]; g_j[j] = x; cnt++;
            }
        }
        p = q + 1;
    }
    g_phi = (uint32_t)o; free(f);
    glog("text %d 件、字形なし %d", cnt, miss);
    return cnt > 0;
}

/* ---- SArchive（+8 書き込み中、+1c 現在位置） ---- */
typedef struct { uint32_t a[2]; uint8_t w; uint8_t p[3]; uint32_t b[4]; char *cur; } Ar;
typedef struct { union { char b[16]; char *p; } u; uint32_t n, cap; } Str;
typedef void(__fastcall *AR_t)(Ar *, int, void *);
static AR_t o_ars, o_arc, o_arp;
static CRITICAL_SECTION g_cs;

static int hasjp(const char *s) { for (; *s; s++) if (ISJP(s)) return 1; return 0; }
/* 訳文 → 英文（セーブには英文を書く） */
static const char *back(const char *s)
{
    Ent *e; if (!s || !hasjp(s)) return 0;
    for (e = g_j[sh(s)]; e; e = e->nj) if (e->en && !strcmp(e->jp, s)) return e->en;
#ifdef TQJP_TEST
    test_miss("SAVE", s);
#endif
    return 0;
}
/* 同じ英文で訳し分けるもの: 直前の文字列（番号など）をつないだ「前|英文」の行があればそちらを使う。
   目印として「?英文」の行を置いた英文だけを調べる */
static Ent *ctx(const char *c, Ent *x)
{
    char b[128]; const char *q; int n = (int)strlen(c); Ent *y;
    if (n > 60) return x;
    b[0] = '?'; memcpy(b + 1, c, n + 1); if (!find(fnv(b, 0)) || c[-1]) return x;
    for (q = c - 1; c - q < 50 && q[-1] >= 0x21 && q[-1] < 0x7f; q--) ;
    n = (int)(c - 1 - q); memcpy(b, q, n); b[n] = '|'; strcpy(b + n + 1, c);
    y = find(fnv(b, 0)); return y ? y : x;
}
static void rd(Ar *a, void *o, AR_t f)
{
    char *c = a->cur, *e; Ent *x;
    if (!*c || !(x = find(fnv(c, 0)))) {
#ifdef TQJP_TEST
        if (c[0] && c[1] && c[2]) test_miss("READ", c);
#endif
        f(a, 0, o); return; }
    e = c + strlen(c) + 1; x = ctx(c, x);
    if (!x->en) { EnterCriticalSection(&g_cs); if (!x->en) x->en = _strdup(c); LeaveCriticalSection(&g_cs); }
    a->cur = x->jp; f(a, 0, o); a->cur = e;
}
static void __fastcall h_ars(Ar *a, int d, void *o)
{
    if (!a->w) { rd(a, o, o_ars); return; }
    { Str *s = (Str *)o, t; const char *e = back(s->cap >= 16 ? s->u.p : s->u.b);
      if (!e) { o_ars(a, d, o); return; }
      t.u.p = (char *)e; t.n = (uint32_t)strlen(e); t.cap = 0x7fffffff; o_ars(a, d, &t); }
}
static void wc(Ar *a, void *o, AR_t f)
{
    const char *e;
    if (!a->w) { rd(a, o, f); return; }
    e = back(*(const char **)o); f(a, 0, e ? (void *)&e : o);
}
static void __fastcall h_arc(Ar *a, int d, void *o) { wc(a, o, o_arc); }
static void __fastcall h_arp(Ar *a, int d, void *o) { wc(a, o, o_arp); }

/* 長さつきで exe の文字列を渡す所: 英文の長さが来たら訳文の長さに直す */
typedef void *(__fastcall *AS_t)(void *, int, const char *, uint32_t); static AS_t o_as, o_ap;
static uint32_t fixlen(const char *s, uint32_t n)
{
    if ((uint32_t)s < g_plo || (uint32_t)s >= g_phi || ((uint32_t)s & 3)) return n;
    if (((const uint32_t *)s)[-2] == MAGIC && ((const uint32_t *)s)[-1] == n) return (uint32_t)strlen(s);
    return n;
}
static void *__fastcall h_as(void *t, int d, const char *s, uint32_t n) { return o_as(t, d, s, fixlen(s, n)); }
static void *__fastcall h_ap(void *t, int d, const char *s, uint32_t n) { return o_ap(t, d, s, fixlen(s, n)); }

/* スクリプトの中の文字列定数（記録ごと丸写しで読まれるので、使うときに差し替える） */
typedef void *(__fastcall *SV_t)(void *, int, const char *); static SV_t o_sadd, o_sset;
static const char *scr(const char *s)
{
    Ent *x; if (!s || !*s) return s;
    x = find(fnv(s, 0));
#ifdef TQJP_TEST
    if (!x) test_miss("SCR", s);
#endif
    return x ? x->jp : s;
}
#ifdef TQJP_TEST
const char *test_scr(const char *s) { return scr(s); }
#endif
static void *__fastcall h_sadd(void *t, int d, const char *s) { return o_sadd(t, d, ((uint8_t *)t)[0x1c] ? scr(s) : s); }   /* +1c = 1 なら文字列（0 は数） */
static void *__fastcall h_sset(void *t, int d, const char *s) { return o_sset(t, d, scr(s)); }

/* ---- exe の中の文字列 ---- */
static int immform(const uint8_t *s)      /* s は 4 バイト値の位置。命令の即値なら 1 */
{
    uint8_t b = s[-1];
    if (b == 0x68 || (b >= 0xb8 && b <= 0xbf)) return 1;
    if (s[-2] == 0xc7 && (b & 0xf8) == 0) return 1;
    if (s[-3] == 0xc7 && s[-2] >= 0x40 && s[-2] < 0x48) return 1;
    if (s[-4] == 0xc7 && s[-3] == 0x44) return 1;
    if (s[-6] == 0xc7 && ((s[-5] & 0xf8) == 0x80 || s[-5] == 5)) return 1;
    if (s[-7] == 0xc7 && s[-6] == 0x84) return 1;
    return 0;
}
static int exe_strings(void)
{
    uint8_t *b = (uint8_t *)GetModuleHandleA(0); IMAGE_NT_HEADERS *h = (IMAGE_NT_HEADERS *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew);
    IMAGE_DATA_DIRECTORY dd = h->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC];
    uint8_t *p = b + dd.VirtualAddress, *e = p + dd.Size; int n = 0;
    uint32_t lib = g_addr[S_LIB];
    static char *empty; uint32_t lastan = 0;
    empty = (char *)calloc(1, 8);
    if (!dd.VirtualAddress || !dd.Size) return 0;
    while (p < e) {
        IMAGE_BASE_RELOCATION *r = (IMAGE_BASE_RELOCATION *)p; WORD *w = (WORD *)(r + 1); int c, i;
        if (r->SizeOfBlock < 8) break;
        c = (r->SizeOfBlock - 8) / 2;
        for (i = 0; i < c; i++) {
            uint8_t *s = b + r->VirtualAddress + (w[i] & 0xfff); uint32_t v; Ent *x; const char *t; int text;
            if (w[i] >> 12 != 3) continue;
            v = *(uint32_t *)s; if (v < g_text_hi || v >= g_img_hi - 8) continue;
            text = (uint32_t)s < g_text_hi;
            if (text && (uint32_t)s >= lib) continue;                       /* ここから後ろは共通ライブラリ */
            /* 文字列の終わりを直接指す所（長さの計算が畳まれたもの）。前の参照のすぐ手前にある */
            t = (const char *)v;
            if (text && !immform(s)) continue;
            if (text && *t == 0 && s[-1] == 0x68 && s[4] == 0x68) {
                uint32_t v2 = *(uint32_t *)(s + 5);
                if (v2 < v && v - v2 < 64 && strlen((char *)v2) == v - v2 && (x = find(fnv((char *)v2, 1)))) { uint32_t q = (uint32_t)x->jp + x->len; wr_mem((uint32_t)s, &q, 4); }
                continue;
            }
            if (t[-1] || (uint8_t)*t < 9) continue;
            /* 冠詞 an / a（日本語では空にする） */
            if (text && (t[0] == 'a' || t[0] == 'A') && (t[1] == 0 || (t[1] == 'n' && t[2] == 0))) {
                if (t[1] == 'n') { uint32_t q = (uint32_t)empty; lastan = (uint32_t)s; wr_mem((uint32_t)s, &q, 4); }
                else if (lastan && (uint32_t)s - lastan < 16) { uint32_t q = (uint32_t)empty; wr_mem((uint32_t)s, &q, 4); lastan = 0; }
                continue;
            }
            x = find(fnv(t, 1)); if (!x) continue;
            ((uint32_t *)x->jp)[-1] = (uint32_t)strlen(t);
            { uint32_t q = (uint32_t)x->jp; wr_mem((uint32_t)s, &q, 4); n++; }
        }
        p += r->SizeOfBlock;
    }
    glog("exe %d か所", n);
    return n > 0;
}

int data_init(void)
{
    InitializeCriticalSection(&g_cs);
    if (!load()) return 0;
    if (!exe_strings()) return 0;
    return MH_CreateHook((void *)g_addr[S_ARS], h_ars, (void **)&o_ars) == MH_OK && MH_CreateHook((void *)g_addr[S_ARC], h_arc, (void **)&o_arc) == MH_OK
        && MH_CreateHook((void *)g_addr[S_ARP], h_arp, (void **)&o_arp) == MH_OK && MH_CreateHook((void *)g_addr[S_ASSIGN], h_as, (void **)&o_as) == MH_OK
        && MH_CreateHook((void *)g_addr[S_APPEND], h_ap, (void **)&o_ap) == MH_OK
        && MH_CreateHook((void *)g_addr[S_SADD], h_sadd, (void **)&o_sadd) == MH_OK && MH_CreateHook((void *)g_addr[S_SSET], h_sset, (void **)&o_sset) == MH_OK;
}
