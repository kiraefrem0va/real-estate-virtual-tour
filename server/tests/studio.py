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
