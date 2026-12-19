"""Kül Hattı / Coast • Blender 4.3 asset foundry. +X forward. Metres."""
import bpy,bmesh,sys,math,os,struct,random,json,time
from mathutils import Vector,Matrix
from math import sin,cos,pi,tau
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
OUT=ROOT/'Content/Field'
OUT.mkdir(parents=True,exist_ok=True)
seed=ROOT/'Art/Source/Legacy.blend'
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
random.seed(8702);rr=random.uniform
assets={};colors={};stats={}
def material(name,rough,metal,noise):
 m=bpy.data.materials.new(name);m.use_nodes=True
 tree=m.node_tree; nodes=tree.nodes;link=tree.links.new
 bs=nodes.get('Principled BSDF')
 bs.inputs['Roughness'].default_value=rough;bs.inputs['Metallic'].default_value=metal
 vc=nodes.new('ShaderNodeVertexColor');vc.layer_name='Albedo';vc.location=(-620,320)
 tc=nodes.new('ShaderNodeTexCoord');tc.location=(-990,-180)
 n=nodes.new('ShaderNodeTexNoise');n.location=(-760,-140);n.inputs['Scale'].default_value=noise;n.inputs['Detail'].default_value=5
 link(tc.outputs['Object'],n.inputs['Vector'])
 mx=nodes.new('ShaderNodeMixRGB');mx.blend_type='MULTIPLY';mx.inputs[0].default_value=.32;mx.location=(-360,300)
 link(vc.outputs[0],mx.inputs[1]);link(n.outputs[0],mx.inputs[2]);link(mx.outputs[0],bs.inputs['Base Color'])
 bump=nodes.new('ShaderNodeBump');bump.location=(-350,-90);bump.inputs['Strength'].default_value=.25;bump.inputs['Distance'].default_value=.003
 link(n.outputs[0],bump.inputs['Height']);link(bump.outputs[0],bs.inputs['Normal'])
 return m
mats=[material(*v)for v in [('Seramik',.53,.10,44),('Namlu çeliği',.32,.74,78),('Ripstop',.79,.01,165),('Cam',.13,.59,3),('Beton',.85,.01,10),('Kauçuk',.75,.04,62)]]
ink='131921';charcoal='29323A';plate='414A4F';iron='737E83';chrome='BEC5BF';gold='D49041';clay='BC4F2F';fog='AEB8AF';sand='A29173';olive='5F644A';rubber='1E2021';visor='1C3947';blue='477D92';bone='DFDDCB';rust='824330'
def tint(hex,f):
 return ''.join('%02X'%min(255,max(0,round(int(hex[i:i+2],16)*f)))for i in (0,2,4))
def begin(name):
 global key,V,F,C
 key=name;V=[];F=[];C=[]
def shape(v,f,c,j=0,smooth=False):
 k=len(V);V.extend(v);F.extend([tuple(i+k for i in q)for q in f]);C.extend([(c,j,smooth)]*len(f))
def end(weld=False):
 m=bpy.data.meshes.new(key);m.from_pydata(V,[],F);m.update()
 for mat in mats:m.materials.append(mat)
 attr=m.color_attributes.new(name='Albedo',type='BYTE_COLOR',domain='CORNER')
 for poly,(c,j,s) in zip(m.polygons,C):
  poly.use_smooth=s;poly.material_index=j
  if c not in colors:colors[c]=[int(c[i:i+2],16)/255 for i in (0,2,4)]+[1.]
  for k in poly.loop_indices:attr.data[k].color_srgb=colors[c]
 bm=bmesh.new();bm.from_mesh(m);bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces));bm.to_mesh(m);bm.free()
 m.update();assets[key]=m;m.use_fake_user=True
def loft(rows,c,j=0,s=False):
 n=len(rows[0]);count=len(rows);q=(count-1)*n
 f=[(i*n+k,i*n+(k+1)%n,(i+1)*n+(k+1)%n,(i+1)*n+k) for i in range(count-1) for k in range(n)]
 f+=[tuple(reversed(range(n))),tuple(range(q,q+n))]
 shape(sum(rows,[]),f,c,j,s)
def box(p,d,c,j=0,b=0,a=0):
 x,y,z=[v/2 for v in d];b=min(b,x*.85,y*.85,z*.85)
 rows=[]
 for h,w in ([(-z,b),(-z+b,0),(z-b,0),(z,b)] if b else [(-z,0),(z,0)]):
  X=x-w;Y=y-w;r=b*.44
  corners=[(X,Y),(X,-Y),(-X,-Y),(-X,Y)] if not b else [(X-r,Y),(X,Y-r),(X,-Y+r),(X-r,-Y),(-X+r,-Y),(-X,-Y+r),(-X,Y-r),(-X+r,Y)]
  rows.append([(p[0]+u*cos(a)+h*sin(a),p[1]+v,p[2]+h*cos(a)-u*sin(a))for u,v in corners])
 loft(rows,c,j)
