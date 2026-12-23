# 訳をまとめて build/TQ_JP/text.tsv（英文のハッシュ<TAB>訳）と font.bin を作る
#   優先順位: text/fixes.tsv（番号<TAB>訳） > text/out・names。最後に text/postfix.tsv（元<TAB>先）で表記をそろえる
import json,re,os,sys,glob,collections,struct,io
sys.path.insert(0,"_jp/tools")
exec(open("_jp/tools/extract0.py",encoding="utf8").read().split(chr(10)+'if __name__')[0])
from gloss import rd
IDA=re.compile(r"^(base|bres|isle|bmus|bsnd)_[\w\-. ]*$")
EX=set("base bres bmus bsnd isle expback exppack3 exppack2 exppack1 int worlds exit teleport hole fall ladderdown townportal normal pm am Player".split())|{"The ","the ","an"}
SKIP=re.compile(r"^(exppack\d|Greet(Good|Bad|Living|Undead)|GreetingState\d|NoQuest|[A-Z][A-Za-z]*(Shared|Talk))$")   # 内部の名前
def fnv(b,exe):
    h=0xcbf29ce484222325
    for c in (b"E" if exe else b"")+b:h=((h^c)*0x100000001b3)&0xffffffffffffffff
    return "%016x"%h
def loadtr():
    T={}
    for f in sorted(glob.glob("_jp/text/names/*.out.tsv"))+sorted(glob.glob("_jp/text/out/*.tsv")):
        for l in open(f,encoding="utf-8-sig"):
            a=l.rstrip("\r\n").split("\t")
            if len(a)==3 and a[1] in("N","主","題","-","?"):a=[a[0],a[2]]
            if len(a)>=2 and a[0][:1] in "ux" and a[1].strip():T[a[0]]=a[1]
    if os.path.exists("_jp/text/fixes.tsv"):
        for l in open("_jp/text/fixes.tsv",encoding="utf8"):
            a=l.rstrip("\r\n").split("\t")
            if len(a)>1:T[a[0]]=a[1]
    P=[l.rstrip("\r\n").split("\t") for l in open("_jp/text/postfix.tsv",encoding="utf8") if "\t" in l] if os.path.exists("_jp/text/postfix.tsv") else []
    for k in T:
        for a,b in P:
            if a in T[k]:T[k]=T[k].replace(a,b)
    return T
def esc(s):return s.replace("\\","\\\\").replace("\r","\\r").replace("\n","\\n").replace("\t","\\t")
def unesc(s):return s.replace("\\r","\r").replace("\\n","\n").replace("\\t","\t").replace("\\g","\t")
def tidy(j):
    j=unesc(j);j=j.replace("〜","～").replace("—","―").replace("−","－")
    return j
def build():
    T=loadtr();U={u["k"]:u for u in json.load(open("_jp/text/u.json",encoding="utf8"))}
    ex={}
    for f in("x01","x02"):
        for l in open(f"_jp/text/chunks/{f}.tsv",encoding="utf8"):
            if l[0]=="x":a=l.rstrip("\n").split("\t");ex[a[0]]=a[2]
    en={u["en"]:tidy(T[k]) for k,u in U.items() if k in T and not SKIP.match(u["en"]) and tidy(T[k])!=u["en"]}
    R={};miss=[u for k,u in U.items() if k not in T]
    def add(e,j):R.setdefault(fnv(e.encode("latin1"),0),(e,j))
    for e,j in en.items():
        add(e,j)
        for n in(1,2):                                             # 前の 1〜2 バイトが混ざったもの
            m=re.match(r"^([^A-Za-z]{%d})(?=[\"'(*.A-Z])"%n,e)
            if not m:continue
            add(e[len(m.group(1)):],j[len(m.group(1)):] if j.startswith(m.group(1)) else j)
    if os.path.exists("_jp/text/extra.tsv"):                          # 抽出から漏れた短い文（英文<TAB>訳）
        for l in open("_jp/text/extra.tsv",encoding="utf8"):
            a=l.rstrip("\r\n").split("\t")
            if len(a)>1:add(unesc(a[0]),tidy(a[1]))
    for pre,e,j in(("bres_key_lockpick02","Lockpick","ロックピック"),):   # 直前の文字列で訳し分ける（data.c の ctx）
        add("?"+e,"?");add(pre+"|"+e,j)
    # id#質問文 と、先頭に印の付いた名前
    for s,p in SRC:
        for id,b,f in PDB(p).rec:
            if not b:continue
            for o,t in toks(b):
                if "#" in t and IDA.match(t.split("#")[0]):
                    a,q=t.split("#",1)
                    if q in en:add(t,a+"#"+en[q])
    X=[]
    for k,e in ex.items():
        s=unesc(e)
        if k in T and s not in EX and ".cpp" not in s and tidy(T[k])!=s:X.append((fnv(s.encode("latin1"),1),tidy(T[k]),k))
    X.append((fnv(b"s",1),"","plural"))                        # 「, %u round%s」の複数形
    X.append((fnv(b"Fortify skill",1),"技能強化","fskill"))      # 抽出から漏れていた
    X.append((fnv(b".",1),"。","period"))                      # 「You have found 」＋品名＋「.」
    return R,X,miss,en
if __name__=="__main__":
    R,X,miss,en=build();os.makedirs("_jp/build/TQ_JP",exist_ok=True)
    C=collections.Counter()
    for e,j in R.values():C.update(c for c in j if ord(c)>126 and not 0xe000<=ord(c)<0xe100)
    for h,j,k in X:C.update(c for c in j if ord(c)>126 and not 0xe000<=ord(c)<0xe100)
    with open("_jp/build/TQ_JP/text.tsv","w",encoding="utf8",newline="\r\n") as o:
        for h,(e,j) in R.items():o.write(h+"\t"+esc(j)+"\n")
        for h,j,k in X:o.write(h+"\t"+esc(j)+"\n")
    import mkfont;n=mkfont.make([c for c,_ in C.most_common()],"_jp/build/TQ_JP/font.bin")
    print("本文 %d 件、exe %d 件、未訳 %d 件、字 %d 種、頁 %d"%(len(R),len(X),len(miss),len(C),n))
    if len(sys.argv)>1:print([(u["k"],u["en"][:40]) for u in miss][:60])
