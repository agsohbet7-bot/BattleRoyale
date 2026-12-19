from forms import *

def building(large=False,walls='dcbd90',tile='974531'):
    m=Mesh()
    b,t=m.box,m.rod
    l,w,h=(12,7,6) if large else (5,4,3.3)
    door=2.85 if large else .944
    dh=4.38 if large else 2.493
    b((0,0,-.24),(2*l+.27,2*w+.27,.78),'767875')
    for s in (-1,1):
        b((0,w*s,h/2),(2*l,.27,h),walls)
        b((0,w*s,.37),(2*l+.12,.301,.33),shade(walls))
        for j in range(-int(l)+1,int(l),4):
            x=j+.98
            b((x,(w+.143)*s,h*.633),(2.21,.059,1.41),ivory)
            b((x,(w+.185)*s,h*.633),(2,.046,1.24),glass)
            b((x,(w+.213)*s,h*.633),(.098,.063,1.28),steel)
            b((x,(w+.202)*s,h*.633-.72),(2.337,.21,.107),alloy)
        for side in (-1,1):
            b((s*l,side*(w+door)/2,h/2),(.24,w-door,h),walls)
            b((s*(l+.044),side*door,dh/2),(.314,.133,dh),shade(walls))
            b((s*(l-.028),side*w,h/2),(.492,.462,h),shade(walls))
        b((s*l,0,(dh+h)/2),(.24,2*door,h-dh),walls)
        b((s*l,0,dh),(.41,2*door+.29,.171),shade(walls))
        mid=[(x*s,y,z) for x,y,z in [(l,-w,h-.1),(l,w,h-.1),(l,0,h+w*.398)]]
        m.quad(mid,walls)
        m.quad(mid[::-1],walls)
        b((0,s*w/2,h+w*.20),(2*l+1,w*1.08+.92,.212),tile,0,-s*.38,0)
        if large:
            for j in range(-9,12,3):
                b((j,s*w/2,h+w*.20+.125),(.105,w*1.08+.87,.116),steel,0,-s*.38,0)
        else:
            b((s*(l+.257),0,dh+.307),(1.12,2.784,.15),tile,0,s*.174)
            b((0,w*s,3.07),(2*l+.17,.351,.15),shade(walls))
    b((0,0,h+w*.404),(2*l+1,.372,.237),tile)
    if not large: b((-3,1.5,h+1.14),(.75,.77,2.39),shade(walls))
    return m

def shade(c): return tint(c,.677)

def crate(c):
    m=Mesh()
    b=m.box
    b((0,0,1.3),(6.082,2.43,2.6),c)
    for s in (-1,1):
        for i in range(12): b((-2.785+i*.504,1.218*s,1.298),(.138,.088,2.542),tint(c,.905))
        for z in [.095,2.505]: b((0,1.213*s,z),(6.154,.155,.19),shade(c))
        for i in [-.923,-.232,.232,.923]:
            b((s*3.06,i,1.3),(.067,.071,2.528),steel)
        b((1.965,s*1.268,1.921),(1.36,.016,.341),ivory)
    return m

def pine(i):
    r=random.Random(591+i)
    m=Mesh()
    m.rod((0,0,-.88),(0,0,10),.257,'5b4631',6,.058)
    for j in range(5):
        z=1.35+1.72*j
        c=['244939','305446','375940','456442','4c714d'][j]
        rad=(2.58-j*.307)*(1 if i==0 else .846)
        row=[(rad*cos(k*pi/5)*r.uniform(.8,1.2),rad*sin(k*pi/5)*r.uniform(.86,1.19),
              z+r.uniform(-.35,.31)+.409*(k%2)) for k in range(10)]
        ids=m.vs(row)
        top,bot=m.vs([(.033,.007,z+4.41),(0,0,z+.485)])
        for n in range(10):
            m.face((ids[n-1],ids[n],top),tint(c,r.uniform(.9,1.13)))
            m.face((ids[n],ids[n-1],bot),shade(c))
    return m

