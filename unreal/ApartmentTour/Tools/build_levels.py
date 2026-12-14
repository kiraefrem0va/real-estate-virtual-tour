"""Импорт геометрии К-12 и К-27 в обычные уровни UE 5.8. Только для пустого каталога."""
import csv
from math import degrees
from pathlib import Path
import unreal as ue

ROOT = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_content_dir()))
if (not (ROOT.parent/'TourMaps.uproject').is_file() or (ROOT/'TourMaterials').exists()
        or any((ROOT/'Maps'/(name+'.umap')).exists() for name in ('Apartment_K12','Studio_K27'))):
    raise RuntimeError('Нужен отдельный пустой проект TourMaps без готовых карт и TourMaterials. См. README.md.')
ACTORS = ue.get_editor_subsystem(ue.EditorActorSubsystem)
ASSETS = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
SAVE = ue.EditorLoadingAndSavingUtils
BASIC = '/Engine/BasicShapes/'
MESH = {key:ue.load_asset(BASIC+name) for key,name in [('box','Cube'),('orb','Sphere'),('cyl','Cylinder')]}
BASE = ue.load_asset(BASIC+'BasicShapeMaterial')
MATS = {}
MAPS = ['Apartment_K12','Studio_K27']
NODES = [[(-275,-162),(78,-169),(18,93),(-269,139)],
         [(-266,-91),(98,-53),(2,48),(-279,102),(436,-38)]]
FLOORS = [[(-300,-175,300,350),(150,-175,600,350),(150,175,600,350),(-300,175,300,350)],
          [(-272.5,-117.5,215,325),(222.5,0,315,560),(-50,152.5,230,255),(-272.5,162.5,215,235),(450,0,140,280)]]
PANELS = [[(-444,-175,1,333),(-300,-344,286,1),(150,-344,586,1),(268,-6,350,1),
           (150,344,586,1),(268,6,350,1),(-444,175,1,333),(-300,344,286,1)],
          [(-374,-116,1,318),(-272,-274,204,1),(106,-274,535,1),(220,274,535,1),
           (-159,150,1,248),(-47,274,223,1),(-374,162,1,221),(-171,162,1,221),
           (450,-135,139,1),(450,135,139,1)]]
# Начальные номера строк в двух исходных CSV. Нумерация не участвует в расчёте столкновений.
GROUPS = [
 {177:'Конструкции/Стены',195:'Конструкции/Окна',251:'Гостиная/Ковёр',252:'Гостиная/Диван',
  262:'Гостиная/Панно',267:'Гостиная/Столики',275:'Гостиная/Растение',302:'Гостиная/Рейки',
  321:'Гостиная/Подвесы',330:'Кухня/Гарнитур',344:'Кухня/Остров',346:'Кухня/Стулья',352:'Кухня/Подвес',
  355:'Гостиная/Телевизор',361:'Спальня/Ковёр',362:'Спальня/Рейки',401:'Спальня/Кровать',
  410:'Спальня/Тумбы',418:'Спальня/Картина',423:'Спальня/Растение',450:'Спальня/Шкаф',
  454:'Прихожая/Шкаф',459:'Прихожая/Скамья',461:'Прихожая/Картина',466:'Прихожая/Декор',
  496:'Санузел/Стена',501:'Санузел/Тумба',504:'Санузел/Зеркало',506:'Санузел/Декор',536:'Санузел/Ванна'},
 {74:'Конструкции/Стены',86:'Прихожая/Дверь',89:'Прихожая/Шкаф',93:'Прихожая/Консоль',
  96:'Прихожая/Подвес',99:'Санузел/Душ',108:'Санузел/Тумба',113:'Санузел/Сантехника',
  119:'Кухня/Гарнитур',140:'Кухня/Стол',142:'Кухня/Стулья',146:'Кухня/Подвес',
  149:'Спальная зона/Рейки',163:'Спальная зона/Кровать',170:'Спальная зона/Подвес',
  173:'Гостиная/Диван',181:'Гостиная/Ковёр',182:'Гостиная/Столик',184:'Гостиная/Картины',
  193:'Гостиная/Растение',220:'Конструкции/Окна',245:'Балкон/Ограждение',269:'Балкон/Растение',296:'Окружение/Город'}]

def ensure(value, msg):
    if not value:
        raise RuntimeError(msg)
    return value

def material(color):
    rgb = tuple(color)
    if rgb not in MATS:
        key = 'MI_Tour_' + '_'.join(str(round(c*1000)) for c in rgb)
        m = ensure(TOOLS.create_asset(key,'/Game/TourMaterials',ue.MaterialInstanceConstant,
                                      ue.MaterialInstanceConstantFactoryNew()),key)
        ue.MaterialEditingLibrary.set_material_instance_parent(m,BASE)
        # В UE 5.8 setter обновляет параметр, но возвращает false даже при успехе.
        ue.MaterialEditingLibrary.set_material_instance_vector_parameter_value(m,'Color',ue.LinearColor(*rgb,1))
        value=ue.MaterialEditingLibrary.get_material_instance_vector_parameter_value(m,'Color')
        ensure(all(abs(a-b)<0.001 for a,b in zip(rgb,(value.r,value.g,value.b))),'Color '+key)
        ensure(ASSETS.save_loaded_asset(m,False),'save '+key)
        MATS[rgb]=m
    return MATS[rgb]

def actor(kind, xyz, name, folder, rot=None):
    obj=ensure(ACTORS.spawn_actor_from_class(kind,ue.Vector(*xyz),rot or ue.Rotator()),name)
    obj.set_actor_label(name)
    obj.set_folder_path(folder)
    return obj

