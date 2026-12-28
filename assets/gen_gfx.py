import numpy as np, cairocffi as cairo, math, struct
from fontTools.ttLib import TTFont
from PIL import Image, ImageFont, ImageDraw
D='../data/'
rng=np.random.default_rng(5)
# ---------- background: slate room, warm light top-left, cool pool of light on the floor ----------
W,H=480,272; S=1
yy,xx=np.mgrid[0:H,0:W].astype(np.float32); u=xx/W; v=yy/H
def mix(a,b,t): return a+(np.array(b,np.float32)-a)*t[...,None]
img=np.zeros((H,W,3),np.float32)+np.array([14,16,28],np.float32)
g=np.clip(1-u*0.95-0.1*(1-v),0,1)**1.25
img=mix(img,[66,63,69],g)
img=mix(img,[40,42,50],np.clip(v-.55,0,1)*.9*(1-.5*u))
dx,dy=(u+.0-.12),(v+.12)*.62
ang=np.arctan2(dx,dy+1e-3); r=np.hypot(dx,dy)
cone=np.exp(-((ang-.02)/.50)**2)*np.exp(-r*2.0)
img+=cone[...,None]*np.array([74,58,54])
hot=np.exp(-((u-.11)/.09)**2-((v+.03)/.16)**2); img+=hot[...,None]*np.array([80,62,56])
floor=np.exp(-((u-.18)/.26)**2-((v-.87)/.075)**2); img+=floor[...,None]*np.array([16,30,33])
vig=np.clip(1-.25*np.clip(v-.93,0,1)/.07,0,1); img*=vig[...,None]
img+=rng.random(img.shape)-.5+(rng.random(img.shape)-.5)
o=np.zeros((272,512,4),np.uint8); o[...,3]=255; o[:,:480,:3]=np.clip(img+.5,0,255); o[:,480:,:3]=o[:,479:480,:3]
o.tofile(D+'bg.raw'); Image.fromarray(o[:,:480,:3]).save('bg_prev.png')
# ---------- sprite sheet, 8-bit coverage ----------
N=256; sf=cairo.ImageSurface(cairo.FORMAT_A8,N,N); c=cairo.Context(sf)
sheet=np.zeros((N,N),np.float32); defs=[]
def soft(name,x,y,s,f):
    a=np.mgrid[0:s,0:s].astype(np.float32); d=np.hypot(a[0]-(s-1)/2,a[1]-(s-1)/2)/(s/2)
    sheet[y:y+s,x:x+s]=np.clip(f(d),0,1); defs.append((name,x,y,s,s))
soft('GLOW',0,0,64,lambda d:np.clip(1-d,0,1)**2)
soft('DOT',64,0,16,lambda d:np.clip(1-d,0,1)**.9*1.2)
soft('BOKEH',80,0,32,lambda d:np.clip((.92-d)*9,0,1)*(.62+.38*d**3))
soft('RINGGLOW',112,0,64,lambda d:np.exp(-((d-.66)/.13)**2)*.8*np.clip((1-d)*6,0,1))
def spr(name,x,y,w,h,fn):
    c.save(); c.rectangle(x,y,w,h); c.clip(); c.translate(x,y); c.set_source_rgba(1,1,1,1); c.set_line_cap(cairo.LINE_CAP_ROUND); c.set_line_join(cairo.LINE_JOIN_ROUND); fn(); c.restore(); defs.append((name,x,y,w,h))
def rr(x,y,w,h,r):
    c.new_sub_path(); c.arc(x+w-r,y+r,r,-math.pi/2,0); c.arc(x+w-r,y+h-r,r,0,math.pi/2); c.arc(x+r,y+h-r,r,math.pi/2,math.pi); c.arc(x+r,y+r,r,math.pi,1.5*math.pi); c.close_path()
def ring(s,lw):
    def f(): c.set_line_width(lw); c.arc(s/2,s/2,s/2-lw/2-.7,0,7); c.stroke()
    return f
def disc(s):
    def f(): c.arc(s/2,s/2,s/2-.7,0,7); c.fill()
    return f
