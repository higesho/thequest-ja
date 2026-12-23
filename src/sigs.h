/* 検索式フックのパターン（tools/mksig.py が 起動中の .text から作る。手で直さない）
   pat: 伏せ字付きバイト列、off: 一致位置から目的の位置までの距離
   kind 0: その位置、1: その位置の 4 バイト値（即値のアドレス）、2: その位置の call の行き先 */
#pragma once
typedef struct { const char *name, *pat; int off, kind; } Sig;
enum { S_WIDTH, S_LBEAR, S_RBEAR, S_ADV, S_BREAK, S_MEAS, S_DRAW, S_BUILD, S_ARS, S_ARC, S_ARP, S_ASSIGN, S_APPEND, S_SADD, S_SSET, S_LIB, S_SCALE, S_COUNT };
#ifdef TQJP_SIGS_TABLE
static const Sig g_sigs[S_COUNT] = {
    { "WIDTH", "83 ec 1c 53 8b 5c 24 28 33 d2 56 57 8b f9 89 54", 0, 0 },   /* 00039f70 */
    { "LBEAR", "55 8b ec 83 e4 f8 83 ec 34 53 56 57 8b 7d 08 33", 0, 0 },   /* 000397f0 */
    { "RBEAR", "55 8b ec 83 e4 f8 83 ec 34 8b 45 08 53 56 8b 75", 0, 0 },   /* 00039ad0 */
    { "ADV", "51 53 8a 5c 24 0c 8d 44 24 0c 56 57 8b f9 88 5c", 0, 0 },   /* 0003a100 */
    { "BREAK", "8b 54 24 0c 83 ec 08 53 8b 5c 24 20 55 8b e9 8b", 0, 0 },   /* 0003b650 */
    { "MEAS", "83 ec 1c 53 55 8b 6c 24 28 89 4c 24 10 56 57 85", 0, 0 },   /* 0003b3a0 */
    { "DRAW", "55 8b ec 83 e4 f8 81 ec b8 00 00 00 56 8b f1 57", 0, 0 },   /* 000b4a20 */
    { "BUILD", "55 8b ec 83 e4 f8 8b 55 08 56 8b f1 57 85 d2 74", 0, 0 },   /* 001e0680 */
    { "ARS", "55 8b ec 64 a1 00 00 00 00 6a ff 68 ?? ?? ?? ?? 50 64 89 25 00 00 00 00 83 ec 18 56 8b f1 57 80", 0, 0 },   /* 00038e90 */
    { "ARC", "53 8b d9 56 80 7b 08 00 74 52 8b 44 24 0c 8b 08", 0, 0 },   /* 00039000 */
    { "ARP", "56 8b f1 80 7e 08 00 74 53 8b 44 24 08 57 8b 08", 0, 0 },   /* 000390b0 */
    { "ASSIGN", "53 8b 5c 24 08 56 8b f1 85 db 74 57 8b 4e 14 83 f9 10 72 04 8b 06 eb 02 8b c6 3b d8 72 45 83 f9 10 72 04 8b 16 eb 02 8b d6 8b 46 10 03 c2 3b c3 76 31 83 f9 10 72 16 ff 74 24 10 8b 06 8b ce 2b d8 53 56 e8 ?? ?? ?? ?? 5e 5b c2 08 00 ff 74 24 10 8b c6 8b ce 2b d8 53 56 e8 ?? ?? ?? ?? 5e 5b c2 08 00 57", 0, 0 },   /* 0001c420 */
    { "APPEND", "53 8b 5c 24 08 56 8b f1 85 db 74 57 8b 4e 14 83 f9 10 72 04 8b 06 eb 02 8b c6 3b d8 72 45 83 f9 10 72 04 8b 16 eb 02 8b d6 8b 46 10 03 c2 3b c3 76 31 83 f9 10 72 16 ff 74 24 10 8b 06 8b ce 2b d8 53 56 e8 ?? ?? ?? ?? 5e 5b c2 08 00 ff 74 24 10 8b c6 8b ce 2b d8 53 56 e8 ?? ?? ?? ?? 5e 5b c2 08 00 8b", 0, 0 },   /* 000189f0 */
    { "SADD", "56 8b f1 57 80 7e 1c 00 75 23 8b 44 24 0c 85 c0", 0, 0 },   /* 0011cb40 */
    { "SSET", "55 8b ec 64 a1 00 00 00 00 6a ff 68 ?? ?? ?? ?? 50 64 89 25 00 00 00 00 83 ec 1c 56 ff 75 08 8b", 0, 0 },   /* 0011d260 */
    { "LIB", "55 8b ec 83 e4 f8 8b 45 08 81 ec 00 06 00 00 80", 0, 0 },   /* 001dacc0 */
    { "SCALE", "03 c2 50 e8 ?? ?? ?? ?? 66 0f 6e 46 08 83 ec 08 0f 5b c0 66 0f 6e c8 0f 5b c9 a1 ?? ?? ?? ?? 8b 40 30 f3 0f 59 4e 38 f3 0f 5e c8", 27, 1 },   /* 0003b6c9 */
};
#endif
