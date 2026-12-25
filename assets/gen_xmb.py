import cairocffi as cairo, math
from PIL import Image, ImageDraw, ImageFont, ImageFilter
bg=Image.open('bg_prev.png').convert('RGB'); bg.save('../PIC1.PNG')
S=4; im=bg.crop((0,0,300,167)).resize((144*S,80*S),Image.LANCZOS)
d=ImageDraw.Draw(im); cx,cy,r=31*S,40*S,15*S
g=Image.new('L',im.size,0); ImageDraw.Draw(g).ellipse((cx-r*1.45,cy-r*1.45,cx+r*1.45,cy+r*1.45),outline=255,width=5); gl=g.filter(ImageFilter.GaussianBlur(9)).point(lambda v:min(255,v*3))
im.paste((255,235,215),mask=gl.point(lambda v:v//2)); im.paste((255,255,255),mask=g); d=ImageDraw.Draw(im); d.ellipse((cx-r,cy-r,cx+r,cy+r),fill='white')
pts=[]
for i in range(4):
    a=-math.pi/2+i*math.pi/2; b=a+math.pi/2; P=[(math.cos(a)*r*.72,math.sin(a)*r*.72),(math.cos(a)*r*.19,math.sin(a)*r*.19),(math.cos(b)*r*.19,math.sin(b)*r*.19),(math.cos(b)*r*.72,math.sin(b)*r*.72)]
    for k in range(20):
        t=k/20; w=((1-t)**3,3*t*(1-t)**2,3*t*t*(1-t),t**3); pts.append((cx+sum(w[j]*P[j][0] for j in range(4)),cy+sum(w[j]*P[j][1] for j in range(4))))
d.polygon(pts,fill=(52,46,52))
d.text((58*S,26*S),'Lintang',font=ImageFont.truetype('/tmp/f600.ttf',20*S),fill='white'); d.text((58*S,47*S),'Launcher',font=ImageFont.truetype('/tmp/f400.ttf',11*S),fill=(205,200,205))
im.resize((144,80),Image.LANCZOS).save('../ICON0.PNG')
