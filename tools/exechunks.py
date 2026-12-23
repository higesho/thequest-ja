# exe の画面文字列を選んで text/chunks/x01〜.tsv にする（番号は x+RVA）
import json,re,sys
sys.path.insert(0,"_jp/tools");from gloss import gloss,terms;from jobs import esc
E=[(int(r,16) if isinstance(r,str) else r,s,x) for r,s,x in json.load(open("_jp/work/exestr.json",encoding="utf8"))]
BAD=[(0x30830f,0x308310),(0x30b600+0x200,0x30c670),(0x30c740,0x30da50),(0x30ea50,0x30ec00),(0x3124ec,0x3128d0),(0x313540,0x3135a8),(0x317310,0x317330),(0x31737c,0x317a00),(0x315ad0,0x315b98),(0x315c14,0x315c80)]
OKR=[(0x2fe5a0,0x2fe5b8),(0x2fe620,0x2fe632),(0x2fe8f8,0x2feb98),(0x301618,0x317374)]
out=[];seen=set()
END={}
for r,t,x in E:END[r]=r+len(t.encode("latin1","replace"))
cov=[];last=(0,0)
for r in sorted(END):
    if r<last[1] and END[r]<=last[1]:cov.append(r)
    else:last=(r,END[r])
cov=set(cov)
import collections
for r,s,x in E:
    if not any(a<=r<b for a,b in OKR) or any(a<=r<b for a,b in BAD):continue
    if len(re.findall("[A-Za-z]",re.sub(r"%l?[a-z]","",s)))<2 or re.match(r"^(controls/|p.cpp|ThQ|0Bz|Pm~|F\d+$|H [A-Z]|  )",s) or "_" in s:continue
    if s in("Alcoholic","bestskill","ay","teleport","sp") and 0:continue
    if s in seen or r in cov:continue
    seen.add(s);out.append((r,s))
g=gloss()
n=(len(out)+1)//2
for i in(0,1):
    c=out[i*n:(i+1)*n]
    with open("_jp/text/chunks/x%02d.tsv"%(i+1),"w",encoding="utf8",newline="\n") as o:
        o.write("# 用語: "+" | ".join("%s=%s"%x for x in terms("\n".join(s for r,s in c),g))+"\n## ゲーム本体の画面の文字（exe の中で並んでいる順。近い行は同じ画面）\n")
        for r,s in c:o.write("x%06x\t-\t%s\n"%(r,esc(s)))
print(len(out))
