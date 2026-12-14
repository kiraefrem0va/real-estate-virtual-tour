#version 300 es
layout(location=0) in vec3 pos;
layout(location=1) in vec3 nrm;
layout(location=2) in vec3 albedo;
layout(location=3) in vec2 spec;
uniform vec3 origin, eye;
uniform vec2 heading;
uniform vec4 q,fov;
out vec3 p,n,c;
out vec2 tags;
void main(){
 vec3 d=pos-origin;
 vec3 v=vec3(dot(d.xy,vec2(heading.x,-heading.y)),d.z,-dot(d.xy,heading.yx))-eye;
 v+=2.*cross(q.xyz,cross(q.xyz,v)+q.w*v);
 gl_Position=vec4((2.*v.xy+(fov.yw+fov.xz)*v.z)/(fov.yw-fov.xz),-1.001*v.z-.06003,-v.z);
 p=pos;n=nrm;c=albedo;tags=spec;
}
