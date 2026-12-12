// Размеры и высоты учебной квартиры в метрах. Оси браузера: X вправо, Y вверх, Z к зрителю.
export const rooms=[['hall','Прихожая'],['kitchen','Кухня-гостиная'],['bedroom','Спальня'],['bath','Санузел']];
export const finishes=[['light','Светлая'],['wood','Дерево'],['dark','Графит']];
const palette=[[.80,.73,.60],[.47,.29,.15],[.28,.30,.31]];
const positions=[[-2.75,2.05],[.8,2.05],[.45,-1.45],[-2.75,-1.45]];
const walls=[.87,.85,.77],wood=[.50,.32,.18],teal=[.24,.47,.45],white=[.94,.92,.84];
function geometry(){
    const boxes=[];
    const box=(x,y,z,w,h,d,color,room=-1)=>boxes.push({x,y,z,w,h,d,color,room});
    [[-3,1.75,3],[1.5,1.75,6],[1.5,-1.75,6],[-3,-1.75,3]].forEach(([x,z,w],i)=>box(x,-.05,z,w,.1,3.5,palette[0],i));
    box(0,2.85,0,9,.1,7,white);
    for(const x of [-4.5,4.5]) box(x,1.4,0,.1,2.8,7,walls);
    for(const z of [-3.5,3.5]) box(0,1.4,z,9,2.8,.1,walls);
    for(const z of [-3,-.45,.45,3]) box(-1.5,1.4,z,.1,2.8,.9,walls);
    for(const [x,w] of [[-4,1],[-1.8,1.2],[2.7,3.6]]) box(x,1.4,0,w,2.8,.1,walls);
    box(3.65,.44,1.8,.7,.88,2.9,wood);box(3.65,.91,1.8,.74,.06,2.94,white);
    box(1.75,.24,3,1.85,.48,.75,teal);box(1.75,.54,3.32,1.85,.60,.12,teal);
    box(2.3,.22,-2,1.6,.44,2.1,wood);box(2.3,.50,-2,1.54,.18,2.02,white);box(2.3,.65,-2.8,1.05,.12,.38,teal);
    box(-3.47,.24,-2.7,1.45,.48,.70,white);box(-3.47,.49,-2.7,1.25,.04,.53,teal);
    box(-3.97,.45,2.1,.56,.90,1.3,wood);
    const glass=[.62,.76,.82],brass=[.74,.61,.40],ink=[.14,.20,.27];
    for(let i=0;i<5;i++){
        const z=2.96-.58*i;
        box(3.28,.44,z,.04,.85,.56,teal); box(3.24,.75,z,.04,.02,.24,brass);
        box(4.22,2.01,z,.38,.75,.56,white); box(4.01,1.71,z,.03,.02,.23,brass);
    }
    box(4.43,1.26,1.8,.02,.63,2.89,glass);box(3.6,.95,1.1,.48,.03,.68,ink);
    box(2.3,.65,-3.18,1.7,1.3,.09,teal);
    for(const x of [1.15,3.45]){
        box(x,.31,-2.88,.48,.62,.48,wood);box(x,.79,-2.88,.05,.34,.05,brass);box(x,1.05,-2.88,.28,.22,.28,white);
    }
    for(const z of [-3.43,3.43]){
        box(0,.06,z,8.9,.12,.04,white);box(0,2.7,z,8.9,.08,.05,white);
    }
    for(const x of [2.3,-3]){
        box(x,1.71,-3.42,1.26,1.32,.05,wood);box(x,1.71,-3.38,1.16,1.22,.04,glass);
        box(x,1.71,-3.35,.04,1.21,.03,white);box(x,1.85,-3.35,1.16,.04,.03,white);
    }
    box(-4.41,1.64,2.10,.05,1.18,1.05,brass);box(-4.37,1.64,2.1,.03,1.1,.97,glass);
    return boxes;
}
const boxes=geometry();
function mesh(colors){
    const data=[];
    for(const b of boxes){
        const color=b.room<0?b.color:palette[colors[b.room]];
        for(const [axis,sign] of [[0,1],[0,-1],[1,1],[1,-1],[2,1],[2,-1]]){
            const shade=axis===1?(sign===1?1:.87):axis===0?.81:.91;
            for(const [u,v] of [[-1,-1],[1,-1],[1,1],[-1,-1],[1,1],[-1,1]]){
                const p=[0,0,0];p[axis]=sign;p[(axis+1)%3]=u;p[(axis+2)%3]=v;
                data.push(b.x+p[0]*b.w/2,b.y+p[1]*b.h/2,b.z+p[2]*b.d/2,...color.map(x=>x*shade),b.room);
            }
        }
    }
    return new Float32Array(data);
}
function mul(a,b){const c=new Float32Array(16);for(let col=0;col<4;col++)for(let row=0;row<4;row++)for(let k=0;k<4;k++)c[col*4+row]+=a[k*4+row]*b[col*4+k];return c}
function offset(x,y,z){return [1,0,0,0,0,1,0,0,0,0,1,0,x,y,z,1]}
export function viewer(canvas){
    const gl=canvas.getContext('webgl',{antialias:true});
    if(!gl)throw Error('Для просмотра квартиры включите WebGL в браузере.');
    const vs='attribute vec3 pos,color;attribute float room;uniform mat4 vp;varying vec3 c,world;varying float floorId;void main(){world=pos;c=color;floorId=room;gl_Position=vp*vec4(pos,1.);}';
    const fs='precision mediump float;varying vec3 c,world;varying float floorId;void main(){float k=1.;if(floorId>-.5){vec2 tile=fract(world.xz*vec2(1.3,3.));k=.94+.06*step(.035,min(tile.x,tile.y));}gl_FragColor=vec4(c*k,1.);}';
    const program=gl.createProgram();
    for(const [kind,source] of [[gl.VERTEX_SHADER,vs],[gl.FRAGMENT_SHADER,fs]]){
        const shader=gl.createShader(kind);gl.shaderSource(shader,source);gl.compileShader(shader);
        if(!gl.getShaderParameter(shader,gl.COMPILE_STATUS))throw Error(gl.getShaderInfoLog(shader));
        gl.attachShader(program,shader);
    }
    gl.linkProgram(program);if(!gl.getProgramParameter(program,gl.LINK_STATUS))throw Error('Не удалось подготовить сцену');
    gl.useProgram(program);gl.enable(gl.DEPTH_TEST);
    const vbo=gl.createBuffer();gl.bindBuffer(gl.ARRAY_BUFFER,vbo);
    for(const [name,n,start] of [['pos',3,0],['color',3,12],['room',1,24]]){
        const i=gl.getAttribLocation(program,name);gl.enableVertexAttribArray(i);gl.vertexAttribPointer(i,n,gl.FLOAT,false,28,start);
    }
    const vp=gl.getUniformLocation(program,'vp');let count=0,current=0,yaw=0,pitch=0,drag=null,xr=null;
    function draw(mat){gl.uniformMatrix4fv(vp,false,mat);gl.drawArrays(gl.TRIANGLES,0,count)}
    function resize(){if(xr)return;canvas.width=Math.max(1,canvas.clientWidth*devicePixelRatio);canvas.height=Math.max(1,canvas.clientHeight*devicePixelRatio);desktop()}
    function desktop(){
        if(xr)return;const [x,z]=positions[current],a=canvas.width/canvas.height,f=1.25;
        const cy=Math.cos(yaw),sy=Math.sin(yaw),cp=Math.cos(pitch),sp=Math.sin(pitch);
        const camera=[cy,-sy*sp,sy*cp,0,0,cp,sp,0,-sy,-cy*sp,cy*cp,0,0,0,0,1];
        const projection=[f/a,0,0,0,0,f,0,0,0,0,-1.002,-1,0,0,-.1001,0];
        gl.bindFramebuffer(gl.FRAMEBUFFER,null);gl.viewport(0,0,canvas.width,canvas.height);gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);
        draw(mul(projection,mul(camera,offset(-x,-1.60,-z))));
    }
    new ResizeObserver(resize).observe(canvas);
    canvas.onpointerdown=e=>{drag=[e.clientX,e.clientY];canvas.setPointerCapture(e.pointerId)};
    canvas.onpointermove=e=>{if(!drag)return;yaw+=(e.clientX-drag[0])*.009;pitch=Math.max(-1.1,Math.min(1.1,pitch+(e.clientY-drag[1])*.007));drag=[e.clientX,e.clientY];desktop()};
    canvas.onpointerup=canvas.onpointercancel=()=>{drag=null};
    return {
        setRoom(i){if(current!==i||!count){yaw=[-1.53,-1.67,-1.23,.51][i];pitch=-.31}current=i;desktop()},
        setFinishes(colors){const vertices=mesh(colors);count=vertices.length/7;gl.bufferData(gl.ARRAY_BUFFER,vertices,gl.STATIC_DRAW);desktop()},
        async immersive(onSelect,onFinish){
            const session=await navigator.xr.requestSession('immersive-vr',{requiredFeatures:['local-floor']});
            try {
                await gl.makeXRCompatible();const layer=new XRWebGLLayer(session,gl);session.updateRenderState({baseLayer:layer});
                const space=await session.requestReferenceSpace('local-floor');xr=session;
                session.addEventListener('select',e=>onSelect(e.inputSource.handedness));
                session.addEventListener('end',()=>{xr=null;resize();onFinish()},{once:true});
                function frame(_,frame){if(xr!==session)return;session.requestAnimationFrame(frame);const pose=frame.getViewerPose(space);if(!pose)return;
                    gl.bindFramebuffer(gl.FRAMEBUFFER,layer.framebuffer);gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);
                    for(const eye of pose.views){const v=layer.getViewport(eye);gl.viewport(v.x,v.y,v.width,v.height);
                        const [x,z]=positions[current];draw(mul(eye.projectionMatrix,mul(eye.transform.inverse.matrix,offset(-x,0,-z))));}}
                session.requestAnimationFrame(frame);
            } catch(error){await session.end();throw error}
        }
    };
}
