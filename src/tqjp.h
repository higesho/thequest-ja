/* The Quest 日本語化 DLL 共通ヘッダ */
#pragma once
#include <windows.h>
#include <stdint.h>
#include "sigs.h"
extern uint32_t g_addr[S_COUNT];   /* 起動時に .text をパターン検索して求める（sigs.h） */
extern uint32_t g_text_lo, g_text_hi, g_img_hi;
extern char g_dir[MAX_PATH], g_gamedir[MAX_PATH];
extern int g_en;
void wr_mem(uint32_t a, const void *p, int n);
int iat_hook(HMODULE mod, const char *dll, const char *fn, void *nf, void **old);
uint8_t *read_file(const char *name, DWORD *n);
int data_init(void);    /* data.c: 訳文の読み込みと差し替え */
int text_init(void);    /* text.c: 描画・計測 */
int to_code(uint32_t uc, uint8_t *o);   /* 文字 → 自作 2 バイト。無い字は 0 */
int font_load(void);
/* 2 バイト文字: 1 バイト目 = 頁、2 バイト目 = 頁の中の番号 */
extern uint8_t g_lead[256], g_trail[256];   /* 1 から始まる番号。0 = 該当しない */
#define ISJP(p) (g_lead[(uint8_t)(p)[0]] && g_trail[(uint8_t)(p)[1]])
#ifdef TQJP_TEST
void glog(const char *fmt, ...);
void test_init(void);
void test_late(HMODULE exe);
void test_line(const char *tag, const char *s, int n);
void test_miss(const char *tag, const char *s);
#else
#define glog(...) ((void)0)
#endif