def pipe(a,b,r,c,j=1,n=10,r2=None):
 a,b=Vector(a),Vector(b);u=(b-a).normalized();v=u.orthogonal().normalized();w=u.cross(v)
 loft([[o+sz*(cos(k*tau/n)*v+sin(k*tau/n)*w)for k in range(n)]for o,sz in [(a,r),(b,r if r2==None else r2)]],c,j,n>10)
def ring(p,R,r,c,j=1,n=32,t=7):
 q=[(p[0]+cos(a*tau/n)*(R+r*cos(b*tau/t)),p[1]+r*sin(b*tau/t),p[2]+sin(a*tau/n)*(R+r*cos(b*tau/t)))for a in range(n)for b in range(t)]
 shape(q,[(a*t+b,a*t+(b+1)%t,((a+1)%n)*t+(b+1)%t,((a+1)%n)*t+b) for a in range(n)for b in range(t)],c,j,True)
def profile(rows,c,j=2,n=12):
 loft([[(x+rx*cos(tau*k/n),y+ry*sin(tau*k/n),z)for k in range(n)]for z,rx,ry,x,y in rows],c,j,True)
def oval(p,d,c,j=2,n=10,t=6):
 profile([(p[2]+d[2]*sin(k),d[0]*cos(k),d[1]*cos(k),p[0],p[1])for k in [-1.54+i*3.08/t for i in range(t+1)]],c,j,n)
def side(X,Y,Z,D,R,c,j=1,n=14):pipe((X,Y-D/2,Z),(X,Y+D/2,Z),R,c,j,n)
# Local assets from the previous version. Source is included for reproducibility.
with bpy.data.libraries.load(str(seed),link=False) as (src,dst):
 dst.meshes=['transport6','canopy6','car6','apc6','box6','crane6','lodge6']
for a,k in zip(dst.meshes,['Atlas','Parachute','Rover','Sentinel','Freight','DockCrane','House']):
 a.transform(Matrix.Rotation(-pi/2,4,'Z'));a.name=k;a.use_fake_user=True
 ids=[p.material_index for p in a.polygons];a.materials.clear()
 for m in mats:a.materials.append(m)
 for p,j in zip(a.polygons,ids):p.material_index=4 if k=='House' else 2 if k=='Parachute' else 1 if j==3 else 0
 assets[k]=a
# Body sections are made to scale and share joint pivots at shoulders, knees and elbows.
def fabric(x,y,z,rx,ry,h,c):
 profile([(z+h*f,rx*q,ry*q,x,y)for f,q in [(0,.74),(.09,1),(.33,.91),(.42,.99),(.51,.92),(.74,1.06),(.87,1.04),(1,.82)]],c)
