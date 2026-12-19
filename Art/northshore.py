"""Deterministic island layout shared between Blender and the UE editor."""
from forms import *
from settlements import scenery
from equipment import gear
from operators import operators
from collections import namedtuple
from math import floor

step=15.625
sites=[(0,0,32,181),(-990,-636,12,166),(0,-1250,3,158),(777,685,117,159),
       (-874,737,74,133),(1116,-552,27,139),(0,1066,86,120)]
paths=[
    [(0,-1332),(0,-1090),(143,-770),(0,-240),(0,0),(0,260),(202,588),(0,878),(0,1160)],
    [(-1110,-636),(-792,-636),(-571,-338),(-206,0),(0,0),(220,0),(546,107),(777,448),(777,775)],
    [(-990,-636),(-1094,-280),(-836,70),(-874,542),(-874,737),(-581,942),(-191,1066),(0,1066),(415,919),(777,685),(1040,382),(1116,-208),(1116,-552)],
    [(-990,-636),(-832,-1003),(-357,-1154),(0,-1250),(406,-1188),(748,-808),(1116,-552),(760,-486),(585,-238),(220,0)],
    [(-874,737),(-438,601),(0,260)]]
segments=[(a,b) for route in paths for a,b in zip(route,route[1:])]
Item=namedtuple('Item','key x y z angle size')

def smooth(v):
    v=max(0,min(1,v))
    return v*v*(3-2*v)

def relief(x,y):
    angle=atan2(y,x)
    edge=1666+138*sin(5*angle+.26)+78*cos(8*angle)+49*sin(13*angle)+32*cos(27*angle)
    inland=edge-hypot(x,y)
    w=sin(x*.009)*cos(y*.011)+.34*sin(x*.021+y*.017)+.15*cos(y*.054-x*.031)
    mtn=0
    for u,v,h,s in [(651,1172,239,268),(-509,1141,211,245),(-620,191,182,270),(879,-93,137,249),
                    (-149,649,133,150),(-1261,-64,96,138),(-589,-891,67,140),(527,-687,89,180)]:
        mtn+=h*exp(-((x-u)**2+(y-v)**2)/(s*s))
    h=(34+9*w+mtn*(1+.16*w))*smooth(inland/396) + min(0,inland*.211)+min(4,inland*.041)
    for a,b,z,r in sites:
        d=hypot(x-a,y-b)
        if d<r+128: h+=(z-h)*(1-smooth((d-r)/128))
    # Narrow estuary through the harbour, with a quay on the northern edge.
    if y<-990:
        mouth=smooth((abs(x)-136)/172)
        h+=(-10-h)*(1-smooth((y+1403)/62))* (1-mouth)
        if abs(x)<166 and y<-1260: h=min(h,3-12*smooth((-y-1344)/67))
    # The east-west road uses the bridge rather than a ford.
    meander=312+77*sin((y+1400)*.012)*smooth((-y-1300)/290)
    if abs(x-meander)<127 and y<-958:
        h+=(5-h)*(1-smooth((abs(x-meander)-78)/49))*(1-smooth((y+1100)/142))*smooth((y+1550)/189)
        h-=15*(1-smooth((abs(x-meander)-17)/29))*(1-smooth((y+1046)/84))
    return max(-40,h)

@lru_cache(None)
def node(i,j): return relief(i*step,j*step)

def height(x,y):
    # Same diagonal as the two triangles in each mesh cell.
    u,v=x/step,y/step
    i,j=floor(u),floor(v)
    a,b=u-i,v-j
    return ((1-max(a,b))*node(i,j)+min(a,b)*node(i+1,j+1)+
            max(0,a-b)*node(i+1,j)+max(0,b-a)*node(i,j+1))

def surface(x,y,z):
    if z<.4: return '448785'
    if z<6: return 'cfba89'
    if z>193: return 'b1afa2' if z<244 else 'ddd7bf'
    if z>127: return '777969'
    a=sin(x*.012)+.73*cos(y*.017)+.29*sin((x+y)*.03)
    if z>73 or y>586+190*sin(x*.009)+101*cos(y*.017+x*.015)+99*cos(x*.006): return '426643' if a<.4 else '547449'
    return '82934c' if a>.89 else '738748' if a>-.6 else '617842'

