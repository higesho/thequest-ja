"""試験: run.py start | cmd "命令;命令" [絵の名前を PNG に] | stop | clean
   Steam 経由で起動し、DLL が見えないデスクトップに窓を作る"""
import sys,os,time,subprocess,shutil,glob
R=os.path.abspath(os.path.join(os.path.dirname(__file__),"..",".."));os.chdir(R);T="TQ_JP"
def ps():return "TheQuest.exe" in subprocess.run(["tasklist","/FI","IMAGENAME eq TheQuest.exe"],capture_output=True,text=True,errors="replace").stdout
def cmd(s,to=90):
    d=T+"/cmd.done"
    if os.path.exists(d):os.remove(d)
    open(T+"/cmd.tmp","w").write("\n".join(x.strip() for x in s.split(";"))+"\n");os.replace(T+"/cmd.tmp",T+"/cmd.txt")
    t=time.time()
    while not os.path.exists(d):
        time.sleep(.05)
        if time.time()-t>to or not ps():print("応答なし" if ps() else "終了した");sys.exit(1)
    from PIL import Image
    for x in s.split(";"):
        a=x.split()
        if a and a[0]=="shot":
            b=f"{T}/capture/{a[1]}.bmp"
            if os.path.exists(b):os.makedirs("_jp/capture",exist_ok=True);Image.open(b).convert("RGB").save(f"_jp/capture/{a[1]}.png");os.remove(b)
    return True
def start():
    assert not ps()
    os.makedirs(T,exist_ok=True);shutil.copy("_jp/build/test/winmm.dll","winmm.dll")
    for f in glob.glob("_jp/build/TQ_JP/*"):shutil.copy(f,T)
    for f in("drawn.txt","miss.txt","over.txt","brk.txt","tqjp.log","cmd.txt"):
        if os.path.exists(T+"/"+f):os.remove(T+"/"+f)
    os.startfile("steam://run/428880");t=time.time()
    while time.time()-t<60:
        time.sleep(.5)
        if os.path.exists(T+"/tqjp.log") and "CreateDevice ->" in open(T+"/tqjp.log",encoding="utf8",errors="replace").read():break
    print("start %.0fs"%(time.time()-t),ps());print(open(T+"/tqjp.log",encoding="utf8",errors="replace").read()[-2500:])
def stop():
    subprocess.run(["taskkill","/F","/IM","TheQuest.exe"],capture_output=True)
    for i in range(40):
        if not ps():break
        time.sleep(.2)
def clean():
    stop();time.sleep(1)
    if os.path.exists("winmm.dll"):os.remove("winmm.dll")
    shutil.rmtree(T,ignore_errors=True)
if __name__=="__main__":
    a=sys.argv[1:]
    {"start":start,"stop":stop,"clean":clean}.get(a[0],lambda:cmd(a[1]))()