def piece(name, folder, center, size, rgb, kind='box', angles=(0,0,0), tag='TourDecor'):
    x,y,z=angles
    obj=actor(ue.StaticMeshActor,center,name,folder,ue.Rotator(roll=-degrees(x),pitch=-degrees(y),yaw=degrees(z)))
    comp=obj.get_component_by_class(ue.StaticMeshComponent)
    comp.set_mobility(ue.ComponentMobility.MOVABLE)
    comp.set_static_mesh(MESH[kind])
    comp.set_material(0,material(rgb))
    comp.set_collision_enabled(ue.CollisionEnabled.NO_COLLISION)
    obj.set_actor_scale3d(ue.Vector(*(v/100 for v in size)))
    obj.set_editor_property('tags',[ue.Name(tag)])
    return obj

def light(i,pos,rgb,intensity,radius):
    obj=actor(ue.PointLight,pos,'Свет %02d'%i,'Освещение')
    c=obj.get_component_by_class(ue.PointLightComponent)
    c.set_mobility(ue.ComponentMobility.MOVABLE)
    c.set_light_color(ue.LinearColor(*rgb,1))
    c.set_intensity(intensity)
    c.set_attenuation_radius(radius)
    c.set_cast_shadows(False)

def create(k):
    world=ensure(SAVE.new_blank_map(False),'new world')
    name=MAPS[k]
    floor=(.71,.69,.65) if k else (.76,.72,.61)
    wall=(.83,.82,.79) if k else (.79,.72,.62)
    for i,(x,y,w,d) in enumerate(FLOORS[k]):
        piece('Пол %d'%i,'Покрытия/Пол',(x,y,-5),(w,d,10),floor,tag='TourFloor%d'%i)
    if k:
        piece('Пол кухни','Покрытия/Пол',(-50,-127.5,-5),(230,305,10),floor,tag='TourPanel1')
    for i,(x,y,w,d) in enumerate(PANELS[k]):
        h=108 if i>=8 else 279
        piece('Панель %d.%d'%(i//2,i%2+1),'Покрытия/Стены',(x,y,55 if i>=8 else 140),(w,d,h),wall,tag='TourPanel%d'%(i//2))
    for j in range(1,24 if k else 28):
        piece('Стык %02d'%j,'Покрытия/Стыки',(0,-280+23.333*j if k else -350+25*j,.02),
              (750 if k else 890,.12,.04),(.15,.115,.08))
    file=ROOT/'Tour'/('studio.csv' if k else 'interior.csv')
    folder='Конструкции/Прочее'
    parents={}
    with file.open(encoding='utf-8') as f:
        for i,row in enumerate(csv.reader(f),1):
            folder=GROUPS[k].get(i,folder)
            if int(row[13])>=0: continue
            p=list(map(float,row[1:]))
            mult={11:4,12:3,21:3}.get(int(p[13]),1)
            label=folder.split('/')[-1]
            obj=piece(label+' %03d'%i,folder,[v*100 for v in p[:3]],[v*100 for v in p[3:6]],
                      [v*mult for v in p[9:12]],row[0],p[6:9],'TourGeometry')
            # При выборе корневого элемента вся мебель перемещается вместе.
            if label in ('Диван','Кровать','Растение','Картина','Консоль','Скамья','Тумба','Остров','Стол','Зеркало'):
                if folder not in parents:
                    parents[folder]=obj
                    obj.set_actor_label(label+' (основа)')
                else:
                    keep=ue.AttachmentRule.KEEP_WORLD
                    obj.attach_to_actor(parents[folder],ue.Name('None'),keep,keep,keep,False)
    for i,(x,y) in enumerate(NODES[k]):
        light(i,(x+25,y+15,244),(1,.88,.72),2150,650)
    for i,y in enumerate((-172,172)):
        light(10+i,(347 if k else 385,y,193),(.91,.955,1),3400,600)
    if k:
        for i,x in enumerate((700,1500,2250)):
            light(20+i,(x,0,550),(.78,.89,1),34000,3400)
    x,y=NODES[k][0]
    actor(ue.PlayerStart,(x,y,100),'Старт','Обзор')
    actor(ue.CameraActor,(x,y,160),'Обзор из прихожей','Обзор',ue.Rotator(pitch=-9))
    ensure(SAVE.save_map(world,'/Game/Maps/'+name),'save '+name)
    ue.log('TOUR saved '+name)

def verify(k):
    name=MAPS[k]
    path=ROOT/'Maps'/(name+'.umap')
    ensure(SAVE.load_map(str(path)),'reload '+name)
    items=ACTORS.get_all_level_actors()
    meshes=[a for a in items if isinstance(a,ue.StaticMeshActor)]
    tags=[str(t) for a in meshes for t in a.get_editor_property('tags')]
    for i in range(4+k):
        ensure(tags.count('TourFloor%d'%i)==1 and tags.count('TourPanel%d'%i)>=2,'zone '+str(i))
    ensure(tags.count('TourGeometry')==[361,566][k],'geometry '+name)
    for a in meshes:
        c=a.get_component_by_class(ue.StaticMeshComponent)
        ensure(c.get_editor_property('static_mesh') and c.get_material(0),'mesh or material missing')
    lights=sum(isinstance(a,ue.PointLight) for a in items)
    ensure(lights==[6,10][k],'light count')
    result='%s | meshes=%s | lights=%s | zones=%s'%(name,len(meshes),lights,4+k)
    ue.log('TOUR verified '+result)
    return result

ensure(all(MESH.values()) and BASE,'BasicShapes')
for k in range(2):
    create(k)
report=[verify(k) for k in range(2)]
(ROOT.parent/'verified.txt').write_text('\n'.join(report)+'\n',encoding='utf-8')
