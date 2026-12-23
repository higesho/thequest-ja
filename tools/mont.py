# mont.py 出力 名前... : 撮った絵を並べる（-w 幅、-c 列数）
import sys;from PIL import Image
a=sys.argv[1:];W,c=800,2
if "-w" in a:i=a.index("-w");W=int(a[i+1]);del a[i:i+2]
if "-c" in a:i=a.index("-c");c=int(a[i+1]);del a[i:i+2]
I=[Image.open(f"_jp/capture/{n}.png") for n in a[1:]];h=I[0].height*W//I[0].width
o=Image.new("RGB",(W*c,h*((len(I)+c-1)//c)))
for i,x in enumerate(I):o.paste(x.resize((W,h),Image.LANCZOS),(i%c*W,i//c*h))
o.save(f"_jp/capture/{a[0]}.png")
