# Draws the app icon: a small voxel world with a kindled Spire. Needs cairocffi and Pillow.
import cairocffi as C, math, random, sys
from PIL import Image
S=1024; surf=C.ImageSurface(C.FORMAT_ARGB32,S,S); c=C.Context(surf)
def rr(x,y,w,h,r):
    c.new_sub_path(); c.arc(x+w-r,y+r,r,-math.pi/2,0); c.arc(x+w-r,y+h-r,r,0,math.pi/2); c.arc(x+r,y+h-r,r,math.pi/2,math.pi); c.arc(x+r,y+r,r,math.pi,1.5*math.pi); c.close_path()
rr(100,100,824,824,186); c.clip()
g=C.LinearGradient(0,100,0,924); g.add_color_stop_rgb(0,.055,.05,.15); g.add_color_stop_rgb(.55,.17,.11,.30); g.add_color_stop_rgb(1,.62,.27,.26); c.set_source(g); c.paint()
random.seed(4)
for i in range(110):
    x,y=random.uniform(110,914),random.uniform(110,620); r=random.choice([1.2,1.6,2.4,3.2]); c.arc(x,y,r,0,7); c.set_source_rgba(1,.95,.85,random.uniform(.3,.95)); c.fill()
g=C.RadialGradient(512,350,0,512,350,430); g.add_color_stop_rgba(0,1,.78,.40,.80); g.add_color_stop_rgba(.35,1,.6,.25,.28); g.add_color_stop_rgba(1,1,.5,.2,0); c.set_source(g); c.paint()
U=58
def cube(x,y,z,top,l,r):
    X=512+(x-z)*U*.866; Y=700+(x+z)*U*.5-y*U
    def poly(p,col):
        c.move_to(*p[0]); [c.line_to(*q) for q in p[1:]]; c.close_path(); c.set_source_rgb(*col); c.fill_preserve(); c.set_line_width(1.2); c.stroke()
    a=U*.866; b=U*.5
    poly([(X,Y-U),(X+a,Y-U+b),(X,Y-U+2*b),(X-a,Y-U+b)],top); poly([(X-a,Y-U+b),(X,Y-U+2*b),(X,Y+2*b),(X-a,Y+b)],l); poly([(X+a,Y-U+b),(X,Y-U+2*b),(X,Y+2*b),(X+a,Y+b)],r)
h={}
for x in range(-4,5):
    for z in range(-4,5):
        d=math.hypot(x,z)
        if d<4.4: h[(x,z)]=0 if d>3.2 else 1 if d>1.7 else 2
def lit(col,k): return tuple(min(1,v*k) for v in col)
for s in range(-8,9):
    for x in range(-4,5):
        z=s-x
        if (x,z) not in h: continue
        H=h[(x,z)]; d=math.hypot(x,z); k=1.25-d*.12; n=random.uniform(.94,1.06)
        for y in range(-2 if d<3.4 else -1,H+1):
            if y==H: t=(.36,.74,.42); cube(x,y,z,lit(t,k*n),lit((.40,.27,.24),k),lit((.30,.19,.20),k))
            else: cube(x,y,z,(.4,.3,.3),lit((.42,.30,.30),k*.9),lit((.30,.20,.24),k*.9))
        if x==0 and z==0:
            cube(0,3,0,(.86,.86,.90),(.66,.68,.74),(.50,.52,.60))
            g=C.LinearGradient(512-60,0,512+60,0); [g.add_color_stop_rgba(p,1,.80,.42,a) for p,a in((0,0),(.5,.62),(1,0))]; c.rectangle(512-60,60,120,470); c.set_source(g); c.fill()
            c.rectangle(512-13,60,26,470); c.set_source_rgba(1,.96,.82,.95); c.fill()
c.translate(512,322)
g=C.RadialGradient(0,0,0,0,0,170); g.add_color_stop_rgba(0,1,.95,.75,.95); g.add_color_stop_rgba(1,1,.7,.3,0); c.set_source(g); c.arc(0,0,170,0,7); c.fill()
c.new_path()
for i in range(16):
    a=i*math.pi/8; r=178 if i%4==0 else 84 if i%4==2 else 40; (c.line_to if i else c.move_to)(math.sin(a)*r,-math.cos(a)*r)
c.close_path(); c.set_source_rgb(1,.97,.86); c.fill()
surf.write_to_png(sys.argv[1]+'.png'); im=Image.open(sys.argv[1]+'.png').convert('RGBA'); im.save(sys.argv[1]+'.icns',sizes=[(16,16),(32,32),(64,64),(128,128),(256,256),(512,512),(1024,1024)])