def operator(i,coat,web,trim,lens):
 r=1 if i%2==0 else .93
 begin('Body'+str(i))
 profile([(z,x,y*r,h,0)for z,x,y,h in [(-.11,.11,.158,0),(0,.129,.176,0),(.084,.108,.159,.006),(.147,.118,.167,.005),(.315,.136,.199,.015),(.419,.119,.215,.002),(.485,.09,.186,.002),(.516,.074,.105,0)]],coat)
 pipe((0,0,.43),(.023,0,.59),.076,charcoal,2,14)
 box((.104,0,.309),(.142,.35*r,.318),web,2,.035,-.07)
 box((.181,0,.373),(.025,.249,.132),tint(web,1.25),2,.012,-.097)
 for s in [-1,1]:
  pipe((.156,.135*r*s,.333),(-.038,.169*r*s,.484),.034,web,2,8)
  box((.096,.155*s,.425),(.046,.049,.075),ink,1,.007,-.59)
  box((.197,.104*s,.354),(.012,.013,.10),ink,1)
 for k in range(5):box((.196,0,.349+k*.018),(.015,.219,.009),tint(web,.7),2)
 for k in (-1,0,1):
  y=k*.093
  box((.193,y,.238),(.079,.086,.154),tint(web,.87),2,.011)
  box((.233,y,.28),(.012,.084,.056),web,2,.005)
  box((.24,y,.242),(.011,.021,.068),charcoal,2,.004)
  box((.24,y,.233),(.008,.026,.014),iron,1)
 box((-.134,0,.267),(.134,.326,.409),web,2,.031)
 box((-.21,0,.267),(.115,.309,.362),coat,2,.041)
 for s in (-1,1):
  box((-.16,.175*s,.207),(.13,.078,.213),web,2,.019)
  box((-.254,.088*s,.262),(.025,.027,.311),tint(web,.66),2,.008)
  for z in [.17,.33]:box((-.27,.088*s,z),(.012,.031,.031),ink,1,.004)
  box((.008,s*.177,.047),(.112,.076,.116),web,2,.015)
  for z in (.19,.29,.35):box((.014,s*.192*r,z),(.176,.026,.021),ink,2,.006)
 pipe((-.189,.15,.416),(-.231,.176,.755),.005,ink,1,6)
 box((-.147,.173,.378),(.074,.053,.149),ink,1,.01)
 profile([(.011,.137,.189,0,0),(.078,.138,.19,0,0)],charcoal)
 box((.136,0,.042),(.026,.087,.053),iron,1,.006)
 box((.154,0,.042),(.019,.061,.031),ink,1,.005)
 end()
 begin('Head'+str(i))
 profile([(-.065,.071,.072,0,0),(-.01,.077,.068,.023,0),(.013,.093,.081,.025,0),(.083,.107,.088,.013,0),(.156,.111,.092,.002,0),(.204,.09,.085,-.004,0),(.242,.045,.048,-.007,0)],charcoal)
 # Balaclava seams, filter and tinted ballistic goggles.
 for k in range(4):box((.114-.005*abs(k-1),0,.025+k*.014),(.018,.116-k*.006,.007),plate,5,.002)
 for s in [-1,1]:
  oval((.101,s*.047,.111),(.027,.062,.046),ink,5,14,8)
  oval((.112,s*.047,.111),(.024,.055,.036),lens,3,16,8)
  box((.132,s*.047,.126),(.004,.065,.0025),tint(lens,1.7),3)
  side(-.019,s*.111,.071,.046,.056,ink,5)
  side(-.019,s*.126,.071,.035,.044,web,1)
  pipe((-.05,s*.115,.06),(.059,s*.069,-.023),.011,web,2)
  pipe((-.052,s*.109,.176),(-.029,s*.135,.086),.012,iron,1)
 profile([(.115,.128,.106,-.021,0),(.16,.142,.123,-.009,0),(.193,.132,.123,-.013,0),(.23,.111,.107,-.016,0),(.264,.077,.079,-.018,0),(.276,.033,.032,-.019,0)],web,0,16)
 box((.079,0,.166),(.136,.225,.026),web,0,.011,-.061)
 for s in [-1,1]:
  box((-.008,s*.121,.158),(.14,.018,.034),plate,1,.005)
  for k in range(5):side(k*.023-.061,.135*s,.162,.008,.005,ink,1,7)
  box((.015,s*.11,.198),(.065,.013,.026),trim,2,.004)
 box((.123,0,.202),(.054,.061,.076),charcoal,1,.01,-.36)
 box((.154,0,.204),(.01,.037,.027),iron,1)
 if i in (0,3):
  for s in [-1,1]:
   pipe((.09,s*.038,.246),(.19,s*.038,.27),.029,ink,1,12)
   pipe((.19,s*.038,.27),(.193,s*.038,.271),.021,lens,3,12)
 pipe((-.014,-.14,.07),(.11,-.082,.014),.004,ink,1)
 box((.116,-.078,.012),(.034,.024,.018),ink,5,.007)
 end()
 for name,R,L in [('Thigh',.099,.426),('Boot',.079,.425),('Arm',.082,.309),('Glove',.065,.313)]:
  begin(name+str(i))
  fabric(0,0,-L,R,R*.92,L,coat)
  for z in [-.076,-L+.065]:
   pipe((0,0,z), (0,0,z+.023),R*.998,charcoal,2,12)
  if name=='Boot':
   box((.061,0,-.054),(.062,.135,.145),web,5,.026,-.17)
   box((.096,0,-.054),(.022,.099,.084),plate,1,.01)
   box((.043,0,-.414),(.272,.133,.119),tint(web,.6),5,.027)
   box((.044,0,-.468),(.289,.144,.035),ink,5,.013)
   for j in range(6):box((.081,0,-.358+j*.015),(.018,.105,.006),charcoal,2,.002)
  if name=='Thigh':
   for s in (-1,1):
    box((.003,s*.085,-.198),(.154,.033,.177),web,2,.011)
    box((.012,s*.104,-.145),(.152,.021,.055),tint(web,1.2),2,.008)
  if name=='Arm':
   for s in (-1,1):
    box((.004,s*.074,-.123),(.102,.029,.116),web,2,.011)
    for z,c in [(-.094,trim),(-.113,charcoal),(-.132,trim)]:box((.011,s*.091,z),(.074,.009,.014),c,2)
  if name=='Glove':
   oval((.012,0,-.303),(.057,.056,.078),ink,5)
   for k in range(4):oval((.034,-.034+k*.021,-.326),(.037,.014,.033),charcoal,5,8,4)
   box((-.051,0,-.201),(.034,.102,.062),plate,1,.01)
  end()