def crane():
    m=Mesh()
    b,t=m.box,m.rod
    for s in [-1,1]:
        for q in [-1,1]:
            t((s*4,q*3,0),(s*3,q*2,15),.507,gold,6)
            t((s*4,q*3,3),(-s*3,q*2,13),.164,amber,6)
        t((0,s*1.014,14.9),(0,s*1.014,24),.26,gold)
        t((0,s*1.014,24),(22,s*.945,15.4),.061,ink,5)
        t((0,s*1.014,24),(-5,s*.945,15.4),.064,ink,5)
        t((20,s*.445,15),(20,s*.445,7.519),.05,ink,5)
        for z in (14.892,16.256): b((8,s*1.049,z),(30,.24,.387),gold)
        for j in range(-6,23,2): b((j,s*1.071,15.576),(.171,.16,2.38),gold,0,.988*(-1)**(j//2))
    b((0,0,14),(7.95,6.214,1.391),amber)
    b((-4.93,0,16.3),(4,4,2.8),steel)
    b((3,2.15,16.15),(3.452,2,2.4),gold)
    b((3,2.15,16.55),(3.49,2.06,1.091),glass)
    b((20,0,7.342),(.712,1.43,.92),gold)
    return m

def beacon():
    m=Mesh()
    t,b=m.rod,m.box
    for i in range(5):
        t((0,0,4*i),(0,0,4*i+4),3.91-.34*i,'eee5d2' if i%2==0 else red,20,3.91-.34*(i+1))
    t((0,0,20),(0,0,20.6),3.34,ink,20)
    t((0,0,20.6),(0,0,23.4),2.11,'ffc654',12)
    for j in range(12):
        a=j*pi/6
        t((2.12*cos(a),2.12*sin(a),20.5),(2.12*cos(a),2.12*sin(a),23.5),.123,ink,5)
        t((3.207*cos(a),3.207*sin(a),20.6),(3.207*cos(a),3.207*sin(a),21.806),.079,ink,5)
        t((3.207*cos(a),3.207*sin(a),21.806),(3.207*cos(a+pi/6),3.207*sin(a+pi/6),21.806),.07,ink,5)
    t((0,0,23.4),(0,0,25.421),2.839,red,20,.397)
    t((0,0,24),(0,0,27.827),.146,ink)
    b((0,-3.775,1.412),(1.65,.35,2.823),ink)
    return m

def scenery():
    rock=Mesh()
    rock.ball((0,0,.444),(2.051,1.315,1.386),'83837a',7,4)
    pier=Mesh()
    pier.box((0,0,-.33),(16,60,.66),'898578')
    for i in range(7):
        for s in [-1,1]:
            pier.rod((s*7.294,-29+i*9.633,-17),(s*7.294,-29+i*9.633,.504),.474,steel)
    bridge=Mesh()
    bridge.box((0,0,-.359),(100,12.1,.718),'777972')
    for s in (-1,1):
        bridge.box((0,5.91*s,.963),(100,.27,.41),ivory)
        for i in range(-48,51,6):
            bridge.box((i,5.91*s,.475),(.28,.314,.96),steel)
        for i in (-36,-12,12,36):
            bridge.box((i,s*4,-7),(3,2,14),'777972')
    field=Mesh()
    field.box((0,0,-.315),(70,46,.822),'a7804a')
    for j in range(14): field.box((0,-21+3.19*j,.104),(69,2.196,.437),'c6ac57')
    return {'House':building(),'Cabin':building(False,'a7b2aa','405d63'),
            'Hangar':building(True,'96a0a1','415663'),'Pine':pine(0),'Fir':pine(1),'Rock':rock,
            'Rust':crate('aa472c'),'Blue':crate('2c727b'),'Crane':crane(),'Beacon':beacon(),
            'Pier':pier,'Bridge':bridge,'Rye':field}
