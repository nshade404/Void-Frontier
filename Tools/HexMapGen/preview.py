import json, os, numpy as np
from PIL import Image
import sys
ALL = "--all" in sys.argv
O=os.path.join(os.path.dirname(os.path.abspath(__file__)),"..","..","Saved","Import","HexMap")+os.sep; L=json.load(open(O+"layout.json"))
W,H=1920,1080; S=4096/W   # world units per px (ortho width 4096)
s=180; hexpx=int(2*s/S)
bg=Image.open(O+"T_Starfield.png").convert("RGBA")
# background plane covers 6600x3300 world units
bw,bh=int(6600/S),int(3300/S); bg=bg.resize((bw,bh)); 
img=Image.new("RGBA",(W,H),(0,0,0,255)); img.paste(bg,((W-bw)//2,(H-bh)//2))
mw=s*1.5*11; mh=np.sqrt(3)*s*6.5
for e in L:
    c,r=e["col"],e["row"]
    x=c*1.5*s - mw/2; y=r*np.sqrt(3)*s + (np.sqrt(3)*s/2 if c%2 else 0) - (mh-np.sqrt(3)*s)/2
    px,py=int(W/2+x/S-hexpx/2),int(H/2+y/S-hexpx/2)
    e["frame"]="T_HexFrame"
    if not e["revealed"] and not ALL: e["fog"]="T_HexUnknown"
    for k in ("nebula","frame","body","fog"):
        if k in e:
            t=Image.open(O+e[k]+".png").resize((hexpx,hexpx)); img.alpha_composite(t,(px,py))
img.convert("RGB").save(O+("preview_all.png" if ALL else "preview.png"))