for i,row in enumerate([('4A5249','363D34','EF9A36','4E8897'),('C1C3BB','586772','E9794B','42637D'),('4B545D','242833','BA333C','AB5E1D'),('AE8760','564836','EAD7A9','285659')]):operator(i,*row)

# Individual receivers, barrels, fore-ends, furniture, sight mounts and magazines.
guns=['M416','AKM','SCARL','M249','AWM','M24','P92','Sahil9','Tufan12']
for i,name in enumerate(guns):
 begin(name)
 sn=i in (4,5);auto=i in (0,1,2,3,7)
 c=[plate,'804D29','AE9369',olive,'51624C','76513A',ink,charcoal,'724737'][i]
 length=[.655,.625,.629,.809,.933,.86,.145,.405,.786][i]
 if i==6:
  box((.056,0,.05),(.207,.034,.044),plate,1,.006)
  box((.004,0,-.009),(.047,.032,.119),ink,5,.006,.18)
  pipe((.147,0,.052),(.168,0,.052),.011,ink)
  for k in range(7):box((-.038+k*.006,0,.051),(.002,.036,.031),ink,1)
 else:
  bodyLen=.325 if sn else .31 if i==3 else .249
  box((.073,0,.048),(bodyLen,.069,.107 if i==3 else .081),plate if i!=2 else c,1,.009)
  box((.07,0,.012),(.161,.05,.051),charcoal,1,.005)
  box((-.008,0,-.065),(.052,.041,.138),ink,5,.007,.28)
  pipe((-.28,0,.046),(-.041,0,.046),.024,ink,1)
  box((-.201,0,.024),(.195,.049,.087),c,0,.013,-.14)
  box((-.299,0,.009),(.035,.056,.139),ink,5,.007)
  if sn:box((-.202,0,.077),(.143,.064,.032),tint(c,1.16),0,.008)
  pipe((.126,0,.062),(length,0,.062),.015,ink,1,12)
  pipe((length-.044,0,.062),(length+.012,0,.062),.024,plate,1,14)
  pipe((length+.012,0,.062),(length+.014,0,.062),.015,ink,1,14)
  fore=(length-.192)*(.43 if sn else .68)
  box((.18+fore*.5,0,.05),(fore,.066,.074),c,0,.011)
  if i==8:pipe((.167,0,.023),(.705,0,.023),.016,plate)
  for k in range(max(4,int(fore/.019))):box((.188+k*.019,0,.054),(.008,.068,.019),ink,1,.002)
  if i not in (1,5,8):
   for j in range(int((fore+.15)/.012)):box((.01+j*.012,0,.092),(.007,.031,.009),iron,1,.001)
  for x in (-.011,.031,.075,.158):side(x,0,.027,.073,.005,ink,1,8)
  for x in (.004,.18+fore):box((x,0,.102),(.023,.015,.045),ink,1,.003)
  if i==3:
   box((.108,0,-.073),(.135,.133,.142),olive,2,.015)
   for j in range(9):pipe((.067+j*.011,.034,.073),(.067+j*.011,.075,.046),.005,gold,1,6)
   for sy in (-1,1):pipe((.45,sy*.021,.018),(.649,sy*.031,-.033),.008,ink)
  elif i!=8:
   L=.071 if sn else .111 if i==7 else .157
   for j in range(5):
    a=(j/5)**2*(.061 if i==1 else .012)
    box((.108+a,0,-.014-L*(j+.5)/5),(.069 if i!=7 else .038,.039,L*.24),ink if j%2 else charcoal,1,.003,.13*j if i==1 else .039)
 for a,b in [((.009,0,.007),(.066,0,.007)),((.066,0,.007),(.056,0,-.037)),((.056,0,-.037),(.007,0,-.037)),((.03,0,0),(.037,0,-.021))]:pipe(a,b,.0038,ink,1,6)
 end()
for zoom in [3,4,6,8]:
 begin('Scope'+str(zoom));L=.057+zoom*.011
 pipe((-L,0,.053),(L,0,.053),.023,ink)
 for s in [-1,1]:
  pipe((s*L*.56,0,.053),(s*L,0,.053),.022,plate,1,14,.038)
  pipe((s*L,0,.053),(s*(L+.002),0,.053),.032,blue,3,14)
  box((s*.042,0,.026),(.022,.057,.058),charcoal,1,.005)
 pipe((0,0,.072),(0,0,.096),.017,plate);end()
