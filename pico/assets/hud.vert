#version 300 es
uniform vec3 eye;
uniform vec4 q,fov;
out vec2 uv;
void main(){
 uv=vec2(gl_VertexID&1,gl_VertexID>>1);
 vec3 v=vec3((uv.x-.5)*2.,-.32-uv.y*.45,-1.55)-eye;
 v+=2.*cross(q.xyz,cross(q.xyz,v)+q.w*v);
 gl_Position=vec4((2.*v.xy+(fov.yw+fov.xz)*v.z)/(fov.yw-fov.xz),-1.001*v.z-.06003,-v.z);
}
