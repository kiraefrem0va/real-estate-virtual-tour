#version 300 es
precision highp float;
in vec2 uv;
out vec4 outColor;
uniform sampler2D panel;
uniform vec2 cursor;
uniform float progress;
uniform int srgb;
void main() {
 vec3 c=texture(panel,uv).rgb;
 vec2 p=(uv-cursor)*vec2(1280.,288.);
 float r=length(p);
 if(r<17.) {
   if(r<6.)c=vec3(1.);
   else if(r<9.)c=vec3(.05);
   else if(r>12.)c=atan(p.x,-p.y)+3.141593<6.283186*progress?vec3(.2,.94,.52):vec3(.16,.19,.2);
 }
 outColor=vec4(srgb!=0?pow(c,vec3(2.2)):c,1.);
}