def terrain():
    rng=random.Random(9086)
    for tx in range(-4,4):
        for ty in range(-4,4):
            m=Mesh()
            for j in range(33):
                for i in range(33):
                    u,v=tx*32+i,ty*32+j
                    m.vs([(i*step,j*step,node(u,v))])
                    if i*j==0: continue
                    k=33*j+i
                    z=sum(m.verts[l][2] for l in (k-34,k-1,k-33,k))*.25
                    shade=surface((u-.5)*step,(v-.5)*step,z)
                    for f in [(k-34,k-33,k),(k-34,k,k-1)]:
                        m.face(f,tint(shade,rng.choice([.962,.991,1,1.024,1.04])))
            yield 'Land_%d_%d'%(tx+4,ty+4),m,(tx*500,ty*500,0)

def road():
    m=Mesh()
    for (x,y),(a,b) in segments:
        length=hypot(a-x,b-y)
        dx,dy=(a-x)/length,(b-y)/length
        count=round(length/3)
        def pos(s,t,z):
            u,v=x+s*dx-t*dy,y+s*dy+t*dx
            return (u,v,height(u,v)+z)
        for j in range(count):
            s=j*length/count
            end=s+length/count
            if y<-1080 and 259<x+s*dx<366: continue
            for l,r,z,c in [(-5.8,-4.68,.081,'968c77'),(-4.68,-4.51,.105,'dbd8c4'),
                            (-4.51,0,.096,'545b5a'),(0,4.51,.096,'545b5a'),
                            (4.51,4.68,.105,'dbd8c4'),(4.68,5.8,.081,'968c77')]:
                m.quad([pos(s,l,z),pos(end,l,z),pos(end,r,z),pos(s,r,z)],c)
            if j%3==0:
                m.quad([pos(s,-.123,.13),pos(end,-.123,.13),pos(end,.123,.13),pos(s,.123,.13)],'dfc779')
    for u,v in [(0,0),(0,-1250),(-990,-636),(777,685),(-874,737),(1116,-552),(0,1066)]:
        m.rod((u,v,height(u,v)+.086),(u,v,height(u,v)+.161),7.42,'555c5b',18)
    return m

def road_dist(x,y):
    result=10000
    for (a,b),(c,d) in segments:
        u,v=c-a,d-b
        t=max(0,min(1,((x-a)*u+(y-b)*v)/(u*u+v*v)))
        result=min(result,hypot(x-a-u*t,y-b-v*t))
    return result

