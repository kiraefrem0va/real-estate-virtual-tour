import {request} from './api.js';
const $=id=>document.getElementById(id);
function element(tag,text){const el=document.createElement(tag);el.textContent=text;return el}
async function show(id){
    const {appeal,lines}=await request('appeals/'+id);
    const details=$('detail');
    for(const b of $('inbox').children)b.setAttribute('aria-pressed',b.dataset.id===id);
    details.replaceChildren(element('h2',appeal.name),element('p',appeal.apartment+' · '+appeal.contact+' · '+appeal.status),element('small','Обращение № '+id),element('pre',lines.slice(1).join('\n')));
    if(appeal.status==='Новое'){const btn=element('button','Взять в работу');details.append(btn);
        btn.onclick=()=>run(async()=>{await request('appeals/'+id+'/take',{});await load(id)});}
}
async function load(id){
    const items=await request('appeals');const stats=await request('statistics');
    $('stats').textContent=stats.map(s=>s.apartment+' — сеансов: '+s.sessions+', из них с обращением: '+s.linked).join(' · ');
    $('inbox').replaceChildren();
    for(const a of items){const btn=element('button',a.name+' · '+a.status);btn.dataset.id=a.id;btn.onclick=()=>run(()=>show(a.id));$('inbox').append(btn)}
    if(items.length) await show(id||items[0].id);else $('detail').textContent='Обращений пока нет.';
}
async function run(fn){try{await fn();$('feedback').textContent=''} catch(e){$('feedback').textContent=e.message}}
run(()=>load());
