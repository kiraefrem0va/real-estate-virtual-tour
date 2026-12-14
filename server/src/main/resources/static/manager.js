import {request} from './api.js';
const $=id=>document.getElementById(id);
const sections=['Все активные','Новые','В работе','Обработанные','Архив'];
const states=['','Новое','В работе','Обработано'];
const date=new Intl.DateTimeFormat('ru-RU',{dateStyle:'short',timeStyle:'short'});
const when=t=>date.format(new Date(t));
const flat=a=>a.apartment==='K-27'?'Студия К-27':'Квартира К-12';
let items=[],tab=0,current=null,busy=false,sequence=0;
function element(tag,text='',cls=''){
    const el=document.createElement(tag);el.className=cls;el.textContent=text;return el;
}
function button(text,click,cls=''){
    const b=element('button',text,cls);b.onclick=click;return b;
}
function feedback(text='',error=false){
    $('feedback').textContent=text;$('feedback').classList.toggle('error',error);
}
function dirty(){
    return !!(current&&$('note')&&$('note').value!==current.managerComment);
}
function leave(){
    return !busy&&(!dirty()||confirm('Есть несохранённый комментарий. Перейти без сохранения?'));
}
window.addEventListener('beforeunload',event=>{
    if(dirty()){event.preventDefault();event.returnValue='';}
});
const belongs=(a,t)=>t===4?!!a.archivedAt:!a.archivedAt&&(!t||states[t]===a.status);
function badge(a){
    return element('span',a.archivedAt?'В архиве':a.status,'badge s'+(a.archivedAt?4:states.indexOf(a.status)));
}
function renderList(){
    const term=$('search').value.toLocaleLowerCase('ru').trim().replace(/^№\s*/,'');
    const matches=items.filter(a=>(!$('flat').value||$('flat').value===a.apartment)
        && (a.name.toLocaleLowerCase('ru').includes(term)||a.id.includes(term)));
    $('tabs').replaceChildren(...sections.map((s,i)=>{
        const btn=button(s+' ',()=>{
            if(tab===i||!leave())return;
            tab=i;feedback();selectFirst();
        });
        btn.setAttribute('aria-pressed',String(tab===i));
        btn.append(element('span',matches.filter(a=>belongs(a,i)).length));
        return btn;
    }));
    const rows=matches.filter(a=>belongs(a,tab));
    if(tab===4)rows.sort((a,b)=>Date.parse(b.archivedAt)-Date.parse(a.archivedAt));
    $('inbox').replaceChildren(...rows.map(a=>{
        const b=button('',()=>{
            if(current?.id===a.id||!leave())return;
            feedback();openTicket(a.id,true);
        });
        b.dataset.id=a.id;b.dataset.flat=a.apartment;b.setAttribute('aria-pressed',String(current?.id===a.id));
        const first=element('div','','line'),last=element('div','','line meta');
        first.append(element('strong',a.name),badge(a));
        last.append(element('span',flat(a)),element('time',when(a.archivedAt||a.createdAt)));
        b.append(first,last);
        return b;
    }));
    if(!rows.length)$('inbox').append(element('p',term||$('flat').value?'Ничего не найдено':tab===4?'Архив пуст':'Нет обращений','empty'));
    return rows;
}
function display({appeal:a,lines}){
    current=a;
    const card=$('detail');
    card.dataset.flat=a.apartment;
    document.body.classList.toggle('studio',a.apartment==='K-27');
    const title=element('div','','line');
    title.append(element('h2',a.name),badge(a));
    const dates=element('div','','dates');
    for(const [text,value] of [['Создано',a.createdAt],['Обработано',a.completedAt],['В архиве с',a.archivedAt]]){
        if(value)dates.append(element('span',text+' '+when(value)));
    }
    const meta=element('div','','line meta');
    meta.append(element('span',flat(a)),element('small','№ '+a.id));
    const actions=element('div','','actions');
    const act=(caption,action,style='')=>{
        actions.append(button(caption,()=>change(action),style));
    };
    card.replaceChildren(meta,title,element('p',a.contact,'contact'),dates);
    if(a.archivedAt){
        act('Восстановить из архива','restore');
        card.append(element('h3','Комментарий менеджера'),element('p',a.managerComment||'Комментария нет','readonly'));
    }else{
        const label=element('label','Комментарий менеджера');
        label.htmlFor='note';
        const note=element('textarea');note.id='note';note.maxLength=2000;note.rows=2;
        note.placeholder='Например, договорились о показе в пятницу';note.value=a.managerComment;
        const row=element('div','','line note');
        const save=button('Сохранить комментарий',()=>change('comment'),'link');
        const count=element('small');
        row.append(count,save);
        note.oninput=()=>{count.textContent=note.value.length+' / 2000';save.disabled=!dirty();};
        card.append(label,note,row);note.oninput();
        if(a.status==='Новое')act('Взять в работу','take');
        if(a.status==='В работе')act('Завершить обработку','complete');
        if(a.status==='Обработано'){
            act('Переместить в архив','archive');
            act('Возобновить работу','reopen','outline');
        }
    }
    const summary=element('section','','summary');
    summary.append(element('h3','Сводка просмотра'),element('p',lines.slice(1).join('\n')));
    card.append(actions,summary);
}
async function openTicket(id,scroll=false){
    const token=++sequence;
    current=null;
    for(const b of $('inbox').querySelectorAll('button'))b.setAttribute('aria-pressed',String(b.dataset.id===id));
    $('detail').textContent=id?'Загрузка…':'Выберите другую вкладку или измените фильтры.';
    if(!id){
        delete $('detail').dataset.flat;
        document.body.classList.toggle('studio',$('flat').value==='K-27');
        return;
    }
    try{
        const detail=await request('appeals/'+id);
        if(token!==sequence)return;
        if(!belongs(detail.appeal,tab)){
            $('detail').textContent='Статус обращения изменён. Обновите список.';
            return;
        }
        display(detail);
        if(scroll&&innerWidth<800)$('detail').scrollIntoView({block:'start'});
    }catch(error){if(token===sequence)$('detail').textContent=error.message;}
}
function selectFirst(preferred){
    const rows=renderList();
    const id=rows.find(a=>a.id===preferred)?.id||rows[0]?.id;
    if(id&&current?.id===id&&!dirty())return;
    openTicket(id);
}
function lock(flag){
    busy=flag;
    for(const part of ['tabs','inbox','filters','detail'])$(part).inert=flag;
    $('refresh').disabled=flag;
}
async function load(){
    if(!leave())return;
    lock(true);feedback();
    try{
        const [tickets,stats]=await Promise.all([request('appeals?includeArchived=true'),request('statistics')]);
        if(tickets.some(a=>a.revision===undefined))throw Error('Перезапустите обновлённый Java-сервер.');
        const old=current?.id;
        items=tickets;current=null;
        $('stats').replaceChildren(...stats.map(s=>{
            const item=element('div','','stat');
            item.dataset.flat=s.apartment;
            const totals=element('span','','totals');
            totals.append(element('span','Сеансов '+s.sessions),element('span','С обращением '+s.linked));
            item.append(element('strong',flat(s)),totals);
            return item;
        }));
        selectFirst(old);
    }catch(error){feedback(error.message,true);}
    finally{lock(false);}
}
const notices={take:'Обращение принято в работу.',complete:'Обработка завершена.',archive:'Перемещено в архив.',
    restore:'Обращение восстановлено в разделе «Обработанные».',reopen:'Работа возобновлена.',comment:'Комментарий сохранён.'};
async function change(action){
    if(!current||busy)return;
    const data={revision:current.revision};
    if($('note'))data.comment=$('note').value;
    lock(true);feedback();
    try{
        const result=await request('appeals/'+current.id+'/'+action,data);
        const a=result.appeal;
        items=items.map(x=>x.id===a.id?a:x);
        if(!belongs(a,tab))tab=a.archivedAt?4:states.indexOf(a.status);
        display(result);
        renderList();
        $('inbox').querySelector('[aria-pressed=true]')?.scrollIntoView({block:'nearest'});
        feedback(notices[action]);
    }catch(error){feedback(error.message,true);}
    finally{lock(false);}
}
let query='',apartment='';
function filter(){
    if(!leave()){$('search').value=query;$('flat').value=apartment;return;}
    query=$('search').value;apartment=$('flat').value;
    feedback();selectFirst(current?.id);
}
$('search').oninput=filter;
$('flat').onchange=filter;
$('refresh').onclick=load;
load();
