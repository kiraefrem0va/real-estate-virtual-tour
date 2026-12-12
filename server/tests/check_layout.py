"""Достижимость точек по сетке с шагом 5 см. Геометрия взята из файлов клиента."""
from pathlib import Path
import csv
from collections import deque

source = Path(__file__).resolve().parents[2] / 'unreal/ApartmentTour/Content/Tour'
for file, width, depth, points in [
        ('interior.csv', 427, 327, [(-275, -162), (78, -169), (18, 93), (-269, 139)]),
        ('studio.csv', 497, 257, [(-266,-91), (98,-53), (2,48), (-279,102), (436,-38)])]:
    walls = []
    with (source / file).open() as stream:
        for row in csv.reader(stream):
            assert len(row) == 16
            x, y, z, w, h, height = (float(k)*100 for k in row[1:7])
            if int(row[13]) < 0 and z + height/2 > 9 and z - height/2 < 170 and min(w,h) > 1:
                if file=="studio.csv" and (abs(x)>540 or abs(y)>290): continue
                walls.append((x, y, w/2 + 17, h/2 + 17))

    def clear(x,y):
        if file=='studio.csv':
            if x < -357 or (357 < x < 402 and abs(y)>44) or (x>=402 and abs(y)>118):
                return False
        return abs(x) <= width and abs(y) <= depth and not any(
            abs(x-a) < w and abs(y-b) < h for a,b,w,h in walls)

    for p in points:
        assert clear(*p), ('точка занята', file, p)
    queue = deque([tuple(round(i/5)*5 for i in points[0])])
    seen = set(queue)
    while queue:
        x,y = queue.popleft()
        for q in [(x+5,y), (x-5,y), (x,y+5), (x,y-5)]:
            if q not in seen and clear(*q):
                seen.add(q)
                queue.append(q)
    for p in points:
        assert tuple(round(i/5)*5 for i in p) in seen, ('нет прохода', file, p)
    print(file, 'препятствий', len(walls), 'достижимых точек', len(points), 'из', len(points))
