"""Проверка локального сервера. Создаёт только новые учебные записи."""
from json import loads
from urllib.request import urlopen
from urllib.error import HTTPError
from urllib.parse import urlencode
from uuid import uuid4
from concurrent.futures import ThreadPoolExecutor

import os
BASE = 'http://127.0.0.1:' + str(int(os.getenv('TOUR_PORT','8080'))) + '/api/'
count = 0


def call(path, data=None, expected=200):
    body = None if data is None else urlencode(data).encode()
    try:
        response = urlopen(BASE + path, body, timeout=8)
    except HTTPError as err:
        response = err
    with response:
        obj = loads(response.read())
        if response.status != expected:
            raise AssertionError((path, response.status, expected, obj))
        return obj


def check(ok, label):
    global count
    if not ok:
        raise AssertionError(label)
    count += 1
    print(f'{count:02d} OK  {label}')


def start():
    sid = str(uuid4())
    call('sessions', dict(id=sid, apartment='K-12'))
    return sid


def send(seq, time, kind, room='', finish='', expected=200, session=None):
    data = dict(session=session or sid, seq=seq, time=time, type=kind, room=room, finish=finish)
    return call('events', data, expected)


def form(name, session=None):
    data = dict(id=str(uuid4()), name=name, contact='demo@example.test', apartment='K-12')
    if session:
        data['session'] = session
    return data


def stats():
    return next((x for x in call('statistics') if x['apartment']=='K-12'), dict(sessions=0, linked=0))


def detail(appeal):
    return call('appeals/' + appeal['id'])


if __name__ == '__main__':
    initial = stats()
    sid = start()
    check(call('sessions', dict(id=sid, apartment='K-12'))['id'] == sid, 'Повтор начала сеанса')
    with ThreadPoolExecutor(max_workers=2) as pool:
        results = list(pool.map(lambda _: send(1,0,'ENTER_ROOM','hall')['result'], range(2)))
    check(set(results)=={'принято','повтор'}, 'Две одновременные отправки первого события → одна запись')
    check('занят' in send(1,1,'ENTER_ROOM','kitchen', expected=400)['error'], 'Тот же номер и иное содержание → 400')
    check('номер 2' in send(3,10,'END', expected=400)['error'], 'Пропуск номера → 400')
    check('другой квартире' in send(2,10,'ENTER_ROOM','studio',expected=400)['error'], 'Комната К-27 → 400')
    check('отрицательное' in send(2,-1,'END',expected=400)['error'], 'Отрицательное время → 400')
    send(2,10,'ENTER_ROOM','kitchen')
    check('меньше' in send(3,9,'END',expected=400)['error'], '9 с после 10 с → 400')
    check('другой квартире' in send(3,10,'SELECT_FINISH','kitchen','basic',400)['error'], 'Отделка К-27 → 400')
    send(3,10,'SELECT_FINISH','kitchen','light')
    send(4,17,'SELECT_FINISH','kitchen','wood')
    send(5,50,'ENTER_ROOM','hall')
    send(6,60,'END')
    check('завершён' in send(7,61,'ENTER_ROOM','hall',expected=400)['error'], 'Вход после END → 400')
    appeal = form('Показ К-12', sid)
    check('другой квартире' in call('appeals',dict(appeal,apartment='K-27'),400)['error'], 'Обращение о другой квартире → 400')
    check('контакт' in call('appeals',dict(appeal,contact=' '),400)['error'], 'Пустой контакт → 400')
    call('appeals',appeal)
    check(call('appeals',appeal)['id']==appeal['id'] and sum(x['id']==appeal['id'] for x in call('appeals'))==1, 'Повтор отправки формы → одно обращение')
    check('error' in call('appeals',form('Дубль',sid),400), 'Второе обращение к занятому сеансу → 400')
    d = detail(appeal)
    print(*d['lines'], sep='\n')
    t = '\n'.join(d['lines'])
    check('1 мин 0 с' in t and '40 с (67 %)' in t and '20 с (33 %), заходов: 2' in t, '60 с, кухня 40 с, прихожая 20 с, два захода')
    check('Кухня-гостиная: Дерево' in t and 'Светлая' not in t, 'Последняя отделка — дерево')
    call('appeals/'+appeal['id']+'/take',{})
    check(d['appeal']['status']=='Новое' and detail(appeal)['appeal']['status']=='В работе' and d['lines']==detail(appeal)['lines'], 'Повторное чтение → статус изменён, сводка сохранена')
    bare = form('Без осмотра')
    call('appeals',bare)
    check('не проходил тур' in detail(bare)['lines'][-1], 'Обращение без сеанса')
    empty = start()
    send(1,0,'END',session=empty)
    end = form('Осмотр без входов',empty)
    call('appeals',end)
    check('не посещено' in detail(end)['lines'][-1], 'Только END → нет посещённых помещений')
    zero = start()
    send(1,0,'ENTER_ROOM','hall',session=zero)
    send(2,0,'END',session=zero)
    fast = form('Короткий осмотр',zero)
    call('appeals',fast)
    check('0 мин 0 с' in detail(fast)['lines'][1], 'Вход и выход на нулевой секунде')
    same = start()
    send(1,0,'ENTER_ROOM','hall',session=same)
    send(2,7,'ENTER_ROOM','kitchen',session=same)
    send(3,9,'SELECT_FINISH','kitchen','wood',session=same)
    send(4,14,'END',session=same)
    tied = form('Равное время',same)
    call('appeals',tied)
    check(detail(tied)['lines'][-1]=='Одинаковое наибольшее время осмотра: Прихожая, Кухня-гостиная', 'По 7 с в двух помещениях → указаны оба')
    totals = stats()
    check(totals['sessions']>=initial['sessions']+4 and totals['linked']>=initial['linked']+4, 'В статистике учтены четыре новых связанных сеанса')
    print(f'Успешно выполнено проверок: {count}')
