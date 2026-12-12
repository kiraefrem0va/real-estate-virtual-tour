import {request} from './api.js';
import {viewer,rooms,finishes} from './scene.js';
const $=id=>document.getElementById(id);
let session=new URLSearchParams(location.search).get('session'), seq=0, started=0, current=0, ended=!!session, view, busy=false;
const id=crypto.randomUUID(),selected=[0,0,0,0];
function attached(){
 document.body.classList.remove('active');document.body.classList.add('attached');
 $('tour').hidden=true;
 document.querySelector('h1').textContent='Осмотр квартиры К-12';
 $('context').textContent='Сведения об осмотре будут приложены к обращению.';
}
if(session)attached();
async function run(fn){
 if(busy)return;
 busy=true;document.body.setAttribute('aria-busy','true');
 try{$('alert').textContent='';await fn()}catch(e){$('alert').textContent=e.message}
 finally{busy=false;document.body.removeAttribute('aria-busy')}
}
let pending;
async function event(type,room='',finish=''){
 const signature=[type,room,finish].join(':');
 if(pending&&pending.signature!==signature)throw Error('Повторите последнее действие для подтверждения записи.');
 if(!pending)pending={signature,data:{session,seq:seq+1,time:Math.floor((performance.now()-started)/1000),type,room,finish}};
 await request('events',pending.data);seq++;pending=null;
}
function buttons(id,items,fn){
 return items.map(([,name],i)=>{const b=document.createElement('button');b.textContent=name;b.onclick=()=>run(()=>fn(i));$(id).append(b);return b});
}
function paint(){
 $('room').textContent=rooms[current][1];
 roomButtons.forEach((b,i)=>b.setAttribute('aria-pressed',i===current));
 finishButtons.forEach((b,i)=>b.setAttribute('aria-pressed',i===selected[current]));
}
async function visit(i){
 const imgs=await view.prepare(i);
 await event('ENTER_ROOM',rooms[i][0]);
 current=i;view.show(i,imgs,selected);paint();
}
const roomButtons=buttons('rooms',rooms,i=>i===current?null:visit(i));
const finishButtons=buttons('finishes',finishes,async i=>{
 await event('SELECT_FINISH',rooms[current][0],finishes[i][0]);
 selected[current]=i;view.floor(selected);paint();
});
function start(i){
 run(async()=>{
  view??=viewer($('canvas'));await view.prepare(i);
  session??=crypto.randomUUID();
  await request('sessions',{id:session,apartment:'K-12'});if(!started)started=performance.now();
  await visit(i);
  document.body.classList.add('active');$('tour').hidden=false;
  $('context').textContent='Сведения об осмотре будут приложены к обращению.';
  window.scrollTo({top:0,behavior:'instant'});$('canvas').focus({preventScroll:true});
 });
}
$('left').onclick=()=>view.rotate(-.43);$('right').onclick=()=>view.rotate(.43);
$('start').onclick=()=>start(0);
$('planBtn').onclick=()=>$('plan').showModal();
let featured=1;
function cards(){
 $('cards').replaceChildren();$('count').textContent='0'+(featured+1)+' / 04';
 for(const shift of [-1,0,1]){
  const i=(featured+shift+4)%4, b=document.createElement('button');
  b.className='card';b.onclick=()=>start(i);
  const image=document.createElement('img');image.src='/views/'+['hall','living','bedroom','bath'][i]+'.jpg';image.alt='';
  const title=document.createElement('strong');title.textContent=rooms[i][1];
  const info=document.createElement('small');info.textContent='Осмотреть комнату ↗';
  b.append(image,title,info);
  if(!shift){const tag=document.createElement('span');tag.className='chip';tag.textContent='Обзор 360°';b.append(tag)}
  $('cards').append(b);
 }
}
$('prev').onclick=()=>{featured=(featured+3)%4;cards()};
$('next').onclick=()=>{featured=(featured+1)%4;cards()};
if(!session)cards();
async function end(){
 if(!session||ended)return;
 await event('END');ended=true;attached();
 history.replaceState(null,'','/?session='+encodeURIComponent(session));
}
$('end').onclick=()=>run(async()=>{await end();window.scrollTo(0,0)});
$('contact').onsubmit=e=>{
 e.preventDefault();run(async()=>{
  await end();
  const data=Object.fromEntries(new FormData(e.target));Object.assign(data,{id,apartment:'K-12'});if(session)data.session=session;
  await request('appeals',data);
  e.target.hidden=true;$('feedback').textContent='Обращение принято. Номер '+id;
  $('context').textContent='Ваши данные переданы в отдел продаж.';
  $('feedback').scrollIntoView({block:'center'});
  if(!session){$('start').disabled=true;document.querySelectorAll('.card').forEach(b=>b.disabled=true)}
 });
};
