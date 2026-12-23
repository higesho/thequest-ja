# 原文の抽出 → _jp/text/src.json : [{k:番号, en, kind, rec, who}] （英文の重複は 1 つにまとめ、出てくる場所は places に残す）
import sys;sys.argv=sys.argv
exec(open("_jp/tools/extract0.py",encoding="utf8").read().split(chr(10)+'if __name__')[0])
KIND={0x01:"map",0x04:"spell",0x08:"quest",0x0a:"race2",0x0c:"disease",0x15:"item",0x1c:"monster",0x1e:"npcname",0x24:"shared",0x28:"script",0x2a:"npc",0x35:"scene",0x49:"mapobj",0x4e:"race",0x50:"skill",0x52:"attr",0xcd:"world"}
ID=re.compile(r"^.?(base|bres|isle|bmus|bsnd)_[\w\-. ]*$")
IDA=re.compile(r"^(base|bres|isle|bmus|bsnd)_[\w\-. ]*$")
units=[]
def run():
    for s,p in SRC:
        P=PDB(p)
        for k,(id,b,f) in enumerate(P.rec):
            if not b or b[0] not in KIND:continue
            kind=KIND[b[0]];ident=""
            T=[t for o,t in toks(b)]
            txt=[]
            for t in T:
                if ID.match(t):
                    if not ident:ident=t[1:] if not IDA.match(t) else t
                    txt.append(("id",t));continue
                txt.append(("t",t))
            yield s,k,b[0],kind,ident,txt,b
if __name__=="__main__":
    import collections
    seen=collections.OrderedDict();drop=collections.Counter()
    for s,k,ty,kind,ident,txt,b in run():
        if s=="snd":continue
        n=0
        for c,t in txt:
            if c=="id":continue
            if kind=="map" and t.startswith("G"):t=t[1:]
            if "#" in t and IDA.match(t.split("#")[0]):t=t.split("#",1)[1]
            if not re.search("[A-Za-z]{2}",t) or (len(t)<3 and kind!="attr"):drop[t]+=1;continue
            seen.setdefault(t,[]).append((s,k,kind,ident,n));n+=1
    print(len(seen),sum(map(len,seen)))
    json.dump([{"en":t,"p":v} for t,v in seen.items()],open("_jp/text/raw.json","w",encoding="utf8"),ensure_ascii=False,indent=0)
    import random
    c=collections.Counter(v[0][2] for v in seen.values());print(c)
    ch=collections.Counter()
    for t in seen:
        for m in re.findall(r"[^A-Za-z0-9 .,'!?\-\r\n:;\"()]",t):ch[repr(m)]+=1
    print(ch)
    for t in seen:
        if re.search(r"[%$<>{}\[\]_#@^|~\\*=+&]",t):print(seen[t][0],repr(t)[:160])