# Motorcycle • frame, spokes, knobbly tyres, air-cooled cylinder, chain, exhaust and fork.
begin('Enduro')
for x,z,R in [(-.718,.337,.28),(.736,.37,.322)]:
 ring((x,0,z),R,.06,rubber,5,36,8);ring((x,0,z),R-.057,.019,iron)
 side(x,0,z,.211,.071,plate)
 side(x,-.069,z,.012,.145,iron,1,24)
 for k in range(32):
  t=k*tau/32
  pipe((x+cos(t)*(R-.06),0,z+sin(t)*(R-.06)),(x+cos(t+.51)*.057,.05*(-1)**k,z+sin(t+.51)*.057),.0035,chrome,1,5)
  box((x+(R+.055)*sin(t),0,z+(R+.055)*cos(t)),(.038,.108,.017),charcoal,5,0,t)
  if k%2==0:side(x+.12*cos(t),-.077,z+.12*sin(t),.007,.009,ink,1,6)
for sy in [-1,1]:
 p=.107*sy
 for a,b,r,c in [((-.72,p,.337),(.06,p,.421),.037,plate),((-.48,p,.795),(.023,p,.33),.024,clay),((.02,p,.35),(.468,p,.91),.026,clay),((-.55,p,.801),(.442,p,.922),.028,ink),((.738,p,.37),(.552,p,.864),.023,chrome),((.589,p,.721),(.39,p,1.12),.032,gold)]:pipe(a,b,r,c)
 box((.125,sy*.129,.743),(.507,.052,.206),clay,0,.021,-.24)
 box((.198,sy*.16,.776),(.181,.012,.096),bone,0,.005,-.29)
 profile([(.673,.174,.063,.3,p),(.925,.205,.084,.236,p),(.976,.134,.068,.181,p)],clay,0)
box((-.321,0,.849),(.729,.264,.135),ink,5,.043,.061)
box((-.686,0,.884),(.433,.207,.051),clay,0,.015,.166)
box((.776,0,.851),(.626,.159,.063),clay,0,.021,.069)
box((.544,0,.976),(.111,.203,.241),ink,0,.015,-.34)
box((.595,0,1.005),(.027,.167,.116),bone,3,.009,-.34)
pipe((.318,-.424,1.154),(.318,.424,1.154),.018,iron)
for s in (-1,1):
 pipe((.318,s*.305,1.154),(.318,s*.47,1.154),.027,ink)
 pipe((.341,.267*s,1.149),(.269,s*.351,1.316),.009,ink)
 oval((.266,.359*s,1.324),(.023,.077,.038),visor,3)
for j in range(9):box((.088,0,.442+j*.026),(.28,.287,.018),iron if j%2 else ink,1,.004)
side(-.037,0,.412,.345,.138,plate,1,16)
side(-.037,.176,.412,.03,.105,charcoal,1,16)
pipe((.205,.092,.55),(.239,.133,.29),.034,iron);pipe((.239,.133,.29),(-.37,.17,.56),.036,rust)
pipe((-.37,.17,.56),(-.812,.17,.77),.063,iron,1,16,.085)
pipe((-.812,.17,.77),(-.85,.17,.797),.045,ink)
pipe((-.72,-.092,.398),(-.127,-.118,.46),.013,plate)
end()
begin('Sedan')
def chassis(rows,c,j=0):
 loft([[(x,w*y,b+(h-b)*z)for y,z in [(-.94,0),(.94,0),(1,.27),(.97,.80),(.83,.972),(.56,1),(-.56,1),(-.83,.972),(-.97,.8),(-1,.27)]]for x,w,b,h in rows],c,j)
paint='35576A'
chassis([(-2.33,.836,.26,.773),(-2.18,.956,.222,.931),(-1.313,.975,.211,.977),(.801,.948,.203,.942),(1.761,.965,.211,.847),(2.221,.913,.228,.739),(2.319,.808,.257,.631)],paint,1)
chassis([(-1.609,.855,.876,.942),(-.974,.776,.884,1.318),(-.68,.781,.885,1.387),(.153,.774,.885,1.361),(.973,.849,.883,.921)],visor,3)
box((-.28,0,1.356),(1.28,1.335,.082),paint,1,.036)
for s in (-1,1):
 for a,b in [((-.27,.797*s,.911),(-.27,.748*s,1.36)),((.941,.825*s,.918),(.266,.705*s,1.353)),((-1.61,.85*s,.906),(-.911,.67*s,1.34))]:pipe(a,b,.043,paint,1)
 box((-.249,.96*s,.35),(2.288,.037,.077),ink)
 box((.524,s*.964,1.022),(.197,.235,.108),paint,1,.036)
 for x in (-1.2,-.131):box((x,s*.951,.827),(.183,.032,.037),chrome,1,.009)
 for x in (-1.455,1.461):
  y=.889*s
  side(x,y,.343,.229,.343,rubber,5,32)
  ring((x,y+s*.112,.343),.232,.012,chrome)
  side(x,y+.107*s,.343,.024,.224,plate)
  side(x,y+.132*s,.343,.029,.067,chrome)
  for i in range(10):
   a=tau*i/10
   pipe((x,.988*s,.343),(x+.223*cos(a),1.027*s,.343+.223*sin(a)),.021,iron,1,6)
 box((2.233,.632*s,.603),(.094,.422,.118),chrome,3,.026)
 box((2.275,.629*s,.63),(.021,.373,.034),bone,3,.01)
 box((-2.312,.625*s,.719),(.063,.458,.115),'C32112',3,.018)
