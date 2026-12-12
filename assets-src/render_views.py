"""Generate site assets from the model with a C++17 compiler and Pillow."""
from pathlib import Path
from sys import argv
from subprocess import run
from tempfile import TemporaryDirectory
from PIL import Image
root=Path('server/src/main/resources/static/views')
root.mkdir(parents=True,exist_ok=True)
views=[
 ('studio',1680,1036,32,.16,-1.47,1.43,.78,-.108,.96,'studio'),
 ('hall27',990,940,19,-2.62,.08,1.51,2.95,-.14,.94,'studio'),
 ('bath27',990,940,19,-2.77,.76,1.44,.085,-.23,.99,'studio'),
 ('niche',1100,920,20,.48,-.48,1.48,-.39,-.21,.83,'studio'),
 ('balcony',1060,880,20,3.04,-.31,1.52,1.40,-.13,.97,'studio'),
 ('kitchen27',1060,1040,20,1.39,.24,1.46,3.35,-.18,.98,'studio'),
 ('living',1920,1180,46,.3,-.55,1.31,2.26,-.072,.98),
 ('bedroom',1200,1000,30,.02,.51,1.41,.84,-.082,.98),
 ('kitchen',900,1200,26,1.14,-.50,1.40,3.8,-.091,.63),
 ('detail',900,1200,28,2.78,-.60,1.29,2.99,-.21,.51),
 ('bath',940,1120,27,-2.36,.71,1.56,-.39,-.15,.62),
 ('hall',940,1120,27,-2.31,-.42,1.54,3.49,-.13,.63)]
for i,(x,y) in enumerate([(-2.75,-1.62),(.78,-1.69),(.18,.93),(-2.69,1.39)]):
 views.append(('room-'+str(i),3072,1536,23,x,y,1.51,0,0,0))
for i,(x,y) in enumerate([(-2.66,-.91),(.98,-.53),(.02,.48),(-2.79,1.02),(4.36,-.38)]):
 views.append(('room-'+str(4+i),2560,1280,17,x,y,1.52,0,0,0,'studio'))
with TemporaryDirectory() as work:
 tool=Path(work)/'render'
 run(['c++','-std=c++17','-O3','-ffast-math','assets-src/render.cpp','-o',tool],check=True)
 for name,*args in views:
  if "--studio" in argv and args[-1]!="studio":continue
  if '--details' in argv and name not in ('hall27','bath27'):continue
  print(name,flush=True)
  run([tool,str(Path(work)/name),*map(str,args)],check=True)
  Image.open(Path(work)/(name+'.ppm')).save(root/(name+'.jpg'),quality=92,optimize=True)
  if name.startswith('room-'):
   Image.open(Path(work)/(name+'.pgm')).save(root/(name+'.png'),optimize=True)