spr('RING',0,64,48,48,ring(48,1.8)); spr('DISC',48,64,32,32,disc(32))
def star():  # own mark: disc with a four-pointed star cut out
    s=32; c.arc(16,16,15.3,0,7); c.fill(); c.set_operator(cairo.OPERATOR_CLEAR)
    c.move_to(16,4.5)
    for i in range(4):
        a=-math.pi/2+i*math.pi/2; b=a+math.pi/2; m=(a+b)/2; k=3.0
        c.curve_to(16+math.cos(a)*k,16+math.sin(a)*k,16+math.cos(b)*k,16+math.sin(b)*k,16+math.cos(b)*11.5,16+math.sin(b)*11.5)
    c.fill()
spr('MARK',80,64,32,32,star)
spr('RR6',112,64,16,16,lambda:(rr(0,0,16,16,6),c.fill()))
spr('RO6',128,64,16,16,lambda:(rr(.75,.75,14.5,14.5,5.4),c.set_line_width(1.5),c.stroke()))
spr('RR12',144,64,26,26,lambda:(rr(0,0,26,26,12),c.fill()))
spr('RO12',172,64,26,26,lambda:(rr(.75,.75,24.5,24.5,11.4),c.set_line_width(1.5),c.stroke()))
I=20
def lw(x): c.set_line_width(x)
def gear():
    c.translate(10,10)
    for i in range(8):
        c.save(); c.rotate(i*math.pi/4); rr(-1.7,-8.4,3.4,4.5,.8); c.fill(); c.restore()
    c.arc(0,0,6,0,7); c.fill(); c.set_operator(cairo.OPERATOR_CLEAR); c.arc(0,0,2.5,0,7); c.fill()
def discic():
    lw(1.6); c.arc(10,10,7.4,0,7); c.stroke(); c.arc(10,10,2.2,0,7); c.stroke(); lw(1.2); c.arc(10,10,4.9,-1.3,-.3); c.stroke()
def chip():
    lw(1.6); c.move_to(5.5,2.8); c.line_to(12,2.8); c.line_to(15,6); c.line_to(15,17.2); c.line_to(5.5,17.2); c.close_path(); c.stroke()
    lw(1.4)
    for x in (8,10,12): c.move_to(x,6); c.line_to(x,8.6); c.stroke()
def grid():
    for j in range(3):
        for i in range(3): rr(3+i*5,3+j*5,3.8,3.8,.9); c.fill()
def code():
    lw(1.8); c.move_to(7,5.5); c.line_to(2.8,10); c.line_to(7,14.5); c.stroke(); c.move_to(13,5.5); c.line_to(17.2,10); c.line_to(13,14.5); c.stroke(); c.move_to(11.2,4); c.line_to(8.8,16); c.stroke()
def spk():
    c.move_to(3,7.6); c.line_to(6,7.6); c.line_to(10,4); c.line_to(10,16); c.line_to(6,12.4); c.line_to(3,12.4); c.close_path(); c.fill(); lw(1.5); c.arc(10.5,10,3.2,-.9,.9); c.stroke(); c.arc(10.5,10,6.2,-.9,.9); c.stroke()
def note():
    lw(1.6); c.move_to(7.5,14.5); c.line_to(7.5,5); c.line_to(15.5,3.4); c.line_to(15.5,12.8); c.stroke(); c.arc(5.6,14.6,2.1,0,7); c.fill(); c.arc(13.6,13,2.1,0,7); c.fill()
def sort_():
    lw(1.7)
    for y,w in((5,13),(10,9),(15,5)): c.move_to(3.5,y); c.line_to(3.5+w,y); c.stroke()
def bolt():
    c.move_to(11.5,2); c.line_to(5,11); c.line_to(9.4,11); c.line_to(8.2,18); c.line_to(15,8.6); c.line_to(10.6,8.6); c.close_path(); c.fill()
def power():
    lw(1.8); c.arc(10,10.6,6.4,-math.pi/2+.62,-math.pi/2-.62+2*math.pi); c.stroke(); c.move_to(10,2.8); c.line_to(10,9.4); c.stroke()