box((2.313,0,.477),(.049,.836,.26),ink,5,.021)
for i in range(9):box((2.341,i*.09-.36,.48),(.01,.018,.23),iron,1)
end()
begin('Strider')
chassis([(-2.23,.884,.009,.488),(-1.53,1.041,-.104,.49),(1.21,.932,-.06,.503),(2.14,.672,.23,.642),(2.66,.072,.582,.72)],fog,0)
box((0,0,.476),(3.834,1.383,.105),plate)
for s in (-1,1):
 pipe((-2.413,.93*s,.545),(1.23,.93*s,.572),.239,ink,5,18)
 pipe((1.23,.93*s,.572),(2.64,0,.749),.239,charcoal,5,18,.165)
 for x in [-1.96,-1.14,.24,1.03]:
  pipe((x,.93*s,.553),(x+.081,.93*s,.552),.248,clay,5,18)
 pipe((-1.737,s*.78,.713),(-1.737,s*.78,1.731),.044,plate)
 box((-.37,.419*s,.703),(.677,.415,.338),ink,5,.047)
pipe((-1.737,-.78,1.73),(-1.737,.78,1.73),.044,plate)
box((-2.401,0,.424),(.441,.472,1.042),charcoal,1,.104)
box((.627,0,.772),(.512,.71,.566),bone,0,.057)
box((.636,0,1.167),(.053,.699,.342),visor,3,.019,-.28)
end()

begin('Hall')
for s in [-1,1]:
 box((s*8,0,2.77),(.28,24,5.54),'58696F',1)
 for a in [-1,1]:
  box((a*5.5,s*12,2.77),(5.25,.29,5.54),'676F71',1)
 box((0,s*12,5.07),(5.9,.28,1.01),clay,1)
 box((4.13*s,0,6.824),(8.85,24.75,.326),plate,1,.04,.304*s)
 for k in range(13):
  box((s*8.171,2*k-12,2.77),(.212,.177,5.54),iron,1)
  box((s*8.17,2*k-11,4.19),(.07,1.81,1.48),visor,3)
end()
for i,c in enumerate([clay,'3E6376','74816F']):
 begin('Container'+str(i))
 box((0,0,1.3),(6.1,2.51,2.6),c)
 for s in (-1,1):
  for k in range(24):box((k*.25-2.87,s*1.25,1.3),(.111,.085,2.44),tint(c,.91))
  for y in [-.94,-.25,.25,.94]:pipe((3.074*s,y,.12),(3.074*s,y,2.49),.026,iron,1,6)
  for z in [.12,2.46]:box((0,1.273*s,z),(6.151,.087,.105),tint(c,.8))
  box((1,1.297*s,1.733),(1.4,.02,.19),bone)
 end()
for k in range(3):
 begin('Pine'+str(k))
 pipe((0,0,-.4),(0,0,9),.256,'534236',4,8,.039)
 for j in range(7):
  H=1.35+j*1.02;R=2.4-j*.225
  c=['254837','406043','5B693D'][k]
  rows=[]
  for z,r in [(0,.84),(.31,1),(.9,.7),(3.39,.025)]:
   rows.append([(r*R*rr(.82,1.11)*cos(i*tau/12+j),r*R*rr(.82,1.11)*sin(i*tau/12+j),H+z+rr(-.44,.31)*r) for i in range(12)])
  loft(rows,tint(c,.71+j*.04),2)
 end()
begin('Stone');oval((0,0,.31),(1.56,1.322,1.241),'787469',4,8,4);end()
begin('Crate')
box((0,0,.292),(.926,.722,.598),olive,2,.024)
for sy in (-1,1):box((0,.22*sy,.295),(.945,.043,.624),charcoal,1,.01)
box((0,0,.604),(.218,.216,.023),gold,0)
end()
begin('Medic')
box((0,0,.118),(.317,.48,.231),clay,2,.039)
for s in [(.248,.059,.01),(.06,.254,.01)]:box((0,0,.238),s,bone)
end()
begin('Fuel')
pipe((0,0,0),(0,0,.174),.048,blue,1,18)
pipe((0,0,.167),(0,0,.178),.048,chrome,1,18)
pipe((0,0,.076),(0,0,.112),.049,gold,1,18);end()
begin('Bridge')
box((0,0,-.361),(26,9,.68),'676966',4)
for s in (-1,1):
 box((0,4.4*s,.483),(26,.29,.97),iron)
 box((0,3.82*s,.008),(26,.109,.012),bone)
 for x in [-8,8]:box((x,2*s,-4),(1.98,1.35,8),plate)
