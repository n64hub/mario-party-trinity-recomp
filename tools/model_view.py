"""Looks at the models (FORM files) in Mario Party 1, 2 and 3 (US), read from your own ROMs. Needs numpy and Pillow.

  python3 tools/model_view.py info GAME DIR FILE             its meshes, textures, materials and colours
  python3 tools/model_view.py sheet OUT.png GAME:DIR:FILE ... the models at rest from the front, five a row

GAME is mp1, mp2 or mp3; the ROMs are roms/marioparty.us.z64, marioparty2.us.z64 and marioparty3.us.z64. What it draws
is made from the ROMs: keep it out of git.
"""
import sys, struct, math, os
HERE=os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import mainfs, numpy as np
from PIL import Image, ImageDraw
R=os.path.join(HERE,'..','roms','')
N={'mp1':'marioparty.us.z64','mp2':'marioparty2.us.z64','mp3':'marioparty3.us.z64'}
_fs={}
def get(g,d,f):
    if g not in _fs: _fs[g]=mainfs.FS(open(R+N[g],'rb').read(),mainfs.BASES[g])
    return _fs[g].get(d,f)
u16=lambda b,o:struct.unpack_from('>H',b,o)[0]
s16=lambda b,o:struct.unpack_from('>h',b,o)[0]
u32=lambda b,o:struct.unpack_from('>I',b,o)[0]
f32=lambda b,o:struct.unpack_from('>f',b,o)[0]
class Model:
    def __init__(s,b):
        assert b[:4]==b'FORM',b[:4]
        s.ch=[];at=12
        while at+8<=len(b):
            n=u32(b,at+4); s.ch.append((b[at:at+4].decode('latin1'),b[at+8:at+8+n])); at+=8+n+(n&1)
        c=lambda t:next((d for k,d in s.ch if k==t),None)
        st=c('STRG'); n=u16(st,0); p=2+n; s.names=[]
        for i in range(n): s.names.append(st[p:p+st[2+i]].decode('latin1')); p+=st[2+i]
        v=c('VTX1'); s.scale=f32(v,4); s.vtx=[(s16(v,8+9*i),s16(v,10+9*i),s16(v,12+9*i)) for i in range(u16(v,0))]
        s.nrm=[struct.unpack_from('3b',v,14+9*i) for i in range(u16(v,0))]
        co=c('COL1'); s.col=[tuple(co[2+4*i:6+4*i]) for i in range(u16(co,0))] if co else []
        m=c('MAT1'); s.mat=[m[2+12*i:14+12*i] for i in range(u16(m,0))] if m else []
        a=c('ATR1'); s.atr=[a[2+13*i:15+13*i] for i in range(u16(a,0))] if a else []
        s.pal={}; s.tex={}; s.texo=[]
        for k,d in s.ch:
            if k=='PAL1': s.pal[u16(d,0)]=[tuple(d[4+4*i:8+4*i]) for i in range(u16(d,2))]
        for k,d in s.ch:
            if k=='BMP1':
                w,h=u16(d,5),u16(d,7); nb=u32(d,13); bits=nb*8//(w*h); px=d[17:]
                img=np.zeros((h,w,4),np.uint8); fmt=d[3]
                if fmt==0x28:
                    pal=s.pal.get(u16(d,9),[(255,0,255,255)]*256)
                    for i in range(w*h):
                        q=px[i] if bits==8 else (px[i//2]>>(0 if i%2 else 4))&15
                        img[i//w,i%w]=pal[q] if q<len(pal) else (255,0,255,255)
                else: img[:]=(255,0,255,255)
                s.tex[u16(d,0)]=img; s.texo.append((u16(d,0),fmt,bits,w,h,u16(d,9),len(s.pal.get(u16(d,9),[]))))
        f=c('FAC1'); s.fac=[]; at=7
        for i in range(u16(f,0)):
            n={0x16:3,0x35:4}[f[at+1]]; cs=[(u16(f,at+2+12*k),u16(f,at+4+12*k),f32(f,at+6+12*k),f32(f,at+10+12*k)) for k in range(n)]
            at+=2+12*n; s.fac.append((cs,u16(f,at),s16(f,at+2))); at+=4
        o=c('OBJ1'); s.obj=[]; p=5
        for i in range(u16(o,0)):
            b0=p+2; k=o[p+1]; e={'name':u16(o,b0),'kind':k,'kids':[],'t':None}
            if k==0x3D:
                nk=u16(o,b0+2); e['kids']=[u16(o,b0+4+2*j) for j in range(nk)]; e['t']=struct.unpack_from('>9f',o,b0+4+2*nk)
            elif k==0x3A:
                e['f']=(u16(o,b0+3),u16(o,b0+5)); e['t']=struct.unpack_from('>9f',o,b0+7)
            s.obj.append(e); p+=2+o[p]
    def rot(s,t):
        x,y,z=[math.radians(a) for a in t[3:6]]
        cx,sx,cy,sy,cz,sz=math.cos(x),math.sin(x),math.cos(y),math.sin(y),math.cos(z),math.sin(z)
        X=np.array([[1,0,0],[0,cx,-sx],[0,sx,cx]]);Y=np.array([[cy,0,sy],[0,1,0],[-sy,0,cy]]);Z=np.array([[cz,-sz,0],[sz,cz,0],[0,0,1]])
        return Z@Y@X
    def world(s):
        by={o['name']:o for o in s.obj}; kids={k for o in s.obj for k in o['kids']}; out=[]
        def go(o,M,T):
            t=o['t']
            if t is None: return
            M2=M@s.rot(t)@np.diag(t[6:9]); T2=M@np.array(t[:3])+T
            if o['kind']==0x3A: out.append((o,M2,T2))
            for k in o['kids']:
                if k in by: go(by[k],M2,T2)
        for o in s.obj:
            if o['name'] not in kids: go(o,np.eye(3),np.zeros(3))
        return out
    def info(s):
        print('chunks',[(k,len(d)) for k,d in s.ch if k not in('BMP1','PAL1')])
        used={}
        for o in s.obj:
            if o['kind']==0x3A:
                a,n=o['f']; at={}
                for f in s.fac[a:a+n]: at[f[2] if f[2]>=0 else 'm%d'%f[1]]=at.get(f[2] if f[2]>=0 else 'm%d'%f[1],0)+1
                print('  mesh %-34s faces %4d+%-4d'%(s.names[o['name']],a,n),at)
        for i,a in enumerate(s.atr): print('  atr',i,s.names[u16(a,10)] if u16(a,10)<len(s.names) else u16(a,10))
        for t in s.texo: print('  tex',s.names[t[0]],'fmt %x bits %d %dx%d pal %s n %d'%(t[1],t[2],t[3],t[4],s.names[t[5]],t[6]))
        print('  mats',[ (u16(m,0),u16(m,2),u16(m,4)) for m in s.mat]); print('  cols',list(enumerate(s.col)))
def render(m,size=300,yaw=0,only=None,box=None):
    S=2; W=size*S; tris=[]; ry=math.radians(yaw); Y=np.array([[math.cos(ry),0,math.sin(ry)],[0,1,0],[-math.sin(ry),0,math.cos(ry)]])
    for o,M,T in m.world():
        if only and not any(x in m.names[o['name']] for x in only): continue
        a,n=o['f']
        for cs,mat,at in m.fac[a:a+n]:
            P=[Y@(M@(np.array(m.vtx[c[0]])*m.scale)+T) for c in cs]
            tex=m.tex.get(u16(m.atr[at],10)) if 0<=at<len(m.atr) else None
            for q in ([0,1,2],[0,2,3])[:len(cs)-2]: tris.append(([P[i] for i in q],[cs[i][2:] for i in q],tex,[cs[i][1] for i in q],mat))
    pts=np.array([p for t in tris for p in t[0]])
    lo,hi=pts.min(0),pts.max(0)
    if box: lo,hi=box
    c=(lo+hi)/2; k=W*0.94/max((hi-lo)[0],(hi-lo)[1])
    im=np.full((W,W,3),(96,110,130),np.uint8); zb=np.full((W,W),-1e9)
    for P,UV,tex,ci,mat in tris:
        p=[((v[0]-c[0])*k+W/2,W/2-(v[1]-c[1])*k,v[2]) for v in P]
        area=(p[1][0]-p[0][0])*(p[2][1]-p[0][1])-(p[2][0]-p[0][0])*(p[1][1]-p[0][1])
        if abs(area)<1e-6: continue
        x0=max(0,int(min(q[0] for q in p)));x1=min(W-1,int(max(q[0] for q in p))+1);y0=max(0,int(min(q[1] for q in p)));y1=min(W-1,int(max(q[1] for q in p))+1)
        if x1<x0 or y1<y0: continue
        xs,ys=np.meshgrid(np.arange(x0,x1+1)+.5,np.arange(y0,y1+1)+.5)
        w1=((xs-p[0][0])*(p[2][1]-p[0][1])-(p[2][0]-p[0][0])*(ys-p[0][1]))/area
        w2=((p[1][0]-p[0][0])*(ys-p[0][1])-(xs-p[0][0])*(p[1][1]-p[0][1]))/area
        w0=1-w1-w2; z=w0*p[0][2]+w1*p[1][2]+w2*p[2][2]
        sub=zb[y0:y1+1,x0:x1+1]; ok=(w0>=-1e-4)&(w1>=-1e-4)&(w2>=-1e-4)&(z>sub)
        if not ok.any(): continue
        nn=np.cross(P[1]-P[0],P[2]-P[0]); l=np.linalg.norm(nn); sh=.65+.35*abs(nn[2]/l) if l else 1
        if tex is not None:
            h,w=tex.shape[:2]; u=w0*UV[0][0]+w1*UV[1][0]+w2*UV[2][0]; v=w0*UV[0][1]+w1*UV[1][1]+w2*UV[2][1]
            tx=np.floor(u*w).astype(int)%w; ty=np.floor(v*h).astype(int)%h; c4=tex[ty,tx]; ok&=c4[...,3]>100; rgb=c4[...,:3]
        else:
            q=m.col[u16(m.mat[mat],0)] if mat<len(m.mat) and u16(m.mat[mat],0)<len(m.col) else (255,0,255,255)
            rgb=np.broadcast_to(np.array(q[:3]),xs.shape+(3,))
        sub[ok]=z[ok]; im[y0:y1+1,x0:x1+1][ok]=(rgb[ok]*sh).astype(np.uint8)
    return Image.fromarray(im).resize((size,size),Image.LANCZOS)
def sheet(out,models,labels,size=300,cols=None,yaws=(0,),**kw):
    cells=[(m,l,y) for m,l in zip(models,labels) for y in yaws]; cols=cols or len(cells); rows=-(-len(cells)//cols)
    im=Image.new('RGB',(cols*size,rows*(size+16)),(20,20,20)); d=ImageDraw.Draw(im)
    for i,(m,l,y) in enumerate(cells):
        x,yy=i%cols*size,i//cols*(size+16); im.paste(render(m,size,y,**kw),(x,yy+16)); d.text((x+4,yy+2),l+' %d'%y,fill=(255,255,255))
    im.save(out); print(out,im.size)
if __name__=='__main__':
    if sys.argv[1]=='info': Model(get(sys.argv[2],int(sys.argv[3],0),int(sys.argv[4],0))).info()
    else:
        sp=[a.split(':') for a in sys.argv[3:]]; sheet(sys.argv[2],[Model(get(g,int(d,0),int(f,0))) for g,d,f in sp],[':'.join(a) for a in sp],cols=5)
