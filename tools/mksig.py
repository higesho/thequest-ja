# 検索式フックのパターンを、起動中のメモリの写し（work/dump.bin）の .text から作り、src/sigs.h に書く
#   種類 0: 一致位置+距離がその関数 / 1: 一致位置+距離にある 4 バイトの値 / 2: 一致位置+距離にある call の行き先
#   伏せる: 再配置される 4 バイト値、call/jmp/jcc の rel32
import os, struct, sys
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
os.chdir(os.path.join(ROOT, '..')); sys.path.insert(0, '_jp/tools')
D = open('_jp/work/dump.bin', 'rb').read(); BASE = 0; CVA = 0x1000; CODE = D[0x1000:0x1000+0x2b6676]
MASKED = bytearray(len(CODE))
def relocs():
    p = 0x37e000
    while p < 0x37e000+0x15148:
        a, n = struct.unpack_from('<II', D, p)
        if n < 8: break
        for i in range((n-8)//2):
            w = struct.unpack_from('<H', D, p+8+2*i)[0]
            if w >> 12 == 3: yield a+(w & 0xfff)
        p += n
for r in relocs():
    if CVA <= r < CVA+len(CODE):
        for k in range(4): MASKED[r-CVA+k] = 1
for i in range(len(CODE) - 5):
    b = CODE[i]
    if b in (0xe8, 0xe9) and not MASKED[i]:
        t = CVA + i + 5 + struct.unpack_from('<i', CODE, i + 1)[0]
        if CVA <= t < CVA + len(CODE):
            for k in range(1, 5): MASKED[i + k] = 1
    if b == 0x0f and 0x80 <= CODE[i + 1] <= 0x8f:
        t = CVA + i + 6 + struct.unpack_from('<i', CODE, i + 2)[0]
        if CVA <= t < CVA + len(CODE):
            for k in range(2, 6): MASKED[i + k] = 1

def hits(lo, hi, limit=2):
    pat = CODE[lo:hi]; m = [not MASKED[j] for j in range(lo, hi)]
    k = next((j for j in range(len(m) - 3) if all(m[j:j + 4])), None)
    if k is None: return None
    key = pat[k:k + 4]; out = []; i = CODE.find(key)
    while i >= 0:
        s = i - k
        if s >= 0 and s + len(pat) <= len(CODE) and all(not mm or CODE[s + j] == pat[j] for j, mm in enumerate(m)):
            out.append(s)
            if len(out) >= limit: break
        i = CODE.find(key, i + 1)
    return out

def make(va, pres=(0, 8, 16, 24, 32), minpost=16):
    t = va - CVA
    for post in range(minpost, 129, 4):
        for pre in pres:
            lo, hi = t - pre, t + post
            if lo < 0 or hi > len(CODE): continue
            if sum(1 for j in range(lo, hi) if not MASKED[j]) < 10: continue
            if hits(lo, hi) == [lo]:
                s = ' '.join('??' if MASKED[j] else '%02x' % CODE[j] for j in range(lo, hi))
                return s, pre
    return None

def calls_to(target):
    out = []
    for i in range(len(CODE) - 5):
        if CODE[i] == 0xe8 and CVA + i + 5 + struct.unpack_from('<i', CODE, i + 1)[0] == target: out.append(CVA + i)
    return out

def imm_refs(value):
    """value を即値／変位に持つ命令の、その 4 バイトの位置"""
    key = struct.pack('<I', value); out = []; i = CODE.find(key)
    while i >= 0:
        out.append(CVA + i); i = CODE.find(key, i + 1)
    return out

SIGS = [
    ('WIDTH', 0x39f70, 0), ('LBEAR', 0x397f0, 0), ('RBEAR', 0x39ad0, 0), ('ADV', 0x3a100, 0),
    ('BREAK', 0x3b650, 0), ('MEAS', 0x3b3a0, 0), ('DRAW', 0xb4a20, 0), ('BUILD', 0x1e0680, 0),
    ('ARS', 0x38e90, 0), ('ARC', 0x39000, 0), ('ARP', 0x390b0, 0), ('ASSIGN', 0x1c420, 0), ('APPEND', 0x189f0, 0),
    ('SADD', 0x11cb40, 0), ('SSET', 0x11d260, 0),     # スクリプトの文字列定数（つなぐ・置く）
    ('LIB', 0x1dacc0, 0),        # ここから後ろは共通ライブラリ（文字列を差し替えない）
    ('SCALE', 0x3b6c9, 'V'),     # 画面の設定への変数（[[これ]+0x30] = 倍率）
]

if __name__ == '__main__':
    out = []
    for name, va, kind in SIGS:
        r = None
        if kind == 'P':
            r = make(va, (2, 6, 10, 14, 20, 28, 36))
            if r: s, pre = r; out.append((name, s, pre, 0, va))
        elif kind == 'V':
            r = make(va, (1, 2, 4, 8, 12, 16, 23, 27, 31))
            if r: s, pre = r; out.append((name, s, pre, 1, va))
        elif kind == 0:
            r = make(va, (0,))
            if r: s, pre = r; out.append((name, s, pre, 0, va))
            else:
                for site in calls_to(va):
                    r = make(site)
                    if r: s, pre = r; out.append((name, s, pre, 2, site)); break
        else:
            for site in imm_refs(va):
                r = make(site, (0, 1, 2, 3, 6, 8, 12, 16, 23, 27, 31))
                if r: s, pre = r; out.append((name, s, pre, 1, site)); break
        if not r: raise SystemExit('not unique: %s %08x' % (name, va))
        print('%-11s kind=%d site=%08x pre=%2d len=%d' % (name, out[-1][3], out[-1][4], out[-1][2], len(out[-1][1].split())))
    lines = ['    { "%s", "%s", %d, %d },   /* %08x */' % (n, s, pre, k, site) for n, s, pre, k, site in out]
    hdr = ('/* 検索式フックのパターン（tools/mksig.py が 起動中の .text から作る。手で直さない）\n'
           '   pat: 伏せ字付きバイト列、off: 一致位置から目的の位置までの距離\n'
           '   kind 0: その位置、1: その位置の 4 バイト値（即値のアドレス）、2: その位置の call の行き先 */\n'
           '#pragma once\n'
           'typedef struct { const char *name, *pat; int off, kind; } Sig;\n'
           'enum { ' + ', '.join('S_' + e[0] for e in SIGS) + ', S_COUNT };\n'
           '#ifdef TQJP_SIGS_TABLE\n'
           'static const Sig g_sigs[S_COUNT] = {\n' + '\n'.join(lines) + '\n};\n'
           '#endif\n')
    p = os.path.join(ROOT, 'src', 'sigs.h')
    open(p, 'w', encoding='utf-8', newline='\r\n').write(hdr)
    print(p)
