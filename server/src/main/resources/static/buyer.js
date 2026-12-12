import {makeWalk} from './walk.js';
import {request} from './api.js';
import {viewer,rooms,finishes,studio} from './scene.js';
const $=id=>document.getElementById(id);
const apartment=studio?'K-27':'K-12';
const address=studio?'/?apt=K-27':'/';
document.body.classList.toggle('studio',studio);
$('choose12').setAttribute('aria-current',studio?'false':'page');
$('choose27').setAttribute('aria-current',studio?'page':'false');
if(studio){
 document.title='Студия К-27 · Бюро показов';
 const set=(s,v)=>document.querySelector(s).textContent=v;
 const image=(s,path,caption)=>{const img=document.querySelector(s);img.src='/views/'+path+'.jpg';img.alt=caption};
 image('.hero img','studio','Студия с панорамным окном и голубым диваном');
 $('other').href='/';$('other').textContent='Квартира К-12 ↗';
 document.querySelector('h1').innerHTML='Студия К-27.<br>Балкон с видом на город';
 set('.headline p','Пять зон осмотра · Спальное место за перегородкой');
 set('#about h2','Спальное место за рейками из дерева');
 set('.copy h3','О студии');set('.copy div p','Из прихожей можно пройти в отдельный санузел или в кухню-гостиную. У окна стоит обеденный стол.');
 set('.copy>p','Сравните три варианта отделки, пройдите к кровати за перегородкой и выйдите на балкон.');
 image('.large','niche','Кровать за реечной перегородкой');
 image('.pair img:first-child','balcony','Балкон с видом на город');
 image('.pair img:last-child','kitchen27','Зелёные фасады кухни и обеденный стол');
 set('#gallery h2','Интерьеры студии');
 $('alternative').href='/';set('#alternative h2','Квартира К-12 ↗');
 image('#alternative img','living','Кухня-гостиная К-12');
 set('#plan h2','Студия К-27');set('#plan p','Модель студии — 7,6 × 5,6 м. Балкон — 1,4 × 2,8 м.');
 document.querySelector('#plan img').src='/studio.svg';document.querySelector('#plan img').alt='План студии';
}
let session=new URLSearchParams(location.search).get('session'), seq=0, started=0, current=0, ended=!!session, view, busy=false;
const id=crypto.randomUUID(),selected=rooms.map(()=>0);
function attached(){
 document.body.classList.remove('active');document.body.classList.add('attached');
 $('tour').hidden=true;
 document.querySelector('h1').textContent=studio?'Осмотр студии К-27':'Осмотр квартиры К-12';
 $('context').textContent='Сведения об осмотре будут приложены к обращению.';
}
if(session)attached();
async function run(fn){
 if(busy)return;
 busy=true;document.body.setAttribute('aria-busy','true');
 try{$('alert').textContent='';await fn()}catch(e){$('alert').textContent=e.message}
 finally{busy=false;document.body.removeAttribute('aria-busy')}
}
let pending,walker,walking=false;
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
 current=i;if(walking)walker.place(i);else view.show(i,imgs,selected);paint();
}
const roomButtons=buttons('rooms',rooms,i=>i===current?null:visit(i));
const finishButtons=buttons('finishes',finishes,async i=>{
 await event('SELECT_FINISH',rooms[current][0],finishes[i][0]);
 selected[current]=i;if(walking)walker.draw();else view.floor(selected);paint();
});
function start(i){
 run(async()=>{
  view??=viewer($('canvas'));await view.prepare(i);
  session??=crypto.randomUUID();
  await request('sessions',{id:session,apartment});if(!started)started=performance.now();
  await visit(i);
  document.body.classList.add('active');$('tour').hidden=false;
  $('context').textContent='Сведения об осмотре будут приложены к обращению.';
  window.scrollTo({top:0,behavior:'instant'});$('canvas').focus({preventScroll:true});
 });
}
const rotate=angle=>(walking?walker:view).rotate(angle);
$('left').onclick=()=>rotate(-.43);$('right').onclick=()=>rotate(.43);
async function cross(i){
 if(busy||ended)return false;
 let recorded=false;
 await run(async()=>{await event('ENTER_ROOM',rooms[i][0]);current=i;paint();recorded=true});
 return recorded;
}
async function toggle(){
 if(!walking){
  walker??=await makeWalk($('walk'),selected,cross);
  $('canvas').hidden=true;walker.place(current);walking=true;
 }else{
  const imgs=await view.prepare(current);walker.stop();walking=false;
  $('canvas').hidden=false;view.show(current,imgs,selected);$('canvas').focus({preventScroll:true});
 }
 $('mode').textContent=walking?'Панорама 360°':'Ходьба · WASD';
 document.querySelector('.overlay small').textContent=walking?'WASD · Ходьба, ← → · Поворот':'Потяните для обзора на 360°';
}
$('mode').onclick=()=>run(toggle);
window.addEventListener('keydown',e=>{
 if($('tour').hidden||e.target.tagName==='INPUT'||e.ctrlKey||e.altKey||e.metaKey)return;
 if(e.code==='KeyF'&&!e.repeat){finishButtons[(selected[current]+1)%3].click();return}
 if(!['KeyW','KeyA','KeyS','KeyD','ArrowLeft','ArrowRight'].includes(e.code))return;
 if(!walking&&e.code.startsWith('Arrow'))return;
 e.preventDefault();
 if(walking)walker.key(e.code);else if(!busy)run(toggle);
});
$('start').onclick=()=>start(0);
$('planBtn').onclick=()=>$('plan').showModal();
let featured=1;
const gallery=studio?['hall27','studio','niche','bath27','balcony']:['hall','living','bedroom','bath'];
function cards(){
 $('cards').replaceChildren();$('count').textContent='0'+(featured+1)+' / 0'+rooms.length;
 for(const shift of [-1,0,1]){
  const i=(featured+shift+rooms.length)%rooms.length, b=document.createElement('button');
  b.className='card';b.onclick=()=>start(i);
  const image=document.createElement('img');image.src='/views/'+gallery[i]+'.jpg';image.alt='';
  const title=document.createElement('strong');title.textContent=rooms[i][1];
  const info=document.createElement('small');info.textContent='Осмотреть комнату ↗';
  b.append(image,title,info);
  if(!shift){const tag=document.createElement('span');tag.className='chip';tag.textContent='Обзор 360°';b.append(tag)}
  $('cards').append(b);
 }
}
$('prev').onclick=()=>{featured=(featured+rooms.length-1)%rooms.length;cards()};
$('next').onclick=()=>{featured=(featured+1)%rooms.length;cards()};
if(!session)cards();
async function end(){
 if(!session||ended)return;
 await event('END');ended=true;walker?.stop();attached();
 history.replaceState(null,'',address+(studio?'&':'?')+'session='+encodeURIComponent(session));
}
$('end').onclick=()=>run(async()=>{await end();window.scrollTo(0,0)});
$('contact').onsubmit=e=>{
 e.preventDefault();run(async()=>{
  await end();
  const data=Object.fromEntries(new FormData(e.target));Object.assign(data,{id,apartment});if(session)data.session=session;
  await request('appeals',data);
  e.target.hidden=true;$('feedback').textContent='Обращение принято. Номер '+id;
  $('context').textContent='Ваши данные переданы в отдел продаж.';
  $('feedback').scrollIntoView({block:'center'});
  if(!session){attached();document.querySelector('h1').textContent='Обращение принято';$('context').textContent='Обращение отправлено без осмотра.'}
 });
};
