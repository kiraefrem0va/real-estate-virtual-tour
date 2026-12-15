#version 300 es
precision highp float;in vec3 p,n,c;in vec2 tags;uniform vec4 finish;uniform float balcony;uniform float studioPlan;
 out vec4 outColor; uniform int srgb;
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
   color*=.94+.022*sin(p.y*175.+3.*sin(p.x*3.));
  }else if(id<.5&&abs(N.z)<.2&&f>.5)color=f>1.5?vec3(.27,.30,.34):vec3(.58,.42,.29);
  if(studioPlan>.5&&tags.x<-.5&&id<.5&&abs(N.z)<.2)color=f>1.5?vec3(.44,.46,.47):(f>.5?vec3(.70,.61,.49):vec3(.83,.82,.79));
  vec3 lamp=vec3(studioPlan>.5?2.7:4.15,sign(p.y)*1.58,2.)-p;
  float side=max(0.,dot(N,normalize(lamp)));
  vec3 light=vec3(.60,.54,.49)*(.86+.26*N.z)+vec3(.77,.85,1.)*side*3./(2.+dot(lamp,lamp));
  float shade=.74+.26*smoothstep(0.,.39,p.z+.22*abs(N.z));
  vec3 rgb=color*light*shade;
  if(abs(id-11.)<.1||abs(id-12.)<.1)rgb=color*2.;
  if(id>18.5)rgb=color*(abs(id-21.)<.1?1.12:.9+.13*N.z);
  outColor=vec4((srgb!=0 ? rgb : sqrt(max(rgb,vec3(0.)))),1.);
 }