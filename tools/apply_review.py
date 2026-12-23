# 対訳チェックの直しを text/fixes.tsv に取り込む（同じ英文・同じ旧訳の行にも当てる）。手直しは text/manual.tsv（鍵<TAB>訳）が優先
import sys,os,glob,collections
sys.stdout.reconfigure(encoding='utf-8');sys.path.insert(0,'tools')
import check_review as c
rej=set()
if os.path.exists('text/review/reject.txt'): rej={tuple(l.split()[0].split('.')) for l in open('text/review/reject.txt',encoding='utf-8') if l.strip()}
new,log,bad=c.run(sorted(os.path.basename(f)[:-4] for f in glob.glob('text/review/out/r*.tsv')),rej)
by=collections.defaultdict(list)
for k,(e,j) in c.JA.items(): by[(e,j)].append(k)
out={}
for k,j in new.items():
    for q in by[c.JA[k]]: out.setdefault(q,j)
out.update(new)
if os.path.exists('text/manual.tsv'):
    for l in open('text/manual.tsv',encoding='utf-8'):
        if l.strip(): k,j=l.rstrip('\n').split('\t');out[k]=j
open('text/fixes.tsv','w',encoding='utf-8',newline='\n').write(''.join('%s\t%s\n'%x for x in sorted(out.items())))
print('直し %d 件 → %d 行、問題 %d'%(len(log),len(out),bad))
