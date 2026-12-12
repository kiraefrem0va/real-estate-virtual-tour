"""Общая геометрия для ApartmentTour и визуализации. Запуск из корня проекта."""
from math import sin,cos,pi,atan2,hypot,acos
from pathlib import Path
import random
random.seed(17)
materials=[]
def mat(name,rgb,noise=0,emit=0,metal=0):
 materials.append((name,rgb,noise,emit,metal))
 return len(materials)-1
plaster=mat('Chalk',(.79,.72,.62),28);milk=mat('Linen',(.84,.80,.71),68)
cream=mat('Boucle',(.68,.57,.45),75);oak=mat('Natural oak',(.37,.218,.113),4)
walnut=mat('Walnut',(.143,.063,.029),3);ink=mat('Black bronze',(.028,.024,.021),0,0,.33)
gold=mat('Brass',(.50,.29,.12),0,0,.64);terracotta=mat('Clay',(.48,.16,.07),22)
olive=mat('Olive',(.105,.156,.085),42);rug=mat('Wool',(.48,.407,.323),120)
stone=mat('Stone',(.59,.53,.45),13);glass=mat('Day',(.8,.9,1),0,3.8)
warm=mat('Pearl', (1,.68,.39),0,4)
slate=mat('Charcoal',(.105,.115,.126),12)
floors=[mat('Light',(.62,.49,.35),3),oak,slate]
geo=[];tiles=[]
def shape(tag,loc,dims,m,bev=0,ang=(0,0,0),zone=-1):
 rgb=materials[m][1]
 geo.append([tag,*loc,*dims,*ang,*rgb,zone,m,bev])
def box(x,y,z,a,b,c,m,bv=.008,**kw):return shape('box',(x,y,z),(a,b,c),m,bv,**kw)
def roundel(x,y,z,w,h,m):return shape('cyl',(x,y,z),(w,w,h),m,min(w,h,.06)*.23)
def bulb(x,y,z,r,m):return shape('orb',(x,y,z),(r,r,r),m)
def pendant(x,y,z,r):
 roundel(x,y,(2.81+z)/2,.014,2.81-z,ink);roundel(x,y,z+.08,.075,.14,gold);bulb(x,y,z,r,warm)
def art(x,y,z,w,h,sign=1):
 box(x,y,z,w,.045,h,walnut)
 box(x,y+.028*sign,z,w-.055,.015,h-.055,milk)
 shape('cyl',(x-.08*w,y+.042*sign,z+.12*h),(.51*w,.51*w,.01),terracotta,.001,(pi/2,0,0))
 box(x+.14*w,y+.05*sign,z-.16*h,w*.4,.014,h*.36,olive,.006)
 box(x-.17*w,y+.055*sign,z-.25*h,w*.23,.01,h*.16,ink)
def plant(x,y,z,s):
 roundel(x,y,z+.15*s,.33*s,.3*s,stone)
 for i in range(13):
  a=i*2.39;r=(.15+random.random()*.15)*s;h=(.6+random.random()*.69)*s
  q=(x+cos(a)*r,y+sin(a)*r,z+h)
  length=hypot(r,h-.18*s)
  shape('cyl',(x+cos(a)*r/2,y+sin(a)*r/2,z+(h+.18*s)/2),(.009*s,.009*s,length),olive,0,(0,acos((h-.18*s)/length),a))
  shape('orb',q,(.105*s,.055*s,.36*s),olive,0,(.53,a*.13,a))
# Y положителен к спальне. План 9 x 7 м.
for zone,(x0,y0,width) in enumerate([(-4.5,-3.5,3),(-1.5,-3.5,6),(-1.5,0,6),(-4.5,0,3)]):
 for k in range(14):
  x=x0;off=(k%3)*.52
  while x<x0+width-.001:
   length=min(x0+width-x,1.9-off);off=0
   box(x+length/2,y0+.125+.25*k,-.05,length-.002,.248,.1,floors[0],.001,zone=zone)
   x+=length
box(0,0,2.86,9,7,.12,plaster)
for x in [-4.5,4.5]:box(x,0,1.4,.10,7,2.8,plaster)
for y in [-3.5,3.5]:
 box(0,y,1.4,9,.10,2.8,plaster);box(0,y*.981,.055,9,.042,.11,milk)
