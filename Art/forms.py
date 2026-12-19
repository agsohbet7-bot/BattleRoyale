"""Northshore model primitives. Metres, +X forward, +Y left, +Z up.
Right-handed, outward CCW polygons. Both Blender and UE use these same faces.
"""
from math import cos, sin, sqrt, pi, dist, atan2, radians, hypot, exp
from functools import lru_cache
import random

@lru_cache(None)
def rgb(c):
    return tuple(int(c[i:i+2], 16)/255 for i in (0,2,4))

@lru_cache(None)
def linear(c):
    return tuple((v/12.92 if v <= .04045 else ((v+.055)/1.055)**2.4) for v in rgb(c))+(1.,)

def tint(c,t):
    return ''.join('%02x'%max(0,min(255,round(x*255*t))) for x in rgb(c))

def add(a,b): return (a[0]+b[0],a[1]+b[1],a[2]+b[2])
def sub(a,b): return (a[0]-b[0],a[1]-b[1],a[2]-b[2])
def mul(a,k): return (a[0]*k,a[1]*k,a[2]*k)
def cross(a,b): return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def norm(a): return mul(a, 1/max(1e-12, sqrt(sum(x*x for x in a))))
def rotate(a,axis,angle):
    i,j=(axis+1)%3,(axis+2)%3
    b=list(a)
    b[i],b[j]=a[i]*cos(angle)-a[j]*sin(angle),a[i]*sin(angle)+a[j]*cos(angle)
    return tuple(b)

class Mesh:
    def __init__(self):
        self.verts=[]
        self.polys=[]
    def vs(self,points):
        off=len(self.verts)
        self.verts.extend(points)
        return list(range(off,len(self.verts)))
    def face(self,ids,c):
        self.polys.append((tuple(ids),c))
    def quad(self,p,c):
        self.face(self.vs(p),c)
    def tris(self):
        for f,c in self.polys:
            for i in range(1,len(f)-1):
                yield (f[0],f[i],f[i+1]), c
    def rings(self,rows,c,caps=True):
        prev=None
        for row in rows:
            cur=self.vs(row)
            if prev is not None:
                for i in range(len(cur)):
                    self.face([prev[i-1],prev[i],cur[i],cur[i-1]],c)
            elif caps: self.face(reversed(cur),c)
            prev=cur
        if caps: self.face(cur,c)
    def profile(self,rows,c,n=12):
        self.rings([[(x+rx*cos(2*pi*i/n),y+ry*sin(2*pi*i/n),z)
                     for i in range(n)] for z,rx,ry,x,y in rows],c)
    def ball(self,p,d,c,n=10,v=7):
        x,y,z=p
        self.profile([(z+d[2]*sin(a),d[0]*cos(a),d[1]*cos(a),x,y)
                      for a in [-1.46+i*2.92/v for i in range(v+1)]],c,n)
    def box(self,p,d,c,b=0,rot=0,axis=1):
        x,y,z=(s/2 for s in d)
        def local(a):
            return add(p,rotate(a,axis,rot) if rot else a)
        if not b:
            self.rings([[local((u*x,v*y,w*z)) for u,v in [(-1,-1),(1,-1),(1,1),(-1,1)]]
                        for w in (-1,1)],c)
            return
        b=min(b,x*.85,y*.85,z*.85)
        self.rings([[local((u,v,w)) for u,v in [(-l+h,-k),(l-h,-k),(l,-k+h),(l,k-h),
                                        (l-h,k),(-l+h,k),(-l,k-h),(-l,-k+h)]]
                    for w,l,k,h in [(-z,x-b*.7,y-b*.7,b*.45),(-z+b,x,y,b),
                                    (z-b,x,y,b),(z,x-b*.7,y-b*.7,b*.45)]],c)
    def rod(self,a,b,r,c,n=10,r2=None):
        w=norm(sub(b,a))
        u=norm(cross((0,0,1) if abs(w[2])<.9 else (1,0,0),w))
        v=cross(w,u)
        self.rings([[add(p,add(mul(u,s*cos(i*2*pi/n)),mul(v,s*sin(i*2*pi/n))))
                     for i in range(n)] for p,s in [(a,r),(b,r2 if r2 is not None else r)]],c)
    def paste(self,src,p=(0,0,0),scale=1,yaw=0,axis=2,pivot=(0,0,0)):
        off=len(self.verts)
        self.vs([add(p,add(pivot,rotate(mul(sub(v,pivot),scale),axis,yaw))) for v in src.verts])
        self.polys.extend((tuple(i+off for i in f),c) for f,c in src.polys)
        return self

ink='172127'
rubber='20272a'
steel='55626a'
alloy='a5acaa'
glass='244452'
gold='ef9e36'
amber='fa652f'
ivory='ede6cb'
teal='298486'
red='ac392d'
