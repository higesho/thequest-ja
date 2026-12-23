import struct
class PDB:
    def __init__(s,p):
        s.d=d=open(p,"rb").read();n=struct.unpack(">H",d[76:78])[0]
        o=[struct.unpack(">IHH",d[78+8*i:86+8*i]) for i in range(n)]
        s.hdr=d[:78+8*n];s.rec=[]
        for i in range(n):
            e=o[i+1][0] if i+1<n else len(d)
            s.rec.append((o[i][2],d[o[i][0]:e],o[i][1]))
        s.first=o[0][0]
