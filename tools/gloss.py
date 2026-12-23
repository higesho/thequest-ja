# 用語表: glossary.tsv + 名前の訳（names/*.out.tsv）+ 人名の部分
import re,os,json
_K="[ァ-ヶー゠・]+"
def rd(f):return [l.rstrip("\r\n").split("\t") for l in open(f,encoding="utf-8-sig") if l.strip() and l[0]!="#"]
def names():
    U={u["k"]:u for u in json.load(open("_jp/text/u.json",encoding="utf8"))};r={}
    for n in "ab":
        for a in rd(f"_jp/text/names/{n}.out.tsv"):r[a[0]]=(U[a[0]]["en"],a[1],U[a[0]]["kind"])
    return r
STOP=set("The Old A An Young Dark Blood Ancient Expert Holy Cave Swamp Orc Goblin Undead Stone Dragon Hell Ice Fire Snow Winter Mine City Bridge Wall Army Palace".split())
def persons():
    g={}
    for k,(e,j,kind) in names().items():
        e=e.strip()
        if kind not in("npc","npcname"):continue
        m=re.match(r"(?:the )?([A-Z][a-z]+(?: [A-Z][a-z]+)?) the ",e) or re.match(r"([A-Z][a-z]+), ",e) or re.match(r"(?:Lord|Sister|Brother|Father|Abbot|Captain|Judge|Mayor|Madame|Governor|Uncle|Auntie|Advocate|Master|King) ([A-Z][a-z]+(?: [A-Z][a-z]+)?)$",e)
        if m and m.group(1).split()[0] not in STOP:
            t=[x for x in re.findall(_K,j) if len(x)>1 and x not in("オーク","ゴブリン","シスター","マダム","サイクロプス","シャーマン","ドワーフ","グール")]
            if t:g[m.group(1)]=t[-1].strip("・").replace("シスター・","").replace("マダム・","")
        elif re.match(r"[A-Z][a-z]+ [A-Z][a-z]+$",e) and "・" in j:
            a,b=e.split();x=j.split("・")
            if len(x)==2 and a not in("Sister","Madame"):g.setdefault(a,x[0]);g.setdefault(b,x[1])
    return g
def gloss():
    g={}
    for k,(e,j,kind) in names().items():
        e=e.strip()
        if len(e)>2 and e!=j.strip():g[e]=j.strip()
    for a,b in persons().items():g.setdefault(a,b)
    for a in rd("_jp/text/glossary.tsv"):g[a[0]]=a[1]
    return g
_R=None
def terms(text,g):
    global _R
    if _R is None:_R=[(e,j,re.compile(r"(?<![A-Za-z])"+re.escape(e)+r"(?:s|es)?(?![A-Za-z])",0 if e[0].isupper() else re.I),e.lower()) for e,j in g.items()]
    low=text.lower();return [(e,j) for e,j,rx,l in _R if l in low and rx.search(text)]
if __name__=="__main__":
    P=persons();print(" ".join(a+"="+b for a,b in P.items()))
    for k,(e,j,kind) in names().items():
        for a,b in P.items():
            if re.search(r"\b"+a+r"\b",e) and b not in j:print(k,kind,e.strip(),"|",j,"| want",a,b)
