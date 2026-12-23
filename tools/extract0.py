# PDB の文字列の下調べ：レコード種別ごとの NUL 区切り文字列
exec(open("_jp/tools/pdb.py",encoding="utf8").read())
import re,collections,json
SRC=[("base","_jp/work/data/pdbs/TheQuestBase.pdb"),("res","_jp/work/data/pdbs/TheQuestRes.pdb"),("isle","_jp/work/isle/pdbs/TheQuestExpIsle.pdb"),("snd","_jp/work/data/pdbs/TheQuestSound.pdb")]
IDRE=re.compile(r"^(base|bres|isle|bmus|bsnd|bgfx)_[\w\-. ]*$")
def toks(b):
    # (offset, str) NUL終端の ASCII 列
    i=0;n=len(b)
    for m in re.finditer(rb"[\x20-\x7e\r\n\t\x82-\x88\x94\x91-\x97\xa0-\xa9\xb5\xb6]+\x00",b):
        yield m.start(),m.group()[:-1].decode("latin1")
if __name__=="__main__":
    st=collections.defaultdict(lambda:[0,0,0]);ex=collections.defaultdict(list)
    for s,p in SRC:
        P=PDB(p)
        for k,(id,b,f) in enumerate(P.rec):
            if not b or b[0] in(0x3e,0x3f):continue   # 画像
            L=[(o,t) for o,t in toks(b) if len(t)>=3 and not IDRE.match(t) and re.search("[A-Za-z]{2}",t)]
            key=(s,hex(b[0]));st[key][0]+=1;st[key][1]+=len(L);st[key][2]+=sum(len(t) for o,t in L)
            for o,t in L[:6]:ex[key].append((k,o,t[:70]))
    for k in sorted(st):
        print(k,st[k]);
        import random;random.seed(1)
        for e in random.sample(ex[k],min(7,len(ex[k]))):print("    ",e)