def build():
    models={**gear(),**operators(),**scenery()}
    props,events=[],[]
    def addprop(name,x,y,angle=0,scale=1,z=None,game=False):
        (events if game else props).append(Item(name,x,y,height(x,y) if z is None else z,angle,scale))
    def spawn(key,x,y,yaw=0,z=None):
        addprop(key,x,y,yaw,z=z,game=True)
    for key,m,p in terrain():
        models[key]=m
        addprop(key,*p[:2],z=p[2])
    lamp=Mesh()
    lamp.rod((0,0,0),(0,0,8),.142,steel,8,.08)
    lamp.box((0,0,8.15),(3,.29,.204),ink)
    for d in [-1,1]: lamp.box((d*1.149,0,8),(.71,.512,.105),ivory)
    models['Lamp']=lamp
    sea=Mesh()
    sea.quad([(-6000,-6000,0),(6000,-6000,0),(6000,6000,0),(-6000,6000,0)],'257189')
    models['Sea']=sea
    addprop('Sea',0,0,z=0)
    models['Roads']=road()
    addprop('Roads',0,0,z=0)
    addprop('Bridge',312,-1202.59,.1508,z=5.123)
    rand=random.Random(481)
    for n,(x,y,h,r) in enumerate(sites):
        def rel(key,dx,dy,angle=0): addprop(key,x+dx,y+dy,angle)
        for dx,dy in [(-12,-10),(13,11),(-60,11),(13,-53)]:
            if n==2 and dy==-53: dx=6  # keep the landing lane clear of the stack
            spawn('Start',x+dx,y+dy,atan2(-dy,-dx))
        for idx,(dx,dy) in enumerate([(7,-8),(-8,8),(8,7),(-9,-7),(-49,15),(19,-52),(80,30),(27,-77)]):
            # Supplies belong in the lanes, clear of lamps, crops, containers and doorways.
            if n==0 and idx==6: dx=48
            if n==2 and idx in (4,5,6):
                dx,dy={4:(-42,15),5:(6,-45),6:(48,31)}[idx]
            if n in (3,5) and idx==7: dx=12
            spawn('Loot'+str((n+idx)%3),x+dx,y+dy)
        for idx,(dx,dy) in enumerate([(11,-13),(-11,14),(10,32)]):
            spawn(['Offroad','Sedan','Motorcycle'][(n+idx)%3],x+dx,y+dy,pi/2)
        if n==2: continue
        for ix in (-3,-2,-1,1,2,3):
            for iy in (-3,-2,-1,1,2,3):
                dx,dy=ix*29,iy*27
                if road_dist(x+dx,y+dy)<15 or hypot(dx,dy)>r-16: continue
                if n in (0,4,6) and (abs(ix)>1 or abs(iy)>2): continue
                if n==3 and rand.random()<.39: continue
                kind='Hangar' if (ix+2*iy)%7==0 else rand.choice(['Cabin','House'])
                rel(kind,dx,dy,pi if ix>0 else 0)
                spawn('Loot'+str(rand.randrange(3)),x+dx,y+dy,0,h+.165)
        for i in range(18):
            a=rand.uniform(0,2*pi)
            d=rand.uniform(14,96)
            dx,dy=d*cos(a),d*sin(a)
            if road_dist(x+dx,y+dy)<10 or min(abs(dx),abs(dy))<9: continue
            if min(abs(dx-j*29) for j in (-3,-2,-1,1,2,3))<13 and min(abs(dy-j*27) for j in (-3,-2,-1,1,2,3))<9: continue
            if all(hypot(x+dx-e.x,y+dy-e.y)>5 for e in events):
                rel(rand.choice(['Fir','Pine','Rust','Blue']),dx,dy,pi/2)
    for x in [-97,97]:
        for y in [-77,-25,27,79]: addprop('Rye',x,y)
    for x in [-109,-63,60,109]:
        addprop('Pier',x,-1372,z=2.876)
        spawn('Boat',x+11.411,-1397,-pi/2,0)
    for x in [-72,72]:
        addprop('Crane',x,-1331,-pi/2)
        for y in [-1265,-1215,-1175]: addprop('Hangar',x,y,0)
    addprop('Beacon',-116,-1319)
    for i in range(7):
        for j in [-5,-4,-3,-2,2,3,4,5]:
            x=j*7.824
            y=-1316+6.933*i
            if rand.random()<.275: continue
            for k in range(rand.randint(1,3)):
                addprop(rand.choice(['Blue','Rust']),x,y,z=3+k*2.602)
    for x in (-109,-63,60,109):
        for s in (-1,1):
            addprop('Lamp',x+s*6.8,-1349,z=2.88)
    for x in [-131,131]:
        for j in range(13):
            addprop('Blue' if j%3 else 'Rust',x,-1287+j*7,pi/2)
    for x in (-91,-48,48,91):
        for y in (-1278,-1234,-1195): addprop('Lamp',x,y)
    for n in range(19):
        x,y=rand.uniform(-1206,1166),rand.uniform(-817,1318)
        for j in range(93):
            u,v=rand.gauss(x,54),rand.gauss(y,53)
            if 9<height(u,v)<156 and all(hypot(u-a,v-b)>r+8 for a,b,_,r in sites) and road_dist(u,v)>9:
                addprop(rand.choice(['Fir','Pine']),u,v,rand.uniform(0,6.28),rand.uniform(.91,1.83))
    for i in range(9600):
        x,y=rand.uniform(-1810,1810),rand.uniform(-1810,1810)
        z=height(x,y)
        if not 6<z<196 or any(hypot(x-a,y-b)<r+12 for a,b,_,r in sites): continue
        if road_dist(x,y)<10: continue
        if y<260 and rand.random()<.51: continue
        addprop(rand.choice(['Pine','Pine','Fir','Rock']),x,y,rand.uniform(0,6.28),rand.uniform(.72,1.67))
    return models,props,events