for y in [-3,-.45,.45,3]:box(-1.5,y,1.4,.11,.90,2.8,plaster)
for x,w in [(-4,1),(-1.8,1.2),(2.7,3.6)]:box(x,0,1.4,w,.11,2.8,plaster)
for y in [-1.72,1.72]:box(-1.5,y,2.55,.12,1.72,.5,plaster)
for x,w in [(-2.95,1.13),(-.15,2.1)]:box(x,0,2.55,w,.11,.5,plaster)
for y in [-1.72,1.72]:
 box(4.41,y,1.42,.04,2.90,2.59,glass)
 for dy in [-1.46,-.49,.49,1.46]:box(4.35,y+dy,1.42,.09,.04,2.66,ink)
 for z in [.13,2.34,2.72]:box(4.35,y,z,.09,2.94,.04,ink)
 for side in [-1,1]:
  for i in range(10):
   box(4.21+.047*cos(i*1.7),y+side*(1.12+i*.046),1.415,.12,.072,2.78,cream,.033)

# Гостиная
box(2.23,-1.84,.018,2.8,2.05,.034,rug,.016)
box(2.32,-3.00,.21,2.62,.89,.34,cream,.125)
box(2.32,-3.29,.53,2.62,.29,.78,cream,.13)
for x in [1.12,3.52]:box(x,-2.99,.40,.25,.92,.6,cream,.11)
for x in [1.64,2.34,3.04]:box(x,-2.89,.43,.715,.74,.18,milk,.087)
for x,m,ang in [(1.4,olive,.16),(1.78,cream,-.15),(3.16,terracotta,-.18)]:
 box(x,-3.06,.72,.49,.23,.49,m,.112,ang=(-.24,ang,0))
art(2.35,-3.40,1.79,1.08,1.3)
roundel(2.46,-1.66,.196,.53,.34,walnut);roundel(2.46,-1.66,.395,.97,.075,stone)
roundel(2.72,-1.12,.17,.27,.325,walnut);roundel(2.72,-1.12,.335,.54,.055,oak)
box(2.30,-1.70,.454,.31,.23,.046,ink);box(2.30,-1.70,.485,.32,.225,.03,milk)
roundel(2.62,-1.55,.553,.173,.25,terracotta);roundel(2.62,-1.55,.69,.085,.075,terracotta)
plant(3.83,-.44,0,1.32)
for dx in range(19):box(.60+dx*.043,-3.38,1.4,.029,.10,2.8,oak,.004)
for x,z,r in [(3.14,2.04,.255),(3.43,1.82,.20),(3.39,2.28,.17)]:pendant(x,-1.91,z,r)
# Кухня вдоль внутренней стены, шкафы и стол
for i in range(5):
 x=-1.24+.45*i
 box(x,-3.10,.44,.446,.66,.88,walnut)
 box(x,-3.10,2.21,.446,.64,1.14,oak)
box(-.34,-3.08,.912,2.25,.72,.065,stone);box(-.34,-3.407,1.28,2.25,.06,.71,stone)
box(-.34,-3.11,1.63,2.19,.035,.02,warm)
box(-.72,-3.10,.949,.49,.38,.02,ink)
box(-.30,-1.75,.43,.64,1.42,.86,walnut)
box(-.30,-1.75,.89,.83,1.58,.075,stone)
for y in [-1.37,-2.08]:
 roundel(.40,y,.32,.06,.62,ink);roundel(.40,y,.64,.36,.065,oak);roundel(.40,y,.045,.31,.045,ink)
pendant(-.30,-1.66,1.99,.32)
for x in [1.3,1.88,2.46,3.04,3.62]:box(x,-.25,.28,.572,.35,.30,oak)
box(2.5,-.10,1.32,1.76,.08,.99,ink)
# Спальня
box(2.19,1.85,.017,2.97,2.72,.03,rug)
for i in range(39):box(.62+i*.08,3.39,1.4,.058,.103,2.8,walnut)
box(2.14,3.19,.7,2.12,.18,1.38,cream,.082)
box(2.14,2.16,.25,1.98,2.16,.44,walnut,.07);box(2.14,2.16,.545,1.94,2.13,.33,milk,.14)
box(2.14,1.87,.69,2.05,1.61,.21,milk,.10)
box(2.14,1.47,.807,2.07,.6,.078,olive,.036)
for x in [1.66,2.62]:
 box(x,2.85,.88,.86,.48,.29,cream,.13,ang=(.36,0,0))
 box(x,2.60,.854,.73,.38,.22,milk,.10)
for x in [.69,3.59]:
 roundel(x,2.84,.287,.61,.56,oak)
 pendant(x,2.82,1.37,.28)