def info():
    lw(1.6); c.arc(10,10,7.4,0,7); c.stroke(); c.arc(10,6.5,1.1,0,7); c.fill(); lw(1.8); c.move_to(10,9.6); c.line_to(10,14); c.stroke()
def clock():
    lw(1.6); c.arc(10,10,7.4,0,7); c.stroke(); c.move_to(10,5.6); c.line_to(10,10); c.line_to(13,12); c.stroke()
def play(): c.move_to(6,4); c.line_to(16,10); c.line_to(6,16); c.close_path(); c.fill_preserve(); lw(1); c.stroke()
def pad():
    lw(1.6); rr(2,5,16,10,5); c.stroke(); c.move_to(7,8); c.line_to(7,12); c.move_to(5,10); c.line_to(9,10); c.stroke(); c.arc(13.2,10,1.3,0,7); c.fill()
def globe():
    lw(1.5); c.arc(10,10,7.4,0,7); c.stroke(); c.move_to(2.8,10); c.line_to(17.2,10); c.stroke(); c.save(); c.translate(10,10); c.scale(.46,1); c.arc(0,0,7.4,0,7); c.restore(); c.stroke()
for i,(n,f) in enumerate([('I_GEAR',gear),('I_DISC',discic),('I_CHIP',chip),('I_GRID',grid),('I_CODE',code),('I_SPK',spk),('I_NOTE',note),('I_SORT',sort_),('I_BOLT',bolt),('I_POWER',power),('I_INFO',info),('I_CLOCK',clock),('I_PLAY',play),('I_PAD',pad),('I_GLOBE',globe)]):
    spr(n,(i%12)*21,116+(i//12)*21,I,I,f)
def btn(k):
    def f():
        lw(1.1); c.arc(7,7,6.1,0,7); c.stroke(); lw(1.3)
        if k=='x': c.move_to(4.8,4.8); c.line_to(9.2,9.2); c.move_to(9.2,4.8); c.line_to(4.8,9.2); c.stroke()
        if k=='o': c.arc(7,7,2.6,0,7); c.stroke()
        if k=='t': c.move_to(7,3.7); c.line_to(9.9,8.9); c.line_to(4.1,8.9); c.close_path(); c.stroke()
        if k=='s': c.rectangle(4.8,4.8,4.4,4.4); c.stroke()
    return f
for i,k in enumerate('xots'): spr('B_'+k.upper(),66+i*16,137,14,14,btn(k))
def bat(): lw(1.2); rr(.8,1.8,16,8.4,2.2); c.stroke(); rr(17.6,4,1.8,4,.8); c.fill()
spr('BATT',134,137,20,12,bat)
# media icons
def photo_(k):
    def f():
        c.scale(k,k); lw(1.6); rr(2.4,3.6,15.2,12.8,2.8); c.stroke(); c.arc(7,8,1.5,0,7); c.fill(); c.move_to(3.4,14.6); c.line_to(8.2,10.6); c.line_to(10.6,12.6); c.line_to(13.4,9.4); c.line_to(16.6,12.8); c.stroke()
    return f
def note_(k):
    def f(): c.scale(k,k); note()
    return f
def pause():
    rr(5,4,3.6,12,1.1); c.fill(); rr(11.4,4,3.6,12,1.1); c.fill()
def skip(d):
    def f():
        if d<0: c.translate(20,0); c.scale(-1,1)
        c.move_to(4.5,4.8); c.line_to(12.4,10); c.line_to(4.5,15.2); c.close_path(); c.fill_preserve(); lw(1); c.stroke(); rr(13.6,4.4,2.2,11.2,.9); c.fill()
    return f
def search():
    lw(1.8); c.arc(8.6,8.6,5.4,0,7); c.stroke(); c.move_to(12.8,12.8); c.line_to(17,17); c.stroke()
def film():
    lw(1.6); c.move_to(4.2,4); c.line_to(15.8,4); c.curve_to(17,4,17.6,4.6,17.6,5.8); c.line_to(17.6,14.2); c.curve_to(17.6,15.4,17,16,15.8,16); c.line_to(4.2,16); c.curve_to(3,16,2.4,15.4,2.4,14.2); c.line_to(2.4,5.8); c.curve_to(2.4,4.6,3,4,4.2,4); c.close_path(); c.stroke(); c.move_to(8.3,7.2); c.line_to(13,10); c.line_to(8.3,12.8); c.close_path(); c.fill()
def head(x,y): c.move_to(x-2.6,y-2.6); c.line_to(x,y); c.line_to(x-2.6,y+2.6); c.stroke()
def shuf():
    lw(1.6); c.move_to(3,6); c.line_to(6,6); c.line_to(13,14); c.line_to(17,14); c.stroke(); c.move_to(3,14); c.line_to(6,14); c.line_to(8,11.7); c.stroke(); c.move_to(11,8.3); c.line_to(13,6); c.line_to(17,6); c.stroke(); head(17,6); head(17,14)
def rep():
    lw(1.6); c.move_to(4,9.5); c.line_to(4,8.5); c.curve_to(4,6.8,5,6,6.6,6); c.line_to(16,6); c.stroke(); head(16.4,6); c.move_to(16,10.5); c.line_to(16,11.5); c.curve_to(16,13.2,15,14,13.4,14); c.line_to(4,14); c.stroke(); c.save(); c.translate(20,0); c.scale(-1,1); head(16.4,14); c.restore()
spr('BIG_PHOTO',84,164,44,44,photo_(2.2)); spr('BIG_NOTE',132,164,44,44,note_(2.2)); spr('BIG_GLOBE',180,164,44,44,lambda:(c.scale(2.2,2.2),globe())); spr('BIG_FILM',184,8,44,44,lambda:(c.scale(2.2,2.2),film())); spr('I_FILM',108,234,I,I,film)
for i,(n,f) in enumerate([('I_PHOTO',photo_(1)),('I_PAUSE',pause),('I_PREV',skip(-1)),('I_NEXT',skip(1)),('I_SHUF',shuf),('I_REP',rep),('I_SEARCH',search)]): spr(n,84+i*21,212,I,I,f)
# a light beam: bright at the apex, feathered edges
bw,bh=64,96; a=np.mgrid[0:bh,0:bw].astype(np.float32); ex=np.abs(a[1]-(bw-1)/2)/(bw/2)
sheet[160:160+bh,0:bw]=np.clip(1-ex,0,1)**1.6*(1-a[0]/bh)**1.35; defs.append(('BEAM',0,160,bw,bh))
sheet[160:164,72:76]=1; defs.append(('WHITE',73,161,2,2))
sf.flush(); buf=np.frombuffer(sf.get_data(),np.uint8).reshape(N,sf.get_stride())[:,:N].astype(np.float32)/255
sheet=np.maximum(sheet,buf); (sheet*255+.5).astype(np.uint8).tofile(D+'spr.raw'); Image.fromarray((sheet*255).astype(np.uint8)).resize((768,768),0).save('spr_prev.png')
# ---------- fonts ----------
chars=[ch for ch in range(32,127)]+[ch for ch in range(0xA0,0x100)]+[0x11E,0x11F,0x130,0x131,0x152,0x153,0x15E,0x15F,0x160,0x161,0x178,0x17D,0x17E,0x2013,0x2014,0x2018,0x2019,0x201C,0x201D,0x2022,0x2026,0x2122]
fonts=[('F_S',500,11),('F_M',400,13),('F_B',600,13),('F_L',400,22)]
A=Image.new('L',(512,512)); x=y=0; rowh=0; hdr=[]; out=bytearray()
def load(pkg,sub,w,px):
    t=TTFont(f'{pkg}/files/{sub}-{w}-normal.woff'); t.flavor=None; p=f'/tmp/{sub}-{w}.ttf'; t.save(p); return t.getBestCmap(),ImageFont.truetype(p,px)
for n,w,px in fonts:
    lat,ext=load('package','figtree-latin',w,px),load('package','figtree-latin-ext',w,px); asc,desc=lat[1].getmetrics()
    x=0; y+=rowh; rowh=asc+desc+2; gl=[]
    for ch in chars:
        cm,f=lat if ch in lat[0] else ext
        s=chr(ch) if ch in cm else ' '
        if s==' ' and ch not in(32,0xA0): print('missing',hex(ch))
        adv=f.getlength(s); bb=f.getbbox(s); gw=max(0,bb[2]-bb[0])
        if x+gw+2>512: x=0; y+=rowh
        if gw: ImageDraw.Draw(A).text((x-bb[0],y),s,font=f,fill=255)
        gl.append(f'{{{x},{y},{gw},{int(bb[0])},{round(adv*16)}}}'); x+=gw+2
    hdr.append((n,asc,desc,gl))
# Japanese: kana plus every character the interface text uses. Page 0 holds the small sizes, page 1 the title size.
txt=open('../src/lang.h',encoding='utf8').read()
jset=sorted({ord(ch) for ch in txt if ord(ch)>0x2E80}|set(range(0x3041,0x3094))|set(range(0x30A1,0x30FB))|{0x3001,0x3002,0x300C,0x300D,0x30FB,0x30FC,0x301C,0xFF01,0xFF1F})
jh=[]; pages=[Image.new('L',(512,512)),Image.new('L',(512,512))]; pos=[0,0]
for i,(n,w,px,pg) in enumerate([('F_S',500,11,0),('F_M',400,13,0),('F_B',700,13,0),('F_L',400,21,1)]):
    cm,f=load('jp/package','noto-sans-jp-japanese',w,px); H=px+5; base=px+1; x=0; y2=pos[pg]; gl=[]; d=ImageDraw.Draw(pages[pg])
    for ch in jset:
        assert ch in cm,hex(ch); s=chr(ch); bb=f.getbbox(s,anchor='ls'); gw=bb[2]-bb[0]
        if x+gw+2>512: x=0; y2+=H+1
        d.text((x-bb[0],y2+base),s,font=f,fill=255,anchor='ls'); assert bb[1]>=-base and bb[3]<=H-base+1,(s,bb,px)
        gl.append(f'{{{x},{y2},{gw},{int(bb[0])},{round(f.getlength(s)*16)}}}'); x+=gw+2
    pos[pg]=y2+H+1; jh.append((base,H,gl))
print('japanese glyphs',len(jset),'pages',pos)
JTH=[256 if p<=256 else 512 for p in pos]; assert max(pos)<=512
for i in(0,1): a=np.asarray(pages[i])[:JTH[i]].astype(np.float32)/255; ((a**.85)*255+.5).astype(np.uint8).tofile(D+f'jp{i}.raw'); pages[i].save(f'jp{i}_prev.png')
print('font atlas used',y+rowh); fh=256 if y+rowh<=256 else 512
arr=np.asarray(A)[:fh].astype(np.float32)/255; ((arr**.85)*255+.5).astype(np.uint8).tofile(D+'font.raw'); A.save('font_prev.png')
with open('../src/gfx_data.h','w') as h:
    h.write('// generated by assets/gen_gfx.py\n#pragma once\ntypedef struct{short x,y,w,ox,adv;}Glyph;\ntypedef struct{short asc,h;Glyph g[%d];}Font;\n#define FONT_TH %d\nenum{%s};\n'%(len(chars),fh,','.join(n for n,*_ in fonts)))
    h.write('static const unsigned short CHARS[%d]={%s};\n#define NCHARS %d\n'%(len(chars),','.join(map(str,chars)),len(chars)))
    h.write('static const Font FONTS[]={'+',\n'.join('{%d,%d,{%s}}'%(a,a+d,','.join(g)) for _,a,d,g in hdr)+'};\n')
    h.write('#define NJP %d\n#define JP_TH0 %d\n#define JP_TH1 %d\nstatic const unsigned short JPCH[NJP]={%s};\n'%(len(jset),*JTH,','.join(map(str,jset))))
    h.write('typedef struct{short asc,h;Glyph g[NJP];}JFont;\nstatic const JFont JFONTS[]={'+',\n'.join('{%d,%d,{%s}}'%(a,H,','.join(g)) for a,H,g in jh)+'};\n')
    h.write('typedef struct{short x,y,w,h;}Spr;\n'+''.join('static const Spr %s={%d,%d,%d,%d};\n'%d for d in defs))
