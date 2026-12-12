"""Полный цикл при выборе второго объекта."""
from test_flow import call, form, send, detail
from uuid import uuid4

sid=str(uuid4())
call('sessions',dict(id=sid,apartment='K-27'))
send(1,0,'ENTER_ROOM','studio',session=sid)
err=send(2,2,'SELECT_FINISH','studio','wood',400,session=sid)
assert 'другой квартире' in err['error']
print('1. К-27, попытка выбрать покрытие К-12 отклонена.')
for seq,key in enumerate(['basic','linen','mineral'],2):
    send(seq,seq*2,'SELECT_FINISH','studio',key,session=sid)
send(5,12,'END',session=sid)
ticket=dict(form('Проверка студии',sid),apartment='K-27')
call('appeals',ticket)
result=detail(ticket)
assert result['appeal']['apartment']=='K-27'
print('2. Обращение сохранено для К-27.')
lines=result['lines'][1:]
assert '0 мин 12 с' in lines[0] and '- Студия: Камень' in lines
print('3. Проверены длительность и последняя отделка.',*lines,sep='\n')

# Маршрут после разделения студии на пять зон. Проверка повторного входа в гостиную.
sid = str(uuid4())
call('sessions',dict(id=sid,apartment='K-27'))
route = [(0,'hall27'),(5,'bath27'),(10,'hall27'),(12,'living27'),
         (22,'sleep27'),(27,'living27'),(30,'balcony27')]
for seq,(elapsed,room) in enumerate(route,1):
    send(seq,elapsed,'ENTER_ROOM',room,session=sid)
send(8,33,'SELECT_FINISH','balcony27','linen',session=sid)
send(9,40,'END',session=sid)
ticket = dict(form('Проверка пяти зон',sid),apartment='K-27')
call('appeals',ticket)
result=detail(ticket)
lines=result['lines'][1:]
print('Маршрут по пяти зонам', *lines, sep='\n')
assert '0 мин 40 с' in lines[0]
for title,seconds,visits in [('Прихожая',7,2),('Кухня-гостиная',13,2),('Санузел',5,1),('Спальная зона',5,1),('Балкон',10,1)]:
    assert any(f'{title} — 0 мин {seconds} с' in item and f'заходов: {visits}' in item for item in lines), title
assert '- Балкон: Лён' in lines
print('4. Проверены пять зон, время, повторные входы и отделка балкона.')