art(2.16,3.30,1.99,.89,.92,-1)
plant(3.72,.58,0,1.21)
for y in [.34,.89,2.54,3.09]:box(-1.12,y,1.39,.65,.543,2.78,oak)
# Прихожая и санузел
for x in [-4.12,-3.56,-3,-2.44,-1.88]:box(x,-3.21,1.39,.55,.44,2.78,oak)
box(-4.24,-1.7,.45,.39,1.66,.18,walnut)
box(-4.23,-1.7,.61,.42,1.64,.15,cream,.068)
art(-2.94,-2.955,1.6,.89,1.33)
plant(-1.91,-2.71,0,.96);pendant(-3.78,-1.22,2.11,.34)
for x in [-4.12,-3.56,-3,-2.44,-1.88]:box(x,3.40,1.4,.554,.061,2.8,stone)
box(-3.18,3,.52,1.85,.74,.53,walnut);box(-3.18,3,.814,1.9,.76,.081,milk)
roundel(-3.18,2.99,.929,.47,.151,milk)
shape('cyl',(-3.18,3.34,1.73),(1.12,1.12,.056),gold,.007,(pi/2,0,0))
shape('cyl',(-3.18,3.29,1.73),(1.06,1.06,.048),slate,.007,(pi/2,0,0))
pendant(-3.99,2.94,1.72,.23);plant(-2.5,3,.86,.43)
box(-4.04,1.08,.29,.78,1.73,.54,milk,.14);box(-4.04,1.08,.54,.61,1.53,.08,stone,.04)

out=Path('unreal/ApartmentTour/Content/Tour')
out.mkdir(exist_ok=True,parents=True)
with (out/'interior.csv').open('w') as stream:
 for row in geo:print(*[round(k,6) if isinstance(k,float) else k for k in row],sep=',',file=stream)

# К-27. Отдельная студия 6 × 4,6 м. Простые формы, камень и тёмное дерево.
geo.clear()
ash=mat('Ash',(.23,.218,.193),4)
fog=mat('Fog',(.46,.48,.495),45)
for row in range(20):
 for col in range(4):
  box(-2.25+col*1.5,-2.185+row*.23,-.05,1.497,.228,.1,floors[0],.001,zone=0)
box(0,0,2.86,6,4.6,.12,plaster)
for x in [-3.,3.]:box(x,0,1.4,.1,4.6,2.8,plaster)
for y in [-2.30,2.30]:
 box(0,y,1.4,6,.1,2.8,plaster)
 box(0,y*.973,.056,5.9,.026,.11,ash)
box(2.91,0,1.45,.04,4.12,2.52,glass)
for y in [-2.06,-1.03,0,1.03,2.06]:box(2.858,y,1.45,.081,.038,2.6,ink)
for z in [.18,2.3,2.72]:box(2.85,0,z,.08,4.16,.045,ink)
for i in range(8):
 for s in [-1,1]:box(2.715+.05*cos(i),s*(1.72+i*.06),1.4,.12,.084,2.79,fog,.04)
# Диван, подушки и низкий стол из камня
box(.76,1.71,.19,2.89,.94,.33,ink,.09)
box(.76,2.027,.61,2.89,.31,.76,slate,.123)
for x in [-.58,2.1]:box(x,1.69,.448,.24,1.01,.57,slate,.106)
for x in [.13,1.39]:box(x,1.58,.42,1.26,.84,.21,slate,.09)
for x in [-.16,1.72]:box(x,1.75,.71,.52,.245,.47,fog,.11,ang=(.18,.08,0))
box(.76,.55,.013,3.04,2.35,.025,rug,.01)
box(.72,.34,.18,1.24,.71,.32,stone,.03)
box(.53,.4,.36,.33,.24,.046,ink);roundel(1.02,.16,.46,.14,.24,ash)
# Монохромный триптих
for i in range(3):
 x=-.03+.77*i
 box(x,2.183,1.79,.67,.06,1.26,ink)
 box(x,2.14,1.79,.63,.04,1.22,milk)
 box(x,2.10,1.74+.13*(i%2),.36,.03,.69,ash if i!=1 else slate)
for i in range(5):
 x=-2.68+i*.525
 box(x,-1.905,.45,.52,.67,.89,ash)
 box(x,-2.01,2.19,.52,.44,1.16,fog)
box(-1.63,-1.91,.934,2.64,.72,.07,stone)
box(-1.63,-2.19,1.29,2.60,.05,.64,ink)
box(-1.63,-2.14,1.598,2.59,.04,.019,warm)
for x in [-2.68,-2.17,-1.66]:box(x,1.88,1.4,.505,.64,2.78,ash)
box(.96,-2.16,1.29,1.69,.08,.95,ink)
box(.96,-2.0,.38,2.43,.44,.30,ash)
pendant(-.30,1.48,1.6,.32)
plant(2.28,-1.47,0,1.26)
with (out/'studio.csv').open('w') as stream:
 for row in geo:print(*[round(k,6) if isinstance(k,float) else k for k in row],sep=',',file=stream)

# Статические копии читаются браузером при переходе из панорамного режима к ходьбе.
from shutil import copyfile
for filename in ('interior.csv','studio.csv'):
 copyfile(out/filename,Path('server/src/main/resources/static/views')/filename)