end()
begin('Tracked')
box((0,0,1.143),(6.39,3.172,1.31),olive,1,.296)
for s in (-1,1):
 box((-.04,s*1.613,.586),(6.271,.682,1.104),charcoal,5,.281)
 for j in range(7):
  side(-2.52+j*.831,s*1.898,.541,.173,.408,olive)
  side(-2.52+j*.831,s*1.986,.541,.073,.197,plate)
 for j in range(19):box((-2.91+j*.319,s*1.63,1.139),(.238,.723,.043),ink)
box((-.503,0,1.991),(3.276,2.471,.923),web if 'web' in globals() else olive,1,.315)
pipe((1,0,2.123),(5.972,0,2.391),.137,olive,1,14,.092)
for x in [1.46,2.268,3.786,5.75]:pipe((x,0,2.064+x*.054),(x+.128,0,2.075+x*.054),.151,plate,1,14)
end()
# Single collection with editable source meshes. Binary retains split normals and face colours.
lib=bpy.data.collections.new('KÜL HATTI  /  Model arşivi');scene.collection.children.link(lib)
lib.hide_render=True;lib.hide_viewport=True
catalog={}
def put(collection,n,p=(0,0,0),rot=(0,0,0),parent=None,tag=None):
 obj=bpy.data.objects.new(tag or n,assets.get(n))
 collection.objects.link(obj);obj.parent=parent;obj.location=p;obj.rotation_euler=rot
 return obj
