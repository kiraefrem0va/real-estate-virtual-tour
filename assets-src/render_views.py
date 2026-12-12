"""Generate site assets from the model with a C++17 compiler and Pillow."""
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory
from PIL import Image
root=Path('server/src/main/resources/static/views')
root.mkdir(parents=True,exist_ok=True)
views=[
 ('studio',1640,1010,38,-1.74,-.99,1.42,.84,-.09,.92,'studio'),
 ('room-4',3072,1536,23,-1.58,-.54,1.51,0,0,0,'studio'),
 ('living',1920,1180,46,.3,-.55,1.31,2.26,-.072,.98),
 ('bedroom',1200,1000,30,.02,.51,1.41,.84,-.082,.98),
 ('kitchen',900,1200,26,1.14,-.50,1.40,3.8,-.091,.63),
 ('detail',900,1200,28,2.78,-.60,1.29,2.99,-.21,.51),
 ('bath',940,1120,27,-2.36,.71,1.56,-.39,-.15,.62),
 ('hall',940,1120,27,-2.31,-.42,1.54,3.49,-.13,.63)]
for i,(x,y) in enumerate([(-2.75,-1.62),(.78,-1.69),(.18,.93),(-2.69,1.39)]):
 views.append(('room-'+str(i),3072,1536,23,x,y,1.51,0,0,0))
with TemporaryDirectory() as work:
 tool=Path(work)/'render'
 run(['c++','-std=c++17','-O3','-ffast-math','assets-src/render.cpp','-o',tool],check=True)
 for name,*args in views:
  print(name,flush=True)
  run([tool,str(Path(work)/name),*map(str,args)],check=True)
  Image.open(Path(work)/(name+'.ppm')).save(root/(name+'.jpg'),quality=92,optimize=True)
  if name.startswith('room-'):
   Image.open(Path(work)/(name+'.pgm')).save(root/(name+'.png'),optimize=True)
