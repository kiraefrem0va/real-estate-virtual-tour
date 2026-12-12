// Прогулка по трёхмерной модели в координатах К-12 или К-27.
import {studio,nodes,setFinish} from './scene.js';
function zone(x,y){
 if(!studio)return x< -1.5?(y>=0?3:0):(y>=0?2:1);
 if(x>=3.8)return 4;
 if(x< -1.65)return y>=.45?3:0;
 return x<.65&&y>=.25?2:1;
}
const {sin,cos,PI,abs}=Math;
export async function makeWalk(canvas,selected,crossing){
 const res=await fetch(studio?'/views/studio.csv':'/views/interior.csv');
 if(!res.ok)throw Error('Не удалось загрузить модель квартиры.');
 const rows=(await res.text()).trim().split(/\r?\n/);
 const vertices=[],blocks=[];
 for(const text of rows){
  const [kind,...fields]=text.split(',');
  const [x,y,z,w,h,d,rx,ry,rz,r,g,b,floor,id]=fields.map(Number);
  if(floor<0&&z+d/2>.09&&z-d/2<1.7&&w>.01&&h>.01)blocks.push([x,y,w/2+.17,h/2+.17]);
  const rotate=function(a){
   for(const [j,k,t] of [[1,2,rx],[2,0,ry],[0,1,rz]]){
    const u=a[j],v=a[k];a[j]=u*cos(t)-v*sin(t);a[k]=u*sin(t)+v*cos(t);
   }
   return a;
  };
  function add(p,n){
   p=rotate([p[0]*w/2,p[1]*h/2,p[2]*d/2]);n=rotate([...n]);
   vertices.push(x+p[0],y+p[1],z+p[2],...n,r,g,b,floor,id);
  }
  if(kind==='box'){
   for(let j=0;j<3;j++)for(const sign of [-1,1]){
    let n=[0,0,0];n[j]=sign;
    for(const [a,b] of [[-1,-1],[1,-1],[1,1],[-1,-1],[1,1],[-1,1]]){
     const p=[...n];p[(j+1)%3]=a;p[(j+2)%3]=b;add(p,n);
    }
   }
  }else{
   const cylinder=kind==='cyl',steps=cylinder?1:8;
   for(let l=0;l<steps;l++)for(let k=0;k<16;k++){
    for(const [a,b] of [[0,0],[1,0],[1,1],[0,0],[1,1],[0,1]]){
     const t=(k+a)*PI/8,ph=PI*((l+b)/steps-.5);
     const radial=[cos(t),sin(t),0],p=cylinder?[cos(t),sin(t),2*b-1]:[cos(t)*cos(ph),sin(t)*cos(ph),sin(ph)];
     add(p,cylinder?radial:p);
    }
    if(cylinder)for(const z of [-1,1]){
     add([0,0,z],[0,0,z]);
     for(const a of [k,k+1])add([cos(a*PI/8),sin(a*PI/8),z],[0,0,z]);
    }
   }
  }
 }
 const gl=canvas.getContext('webgl',{antialias:true});
 if(!gl)throw Error('Для ходьбы требуется WebGL. Можно продолжить панорамный осмотр.');
 const program=gl.createProgram();
 function shader(type,source){
  const s=gl.createShader(type);gl.shaderSource(s,source);gl.compileShader(s);
  if(!gl.getShaderParameter(s,gl.COMPILE_STATUS))throw Error(gl.getShaderInfoLog(s));
  gl.attachShader(program,s);
 }
 shader(gl.VERTEX_SHADER,`attribute vec3 pos,nrm,albedo;attribute vec2 spec;
  uniform vec3 eye,view; varying vec3 p,n,c;varying vec2 tags;
  void main(){
   float a=view.x,b=view.y;
   vec3 front=vec3(sin(a)*cos(b),cos(a)*cos(b),sin(b));
   vec3 right=vec3(cos(a),-sin(a),0.);
   vec3 v=pos-eye;float z=dot(v,front);
   gl_Position=vec4(dot(v,right)/(.74*view.z),dot(v,cross(right,front))/.74,z*1.0008-.064,z);
   p=pos;n=nrm;c=albedo;tags=spec;
  }`);
 shader(gl.FRAGMENT_SHADER,`precision highp float;varying vec3 p,n,c;varying vec2 tags;uniform vec4 finish;uniform float balcony;uniform float studioPlan;
 void main(){
  vec3 N=normalize(n),color=c;float id=tags.y;
  vec3 point=p+N*.08;
  float zone=point.x< -1.5?(point.y>0.?3.:0.):(point.y>0.?2.:1.);
  if(studioPlan>.5)zone=point.x>=3.8?4.:(point.x< -1.65?(point.y>=.45?3.:0.):(point.x<.65&&point.y>=.25?2.:1.));
  if(tags.x>-.5)zone=tags.x;
  float f=zone<.5?finish.x:zone<1.5?finish.y:zone<2.5?finish.z:zone<3.5?finish.w:balcony;
  if(tags.x>-.5){
   if(f>.5)color=f>1.5?vec3(.10,.12,.15):vec3(.42,.2,.08);
   if(studioPlan>.5)color=f>1.5?vec3(.31,.31,.30):(f>.5?vec3(.53,.43,.32):vec3(.71,.69,.65));
   color*=.94+.045*sin(p.y*362.+3.*sin(p.x*3.));
  }else if(id<.5&&abs(N.z)<.2&&f>.5)color=f>1.5?vec3(.27,.30,.34):vec3(.58,.42,.29);
  if(studioPlan>.5&&tags.x<-.5&&id<.5&&abs(N.z)<.2)color=f>1.5?vec3(.44,.46,.47):(f>.5?vec3(.70,.61,.49):vec3(.83,.82,.79));
  vec3 lamp=vec3(studioPlan>.5?2.7:4.15,sign(p.y)*1.58,2.)-p;
  float side=max(0.,dot(N,normalize(lamp)));
  vec3 light=vec3(.60,.54,.49)*(.86+.26*N.z)+vec3(.77,.85,1.)*side*3./(2.+dot(lamp,lamp));
  float shade=.74+.26*smoothstep(0.,.39,p.z+.22*abs(N.z));
  vec3 rgb=color*light*shade;
  if(abs(id-11.)<.1||abs(id-12.)<.1)rgb=color*2.;
  if(id>18.5)rgb=color*(abs(id-21.)<.1?1.12:.9+.13*N.z);
  gl_FragColor=vec4(sqrt(max(rgb,vec3(0.))),1.);
 }`);
 gl.linkProgram(program);if(!gl.getProgramParameter(program,gl.LINK_STATUS))throw Error('Ошибка отображения модели.');
 gl.useProgram(program);gl.enable(gl.DEPTH_TEST);
 const vbo=gl.createBuffer();gl.bindBuffer(gl.ARRAY_BUFFER,vbo);
 gl.bufferData(gl.ARRAY_BUFFER,new Float32Array(vertices),gl.STATIC_DRAW);
 for(const [name,size,offset] of [['pos',3,0],['nrm',3,12],['albedo',3,24],['spec',2,36]]){
  const i=gl.getAttribLocation(program,name);gl.enableVertexAttribArray(i);gl.vertexAttribPointer(i,size,gl.FLOAT,false,44,offset);
 }
 const loc=s=>gl.getUniformLocation(program,s);
 const eye=loc('eye'),view=loc('view');
 gl.uniform1f(loc('studioPlan'),studio?1:0);
 let x=0,y=0,yaw=0,pitch=-.15,drag,previous=0,waiting=false,frame=0;
 const down=new Set();
 function draw(){
  if(canvas.hidden)return;
  gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);
  gl.uniform3f(eye,x,y,1.55);gl.uniform3f(view,yaw,pitch,canvas.width/canvas.height);
  setFinish(gl,program,selected);gl.drawArrays(gl.TRIANGLES,0,vertices.length/11);
 }
 function resize(){
  canvas.width=Math.max(1,canvas.clientWidth*devicePixelRatio);canvas.height=Math.max(1,canvas.clientHeight*devicePixelRatio);
  gl.viewport(0,0,canvas.width,canvas.height);draw();
 }
 new ResizeObserver(resize).observe(canvas);
 function rotate(dx,dy=0){yaw+=dx;pitch=Math.max(-1.48,Math.min(1.48,pitch+dy));draw()}
 canvas.onpointerdown=e=>{drag=[e.clientX,e.clientY];canvas.setPointerCapture(e.pointerId)};
 canvas.onpointermove=e=>{if(drag){rotate((drag[0]-e.clientX)*.005,(e.clientY-drag[1])*.005);drag=[e.clientX,e.clientY]}};
 canvas.onpointerup=canvas.onpointercancel=()=>{drag=null};
 function open(a,b){
  if(studio){
   if(a< -3.57||a>4.97||abs(b)>2.57)return false;
   if(a>3.57&&a<4.02&&abs(b)>.44)return false;
   if(a>=4.02&&abs(b)>1.18)return false;
  }else if(abs(a)>4.27||abs(b)>3.27)return false;
  return !blocks.some(([u,v,w,h])=>abs(a-u)<w&&abs(b-v)<h);
 }
 function step(now){
  if(canvas.hidden)return;
  const dt=Math.min(.05,(now-previous)/1000);previous=now;
  const f=down.has('KeyW')-down.has('KeyS'),s=down.has('KeyD')-down.has('KeyA');
  const angle=down.has('ArrowRight')-down.has('ArrowLeft');
  if(angle)rotate(1.7*angle*dt);
  if((f||s)&&!waiting){
   const amount=dt*1.65/Math.hypot(f,s),a=x+amount*(sin(yaw)*f+cos(yaw)*s),b=y+amount*(cos(yaw)*f-sin(yaw)*s);
   const oldX=x,oldY=y;
   if(open(a,y))x=a;if(open(x,b))y=b;
   if(zone(x,y)!==zone(oldX,oldY)){
    waiting=true;down.clear();crossing(zone(x,y)).then(ok=>{if(!ok){x=oldX;y=oldY;draw()}waiting=false});
   }
   draw();
  }
  frame=requestAnimationFrame(step);
 }
 function stop(){down.clear();cancelAnimationFrame(frame);canvas.hidden=true}
 window.addEventListener('blur',()=>down.clear());
 window.addEventListener('keyup',e=>down.delete(e.code));
 return {stop,draw,rotate,key:k=>down.add(k),place(i){
  cancelAnimationFrame(frame);down.clear();[x,y,yaw]=nodes[i];pitch=-.17;
  canvas.hidden=false;canvas.focus({preventScroll:true});resize();frame=requestAnimationFrame(step);
 }};
}