def q8(q):return min(255,max(0,round(q*255)))
def pack(name,m):
 m.calc_loop_triangles()
 attr=m.color_attributes['Albedo'];normals=m.corner_normals
 dedup={};idx=[]
 for t in m.loop_triangles:
  for j in [0,2,1]:
   k=t.loops[j];v=m.vertices[t.vertices[j]].co;no=normals[k].vector
   c=attr.data[k].color_srgb
   record=struct.pack('<3f3b4B',v.x*100,v.y*100,v.z*100,*[round(a*127)for a in no],*[q8(x)for x in c[:3]],m.polygons[t.polygon_index].material_index)
   idx.append(dedup.setdefault(record,len(dedup)))
 assert len(dedup)<65534,(name,len(dedup))
 catalog[name]=[len(dedup),len(idx)//3]
 return struct.pack('<24sII',name.encode(),len(dedup),len(idx))+b''.join(dedup)+struct.pack('<%dH'%len(idx),*idx)
with (OUT/'Kit.khm').open('wb') as f:
 f.write(struct.pack('<4sI',b'KHM7',len(assets)))
 for i,(name,m) in enumerate(assets.items()):
  f.write(pack(name,m));put(lib,name,((i//8)*37,(i%8)*35,0))
(ROOT/'Design/Geometry.json').write_text(json.dumps(catalog,indent=2))
print('Geometry',len(assets),sum(x[1] for x in catalog.values()),flush=True)
stage=bpy.data.collections.new('01   /   KIYI TİMİ');scene.collection.children.link(stage)
def operatorPose(loc,i,yaw=0,gunIndex=0):
 root=put(stage,'Kadro '+str(i),loc,(0,0,yaw));b=put(stage,'Body'+str(i),(0,0,.915),(0,.065,0),root)
 put(stage,'Head'+str(i),(.021,0,.518),(0,-.022,-.09),b)
 for s in (-1,1):
  a=.13*s+.067
  leg=put(stage,'Thigh'+str(i),(0,.108*s,.921),(s*.107,a,0),root)
  put(stage,'Boot'+str(i),(0,0,-.426),(s*.031,.12,-s*.137),leg)
 # Orient upper and lower arm along measured shoulder-elbow and elbow-grip segments.
 def joint(name,start,end):
  a,b=Vector(start),Vector(end);o=put(stage,name+str(i),a,parent=root)
  o.rotation_mode='QUATERNION';o.rotation_quaternion=(b-a).to_track_quat('-Z','Y')
  o.scale.z=(b-a).length/.31
 for s in (-1,1):
  shoulder=(.052,.22*s,1.329)
  elbow=(.194,.337*s,1.077) if s==1 else (.258,-.285,1.08)
  wrist=(.339,.155,1.212)if s==1 else (.578,-.086,1.178)
  joint('Arm',shoulder,elbow);joint('Glove',elbow,wrist)
 gun=put(stage,guns[gunIndex],(.346,.15,1.264),(0,.351,-.784),root)
 if gunIndex not in (6,8):put(stage,'Scope4',(.06,0,.1),parent=gun)
 return root
operatorPose((1.53,-.87,0),0,.15,0)
operatorPose((.58,-2.44,0),1,.48,4)
operatorPose((.33,.244,0),2,-.14,2)
operatorPose((-.225,1.42,0),3,.177,3)
put(stage,'Rover',(-2.12,-2.749,0),(0,0,.08))
put(stage,'Enduro',(1.35,1.93,0),(0,0,-.68))
put(stage,'Sedan',(-2.33,3.41,0),(0,0,-.73))
put(stage,'DockCrane',(-37,-3,.001),(0,0,.34))
put(stage,'Hall',(-28,-18,0),(0,0,.11))
for k in (0,1,2,5,6,7,8,9,10):
 for h in range(2 if k%3 else 1):put(stage,'Container'+str((k+h)%3),(-14+k*.151,3.85*k-17,2.6*h),(0,0,.25))
for k in range(19):put(stage,'Pine'+str(k%3),(-34+rr(-5,5),rr(-35,35),0))
put(stage,'Atlas',(-102,9,14),(.092,-.062,-.909))
for k in range(4):put(stage,'Crate',(-.13*k-1.3,2.5+k*.84,0))
def deck():
 m=bpy.data.meshes.new('Basalt')
 m.from_pydata([(-400,-400,-.005),(400,-400,-.005),(400,400,-.005),(-400,400,-.005)],[],[(0,1,2,3)])
 obj=bpy.data.objects.new('Rıhtım',m);stage.objects.link(obj)
 mat=bpy.data.materials.new('Islak asfalt');mat.use_nodes=True;m.materials.append(mat)
 n=mat.node_tree.nodes;link=mat.node_tree.links.new;bs=n.get('Principled BSDF')
 tc=n.new('ShaderNodeTexCoord');noise=n.new('ShaderNodeTexNoise');noise.inputs['Scale'].default_value=7.9;noise.inputs['Detail'].default_value=7
 link(tc.outputs['Object'],noise.inputs['Vector']);b=n.new('ShaderNodeBump');b.inputs['Strength'].default_value=.5;b.inputs['Distance'].default_value=.068;link(noise.outputs[0],b.inputs['Height']);link(b.outputs[0],bs.inputs['Normal'])
 ramps=n.new('ShaderNodeValToRGB');ramps.color_ramp.elements[0].color=(.027,.032,.038,1);ramps.color_ramp.elements[1].color=(.124,.14,.154,1)
 link(noise.outputs[0],ramps.inputs[0]);link(ramps.outputs[0],bs.inputs['Base Color'])
 bs.inputs['Roughness'].default_value=.41
deck()
def aim(ob,target):ob.rotation_euler=(Vector(target)-ob.location).to_track_quat('-Z','Y').to_euler()
def cam(name,pos,target,lens):
 d=bpy.data.cameras.new(name);d.lens=lens;ob=bpy.data.objects.new(name,d);stage.objects.link(ob);ob.location=pos;aim(ob,target)
 return ob
scene.camera=cam('Kıyı / 35 mm',(6.57,.61,1.068),(.41,-.13,1.18),36)
def lamp(name,pos,color,energy,size,target=(0,0,1),kind='AREA'):
 data=bpy.data.lights.new(name,kind);data.energy=energy;data.color=color
 if kind=='AREA':data.shape='DISK';data.size=size
 if kind=='SUN':data.angle=.082
 o=bpy.data.objects.new(name,data);stage.objects.link(o);o.location=pos;aim(o,target)
lamp('Gün doğumu',(-6,-8,5),(1,.702,.411),2.4,0,kind='SUN')
lamp('Softbox',(4,-4,5),(1,.89,.692),275,5)
lamp('Soğuk ışık',(2,4,4),(.56,.802,1),370,3)
scene.world=bpy.data.worlds.new('Kıyı');scene.world.use_nodes=True
world=scene.world.node_tree;sky=world.nodes.new('ShaderNodeTexSky');sky.sky_type='NISHITA';sky.sun_elevation=.205;sky.sun_rotation=2.285;sky.altitude=240;sky.air_density=1.315;sky.dust_density=1.575
world.links.new(sky.outputs[0],world.nodes.get('Background').inputs[0]);world.nodes.get('Background').inputs['Strength'].default_value=.135
scene.render.engine='CYCLES';scene.cycles.samples=48;scene.cycles.use_denoising=False;scene.cycles.max_bounces=3
scene.render.resolution_x=1600;scene.render.resolution_y=900;scene.render.resolution_percentage=100
scene.view_settings.look='AgX - Medium High Contrast'
scene.render.image_settings.file_format='PNG';scene.render.filepath='//Kiyi.png'
if os.getenv('KH_REGIONS'):exec((ROOT/'Art/Source/Worlds.py').read_text(encoding='utf-8'))
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/'Art'/'Kul-Hatti-V7-Atolye.blend'),compress=True)

