"""Проверка работы менеджера только на выделенном тестовом сервере."""
from concurrent.futures import ThreadPoolExecutor
from test_flow import BASE, call, check, detail, form, send, start

if __name__ == '__main__':
    if BASE == 'http://127.0.0.1:8080/api/':
        raise SystemExit('Запустите отдельный сервер с тестовой БД и задайте TOUR_PORT.')
    sid=start()
    send(1,0,'ENTER_ROOM','hall',session=sid)
    send(2,7,'ENTER_ROOM','kitchen',session=sid)
    send(3,9,'SELECT_FINISH','kitchen','wood',session=sid)
    send(4,14,'END',session=sid)
    item=form('Архив тест',sid)
    call('appeals',item)
    old=detail(item)
    path='appeals/'+item['id']+'/'
    def change(action, rev, code=200, **extra):
        result=call(path+action,dict(revision=rev,**extra),code)
        return result['appeal'] if code==200 else result['error']
    def listed(all_items=False):
        return any(x['id']==item['id'] for x in call('appeals'+('?includeArchived=true' if all_items else '')))
    ticket=old['appeal']
    check(ticket['revision']==0 and ticket['createdAt'] and ticket['archivedAt'] is None,'Новое обращение, дата создания')
    for action in ['archive','complete','restore','reopen']:
        change(action,0,409)
    check(old==detail(item),'Недопустимые переходы отклонены без изменения данных')
    check(change('take',0)['status']=='В работе','Менеджер принял обращение')
    change('comment',1,400,comment='а'*2001)
    check(detail(item)['appeal']['revision']==1,'Слишком длинный комментарий отклонён')
    note='Связались.\nПодобрать время показа.'
    check(change('comment',1,comment=note)['managerComment']==note,'Многострочный комментарий')
    change('comment',1,409,comment='Устарело')
    check(detail(item)['appeal']['managerComment']==note,'Защита от устаревшего окна')
    completed=change('complete',2)
    check(completed['status']=='Обработано' and completed['completedAt'] and listed(),'Обработано, ещё в активном списке')
    archived=change('archive',3)
    check(not listed() and listed(True) and archived['archivedAt'],'Архив скрыт по умолчанию')
    for action in ['take','complete','reopen','archive','comment']:
        change(action,4,409,comment='Изменить')
    check(detail(item)['appeal']==archived,'Архивная запись защищена от изменений')
    call('appeals',item)
    check(archived==detail(item)['appeal'],'Повторная отправка формы не снимает архив')
    restored=change('restore',4)
    check(listed() and not restored['archivedAt'] and restored['completedAt']==completed['completedAt']
          and restored['managerComment']==note and restored['status']=='Обработано','Восстановление с сохранением даты и комментария')
    active=change('reopen',5)
    check(active['status']=='В работе' and not active['completedAt'],'Возобновление работы')
    check(detail(item)['lines']==old['lines'] and active['session']==sid,'Сводка и сеанс не изменились')
    def race(n):
        try:
            change('comment',6,comment=str(n))
            return True
        except AssertionError as ex:
            if ex.args[0][1]!=409: raise
            return False
    with ThreadPoolExecutor(max_workers=2) as pool:
        results=list(pool.map(race,[1,2]))
    check(sum(results)==1 and detail(item)['appeal']['revision']==7,'Одновременная запись из двух окон, успешно только одно изменение')
    check(change('comment',7,comment='')['managerComment']=='','Очистка комментария')
    bare=dict(form('Архив без сеанса'),apartment='K-27')
    call('appeals',bare)
    path='appeals/'+bare['id']+'/'
    change('take',0)
    change('complete',1,comment='Показ назначен')
    change('archive',2)
    check(detail(bare)['appeal']['archivedAt'] and detail(bare)['appeal']['session'] is None,'Архивирование для К-27 без осмотра')
