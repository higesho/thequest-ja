import struct,re,json
B=int(open("_jp/work/dump.base").read(),16);d=open("_jp/work/dump.bin","rb").read()
T=(0x1000,0x2b7676);R=(0x2b8000,0x332676);D=(0x333000,0x339c24)
# refs to strings: any dword in text/rdata/data pointing into rdata/data
refs={}
for a,b,k in ((T[0],T[1],1),(R[0],R[1],4),(D[0],D[1],4)):
    for i in range(a,b-4,k):
        v=struct.unpack_from("<I",d,i)[0]-B
        if R[0]<=v<D[1]:refs.setdefault(v,[]).append(i)
out=[]
for v in sorted(refs):
    e=d.find(b"\0",v,v+3000)
    if e<=v:continue
    s=d[v:e]
    if all(32<=c<127 or c in(9,10,13) for c in s) and len(s)>=1:
        out.append((hex(v),s.decode(),[hex(x) for x in refs[v]][:12]))
json.dump(out,open("_jp/work/exestr.json","w"),indent=0)
print(len(out))
for v,s,r in out:
    if len(s)>1:print(v,repr(s)[:110],r[:3])
