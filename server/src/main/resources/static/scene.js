// Маска кодирует помещение и вид поверхности в панорамах двух квартир.
export const studio=new URLSearchParams(location.search).get('apt')==='K-27';
export const rooms=studio?[['hall27','Прихожая'],['living27','Кухня-гостиная'],['sleep27','Спальная зона'],['bath27','Санузел'],['balcony27','Балкон']]:[['hall','Прихожая'],['kitchen','Кухня-гостиная'],['bedroom','Спальня'],['bath','Санузел']];
export const finishes=studio?[['basic','Мел'],['linen','Лён'],['mineral','Камень']]:[['light','Светлая'],['wood','Дерево'],['dark','Графит']];
export const nodes=studio
 ? [[-2.66,-.91,1.57],[.98,-.53,.66],[.02,.48,-.37],[-2.79,1.02,.30],[4.36,-.38,1.29]]
 : [[-2.75,-1.62,-2.95],[.78,-1.69,2.1],[.18,.93,.89],[-2.69,1.39,-.42]];
export function setFinish(gl,program,selected){
 gl.uniform4fv(gl.getUniformLocation(program,'finish'),selected.slice(0,4));
 gl.uniform1f(gl.getUniformLocation(program,'balcony'),selected[4]??0);
}
const load=async path=>{const img=new Image();img.src=path;await img.decode();return img};
export function viewer(canvas){
 const gl=canvas.getContext('webgl',{antialias:false});
 if(!gl)throw Error('Для обзора на 360° нужен браузер с поддержкой WebGL.');
 const program=gl.createProgram();
 function attach(type,s){
  const shader=gl.createShader(type);gl.shaderSource(shader,s);gl.compileShader(shader);
  if(!gl.getShaderParameter(shader,gl.COMPILE_STATUS))throw Error(gl.getShaderInfoLog(shader));
  gl.attachShader(program,shader);
 }
 attach(gl.VERTEX_SHADER,'attribute vec2 p; varying vec2 uv;void main(){uv=p;gl_Position=vec4(p,0.,1.);}');
 attach(gl.FRAGMENT_SHADER,`precision highp float;
 varying vec2 uv;
 uniform sampler2D photo,mask;
 uniform vec4 finish;uniform float balcony;
 uniform vec3 camera;
 void main(){
   float a=camera.x,b=camera.y;
   vec3 front=vec3(sin(a)*cos(b),cos(a)*cos(b),sin(b));
   vec3 right=vec3(cos(a),-sin(a),0.);
   vec3 up=cross(right,front);
   vec3 ray=normalize(front+.74*(right*uv.x*camera.z+up*uv.y));
   vec2 point=vec2(.5+atan(ray.x,ray.y)/6.2831853,.5-asin(ray.z)/3.14159265);
   vec3 c=texture2D(photo,point).rgb;
   float m=floor(255.*texture2D(mask,point).r+.5);
   if(m>.5){
     float offset=${studio?'8.':'4.'};
     bool wall=m>offset+.5;
     if(wall)m-=offset;
     float f=m<1.5?finish.x:m<2.5?finish.y:m<3.5?finish.z:m<4.5?finish.w:balcony;
     if(${studio?'true':'false'}){
       if(f>1.5)c=vec3(.71,.73,.75)*dot(c,vec3(.3,.55,.15));
       else if(f>.5)c*=vec3(.94,.88,.79);
     }else if(wall){
       if(f>1.5)c*=vec3(.62,.67,.725);
       else if(f>.5)c*=vec3(.89,.82,.75);
     }else if(f>1.5)c=vec3(.39,.406,.423)*dot(c,vec3(.3,.55,.15));
     else if(f>.5)c*=vec3(.76,.58,.41);
   }
   gl_FragColor=vec4(c,1.);
 }`);
 gl.linkProgram(program);
 if(!gl.getProgramParameter(program,gl.LINK_STATUS))throw Error('Не удалось подготовить обзор');
 gl.useProgram(program);
 const vbo=gl.createBuffer();gl.bindBuffer(gl.ARRAY_BUFFER,vbo);
 gl.bufferData(gl.ARRAY_BUFFER,new Float32Array([-1,-1,3,-1,-1,3]),gl.STATIC_DRAW);
 const p=gl.getAttribLocation(program,'p');gl.enableVertexAttribArray(p);gl.vertexAttribPointer(p,2,gl.FLOAT,false,0,0);
 const field=n=>gl.getUniformLocation(program,n);
 const angle=field('camera');
 const textures=['photo','mask'].map((name,i)=>{
   const tex=gl.createTexture();gl.activeTexture(gl.TEXTURE0+i);gl.bindTexture(gl.TEXTURE_2D,tex);
   gl.uniform1i(field(name),i);
   for(const flag of [gl.TEXTURE_WRAP_S,gl.TEXTURE_WRAP_T])gl.texParameteri(gl.TEXTURE_2D,flag,gl.CLAMP_TO_EDGE);
   for(const flag of [gl.TEXTURE_MIN_FILTER,gl.TEXTURE_MAG_FILTER])gl.texParameteri(gl.TEXTURE_2D,flag,i?gl.NEAREST:gl.LINEAR);
   return tex;
 });
 let yaw=0,pitch=0,drag=null,room=-1;
 const cache=new Map();
 async function prepare(i){
   if(!cache.has(i))cache.set(i,Promise.all(['jpg','png'].map(ext=>load('/views/room-'+(studio?4+i:i)+'.'+ext))));
   try{return await cache.get(i)}catch(e){cache.delete(i);throw Error('Не удалось загрузить интерьер. Попробуйте ещё раз.')}
 }
 function draw(){
  if(room<0)return;
  gl.uniform3f(angle,yaw,pitch,canvas.width/canvas.height);
  gl.drawArrays(gl.TRIANGLES,0,3);
 }
 function resize(){
  const density=Math.min(2,devicePixelRatio);
  canvas.width=Math.max(1,canvas.clientWidth*density);canvas.height=Math.max(1,canvas.clientHeight*density);
  gl.viewport(0,0,canvas.width,canvas.height);draw();
 }
 function rotate(x,y=0){yaw+=x;pitch=Math.max(-1.43,Math.min(1.43,pitch+y));draw()}
 new ResizeObserver(resize).observe(canvas);
 canvas.onpointerdown=e=>{drag=[e.clientX,e.clientY];canvas.setPointerCapture(e.pointerId)};
 canvas.onpointermove=e=>{if(!drag)return;rotate((drag[0]-e.clientX)*.005,(e.clientY-drag[1])*.005);drag=[e.clientX,e.clientY]};
 canvas.onpointerup=canvas.onpointercancel=()=>{drag=null};
 canvas.onkeydown=e=>{
  const moves={ArrowLeft:[-.22,0],ArrowRight:[.22,0],ArrowDown:[0,-.17],ArrowUp:[0,.17]};
  if(moves[e.key]){e.preventDefault();rotate(...moves[e.key])}
 };
 return {prepare,rotate,
  show(i,imgs,selected){
   if(room!==i){
    room=i;yaw=nodes[i][2];pitch=-.23;
    textures.forEach((tex,n)=>{
     gl.activeTexture(gl.TEXTURE0+n);gl.bindTexture(gl.TEXTURE_2D,tex);
     gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA,gl.RGBA,gl.UNSIGNED_BYTE,imgs[n]);
    });
   }
   setFinish(gl,program,selected);resize();
  },
  floor(selected){setFinish(gl,program,selected);pitch=Math.min(pitch,-.46);draw()}
 };
}
