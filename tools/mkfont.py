# 使う字を 92 字ずつの TTF（頁）に分けて font.bin を作る。1 頁目から順によく使う字
import struct,io,os
from fontTools.ttLib import TTFont,newTable
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.pens.transformPen import TransformPen
from fontTools.pens.recordingPen import DecomposingRecordingPen
SRC=os.environ.get("TQ_FONT","_jp/font/BIZUDMincho-Regular.ttf")
RATIO=float(os.environ.get("TQ_RATIO","0.80"))      # 全角の em ÷ 英語フォントの em
DY=float(os.environ.get("TQ_DY","0.0"))
SLOTS=[c for c in range(0x21,0x7f) if chr(c) not in "Wx"]
EN_W,EN_ASC=650,833                                  # quest.ttf（upem 1000）の W（28 px 相当） の枠と ascent
def make(chars,out):
    f=TTFont(SRC,lazy=True);cm=f.getBestCmap();gs=f.getGlyphSet();up=f["head"].unitsPerEm
    lost=[c for c in chars if ord(c) not in cm]
    if lost:print("フォントにない字",lost)
    chars=[c for c in chars if ord(c) in cm];H=EN_W/1000/RATIO*up;P=[]
    for i in range(0,len(chars),92):
        pg=chars[i:i+92];G={".notdef":TTGlyphPen(None).glyph(),"space":TTGlyphPen(None).glyph()};M={".notdef":(up,0),"space":(up//4,0)};cmap={32:"space"};o=[".notdef","space"]
        for nm,h in(("W",H),("x",H*.65)):
            p=TTGlyphPen(None);p.moveTo((0,0));p.lineTo((0,round(h)));p.lineTo((up//2,round(h)));p.lineTo((up//2,0));p.closePath();G[nm]=p.glyph();M[nm]=(up//2,0);cmap[ord(nm)]=nm;o.append(nm)
        for c,s in zip(pg,SLOTS):
            n="g%02x"%s;p=TTGlyphPen(None);r=DecomposingRecordingPen(gs);gs[cm[ord(c)]].draw(r);w=gs[cm[ord(c)]].width
            r.replay(TransformPen(p,(1,0,0,1,(up-w)/2,DY*up)));g=p.glyph(dropImpliedOnCurves=False);G[n]=g;M[n]=(up,0);cmap[s]=n;o.append(n)
        fb=FontBuilder(up,isTTF=True);fb.setupGlyphOrder(o);fb.setupCharacterMap(cmap);fb.setupGlyf(G)
        for n in o:M[n]=(M[n][0],getattr(fb.font["glyf"][n],"xMin",0) or 0)
        fb.setupHorizontalMetrics(M);a=round(EN_ASC/1000/RATIO*up)
        fb.setupHorizontalHeader(ascent=a,descent=-round(.336/RATIO*up));fb.setupNameTable({"familyName":"TQJP","styleName":"p%d"%(i//92)});fb.setupOS2(sTypoAscender=a,usWinAscent=a,usWinDescent=round(.336/RATIO*up));fb.setupPost(keepGlyphNames=False)
        b=io.BytesIO();fb.save(b);P.append((pg,b.getvalue()))
    n=len(P);off=16+n*(92*2+8);hd=b"";bd=b""
    for pg,b in P:
        hd+=struct.pack("<92H",*([ord(c) for c in pg]+[0]*(92-len(pg))))+struct.pack("<II",off+len(bd),len(b));bd+=b+b"\0"*(-len(b)%4)
    open(out,"wb").write(struct.pack("<4sIII",b"TQJF",n,round(RATIO*1000),0)+hd+bd);return n
