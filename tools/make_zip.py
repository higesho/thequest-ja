# リリース用 zip を作る：release/TheQuest_JP.zip
#   winmm.dll（本番ビルド）、TQ_JP\（text.tsv・font.bin）、読んでください.txt、OFL.txt、MinHook のライセンス
# 日本語のファイル名は cp932 のまま入れ、UTF-8 フラグは立てない。区切りは / にする。
import os, sys, zipfile, hashlib

J = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(J, 'release', 'TheQuest_JP.zip')
DATE = (2026, 12, 23, 12, 0, 0)

class CpInfo(zipfile.ZipInfo):
    def _encodeFilenameFlags(self):
        return self.filename.encode('cp932'), self.flag_bits & ~0x800

def add(z, data, name):
    zi = CpInfo(name, date_time=DATE)
    zi.compress_type = zipfile.ZIP_DEFLATED
    zi.external_attr = 0o644 << 16
    z.writestr(zi, data)

def crlf_bom(p):
    t = open(p, encoding='utf-8-sig').read().replace('\r\n', '\n').replace('\n', '\r\n')
    return b'\xef\xbb\xbf' + t.encode('utf-8')

def main():
    dll = os.path.join(J, 'build', 'winmm.dll')
    b = open(dll, 'rb').read()
    for bad in (b'tqjp.log', b'TQJP_TEST', b'-TEST', b'drawn.txt', b'cmd.txt', b'capture'):
        if bad in b: sys.exit('test build? found %r' % bad)
    D = os.path.join(J, 'build', 'TQ_JP')
    files = [(b, 'winmm.dll')]
    for r, _, fs in os.walk(D):
        for n in sorted(fs):
            p = os.path.join(r, n)
            files.append((open(p, 'rb').read(), 'TQ_JP/' + os.path.relpath(p, D).replace(os.sep, '/')))
    files += [(crlf_bom(os.path.join(J, 'release', '読んでください.txt')), '読んでください.txt'),
              (crlf_bom(os.path.join(J, 'release', 'OFL.txt')), 'OFL.txt'),
              (open(os.path.join(J, 'src', 'minhook', 'LICENSE.txt'), 'rb').read(), 'MinHook_LICENSE.txt')]
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    if os.path.exists(OUT): os.remove(OUT)
    with zipfile.ZipFile(OUT, 'w') as z:
        for data, name in files:
            add(z, data, name)
    print(OUT, os.path.getsize(OUT), hashlib.sha256(open(OUT, 'rb').read()).hexdigest())
    for i in zipfile.ZipFile(OUT).infolist():
        print(' ', i.filename.encode('cp437').decode('cp932', 'replace'), i.file_size, hex(i.flag_bits))

if __name__ == '__main__':
    main()
