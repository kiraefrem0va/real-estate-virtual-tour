import {request} from './api.js';
import {viewer,rooms,finishes} from './scene.js';
const $=id=>document.getElementById(id);
let session=new URLSearchParams(location.search).get('session'), seq=0, started=0, current=0, ended=!!session, view, busy=false;
let id=crypto.randomUUID();
const selected=[0,0,0,0];
if(session){$('options').hidden=true;$('context').textContent='К обращению будет приложен осмотр квартиры К-12.'}
async function run(fn){if(busy)return;busy=true;try{$('feedback').textContent='';await fn()}catch(e){$('feedback').textContent=e.message}finally{busy=false}}
let pending;
async function event(type,room='',finish=''){
    const signature=[type,room,finish].join(':');
    if(pending&&pending.signature!==signature)throw Error('Повторите последнее действие для подтверждения записи.');
    if(!pending)pending={signature,data:{session,seq:seq+1,time:Math.floor((performance.now()-started)/1000),type,room,finish}};
    await request('events',pending.data);seq++;pending=null;
}
function buttons(id,items,fn){
    const nodes=items.map(([key,name],i)=>{const b=document.createElement('button');b.textContent=name;b.onclick=()=>run(()=>fn(i));$(id).append(b);return b});return nodes;
}
function paint(){
    view.setRoom(current);view.setFinishes(selected);$('room').textContent=rooms[current][1];
    roomButtons.forEach((b,i)=>b.setAttribute('aria-pressed',i===current));
    finishButtons.forEach((b,i)=>b.setAttribute('aria-pressed',i===selected[current]));
}
const roomButtons=buttons('rooms',rooms,async i=>{if(i===current)return;await event('ENTER_ROOM',rooms[i][0]);current=i;paint()});
const finishButtons=buttons('finishes',finishes,async i=>{await event('SELECT_FINISH',rooms[current][0],finishes[i][0]);selected[current]=i;paint()});
$('start').onclick=()=>run(async()=>{
    view??=viewer($('canvas'));session??=crypto.randomUUID();
    await request('sessions',{id:session,apartment:'K-12'});if(!started)started=performance.now();
    await event('ENTER_ROOM',rooms[0][0]);$('tour').hidden=false;$('options').hidden=true;
    $('context').textContent='Сведения об осмотре будут приложены к обращению.';paint();$('tour').scrollIntoView();
});
async function end(){if(session&&!ended){await event('END');ended=true;$('tour').hidden=true;$('context').textContent='Осмотр сохранён. Можно отправить обращение.'}}
$('end').onclick=()=>run(async()=>{await end();$('inquiry').scrollIntoView()});
document.querySelector('form').onsubmit=e=>{e.preventDefault();run(async()=>{
    await end();const data=Object.fromEntries(new FormData(e.target));Object.assign(data,{id,apartment:'K-12'});if(session)data.session=session;
    await request('appeals',data);e.target.hidden=true;$('options').hidden=true;$('feedback').textContent='Обращение принято. Номер '+id;
})};


if(navigator.xr) navigator.xr.isSessionSupported('immersive-vr').then(ok=>{$('vr').hidden=!ok}).catch(()=>{});
$('vr').onclick=()=>run(()=>view.immersive(hand=>{
    if(hand==='left') finishButtons[(selected[current]+1)%3].click();
    else roomButtons[(current+1)%4].click();
},()=>{$('feedback').textContent='VR-сеанс завершён. Можно продолжить осмотр на экране.'}));
