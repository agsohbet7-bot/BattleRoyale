"""Run inside Foundry.py, after the operator stage is complete."""
def world_map(idx):
 title=['Kuzey Kıyısı','Taşlı Koy'][idx]
 level=bpy.data.scenes.new(title)
 level.world=scene.world
 level.render.engine='CYCLES';level.cycles.use_denoising=False;level.cycles.samples=12
 level.render.resolution_x=level.render.resolution_y=1280
 level.render.resolution_percentage=100
 groups={}
 for key,label in zip(('Field','Garage','Supply','Signs'),('Binalar ve çevre','Araçlar','Sandıklar','Yer adları')):
  groups[key]=bpy.data.collections.new(title+' • '+label)
  level.collection.children.link(groups[key])
 def surface(label,points,faces,color):
  geo=bpy.data.meshes.new(label);geo.from_pydata(points,[],faces);geo.update()
  obj=bpy.data.objects.new(label,geo);level.collection.objects.link(obj)
  material=bpy.data.materials.new(label);material.diffuse_color=(*color,1);geo.materials.append(material)
  return obj
 with open(Path(os.environ['KH_REGIONS'])/f'Map{idx}.txt') as stream:
  radius,n=stream.readline().split();radius=float(radius);n=int(n);edge=2*radius/n
  verts=[];faces=[]
  for j in range(n+1):
   for i,value in enumerate(stream.readline().split()):
    a=len(verts);verts.append((edge*i-radius,edge*j-radius,float(value)))
    if i and j:faces.append((a-n-2,a-n-1,a,a-1))
  ground=surface('Yamaçlar',verts,faces,(.134,.19,.086))
  for poly in ground.data.polygons:poly.use_smooth=True
  coords=[(-1,-1),(1,-1),(1,1),(-1,1)]
  surface('Su',[(x*radius,y*radius,0) for x,y in coords],[(0,1,2,3)],(.025,.137,.211))
  for line in stream:
   kind,name,x,y,z,scale=line.split();x,y,z,scale=map(float,(x,y,z,scale))
   if kind=='Signs':
    text=bpy.data.curves.new('Bölge','FONT')
    text.body=['PİST','DIŞ LİMAN','FENER','KARAKOL','DOKUMA','SEDİR','BATI KÖY','GEÇİT','ÇİFTLİK'][int(name)]
    text.align_x='CENTER';text.size=radius*.035
    obj=bpy.data.objects.new(text.body,text);groups[kind].objects.link(obj);obj.location=(x,y,z);obj.rotation_euler.z=-pi/2
    for u,v in [(95,4),(4,95)]:
     surface('Cadde',[(x+a*u,y+b*v,1.285)for a,b in coords],[(0,1,2,3)],(.085,.082,.075))
   else:
    obj=put(groups[kind],name,(x,y,z));obj.scale=(scale,)*3
 camdata=bpy.data.cameras.new(title);camdata.type='ORTHO';camdata.ortho_scale=radius*2.07;camdata.clip_end=16000
 eye=bpy.data.objects.new('Harita • '+title,camdata);level.collection.objects.link(eye);eye.location=(0,0,4900);eye.rotation_euler.z=-pi/2;level.camera=eye
 light=bpy.data.lights.new(title,'SUN');light.energy=2.7
 sun=bpy.data.objects.new('Güneş',light);level.collection.objects.link(sun);sun.rotation_euler=(.55,.33,.8)
 level.render.filepath=f'//Harita-{idx}.png'
 print('Scene:',title,len(level.objects))
scene.name='01 • Liman'
for index in (0,1):world_map(index)
