# セーブの中に自作コードの日本語が残っていないかを調べる（残っていれば英語版で化ける）
import sys,struct,re
sys.path.insert(0,"_jp/tools")
f=open("_jp/build/TQ_JP/font.bin","rb").read();n=struct.unpack_from("<I",f,4)[0]
L=[b for a,z in((0x80,0x81),(0x89,0x93),(0x95,0x9f),(0xaa,0xaa),(0xac,0xad),(0xaf,0xb4),(0xb7,0xba),(0xbc,0xfe)) for b in range(a,z+1)][:n]
T=[b for b in range(0xa1,0xff) if b not in(0xb5,0xb6)]
ch={(L[p],T[i]):struct.unpack_from("<H",f,16+p*192+i*2)[0] for p in range(n) for i in range(92)}
b=open(sys.argv[1],"rb").read()
for m in re.finditer(rb"[\x09\x0d\x20-\x7e\x80-\xff]{4,}\0",b):
    s=m.group()[:-1];i=0;o="";k=0
    while i<len(s):
        c=ch.get((s[i],s[i+1])) if i+1<len(s) else 0
        if c:o+=chr(c);k+=1;i+=2
        else:o+=chr(s[i]);i+=1
    if k>=2 and k*2>len(s)*.6:print(hex(m.start()),o[:80])
