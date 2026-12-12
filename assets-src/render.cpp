// CPU visualisation of the same layout that ApartmentTour reads. Build with C++17.
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <vector>
#include <thread>
#include <atomic>
#include <iostream>
using namespace std;
struct V{
 float x,y,z;
 float& operator[](int i){return (&x)[i];}
 V operator+(V a)const{return {x+a.x,y+a.y,z+a.z};}
 V operator-(V a)const{return {x-a.x,y-a.y,z-a.z};}
 V operator*(float t)const{return {x*t,y*t,z*t};}
 V operator*(V t)const{return {x*t.x,y*t.y,z*t.z};}
 float dot(V a)const{return x*a.x+y*a.y+z*a.z;}
 V norm()const{return *this*(1.f/sqrtf(dot(*this)+1e-18f));}
};
V low(V a,V b){return {min(a.x,b.x),min(a.y,b.y),min(a.z,b.z)};}
V high(V a,V b){return {max(a.x,b.x),max(a.y,b.y),max(a.z,b.z)};}
V abs3(V a){return {fabsf(a.x),fabsf(a.y),fabsf(a.z)};}
V span(float a){return {a,a,a};}
V inv(V a){return {1/a.x,1/a.y,1/a.z};}
V rot(V p,V a){
 for(int i=0;i<3;i++){int j=(i+1)%3,k=(i+2)%3;float u=p[j],v=p[k];
 p[j]=u*cosf(a[i])-v*sinf(a[i]);p[k]=u*sinf(a[i])+v*cosf(a[i]);}return p;
}
struct Ray{V o,d,iv;};
struct Obj{
 V c,h,col,x,y,z,extent;int type,zone,id;float bevel;
 V transform(V a){return {a.dot(x),a.dot(y),a.dot(z)};}
 V world(V a){return x*a.x+y*a.y+z*a.z;}
};
struct Node{V l,h;int first,end,right;};
vector<Obj> objects;
Node nodes[2500];int nn;
int build(int a,int b){
 int i=++nn;Node& n=nodes[i];n={span(1e6),span(-1e6),a,b,0};
 for(int j=a;j<b;j++){auto& s=objects[j];n.l=low(n.l,s.c-s.extent);n.h=high(n.h,s.c+s.extent);}
 if(b-a>3){V d=n.h-n.l;int ax=d.x>d.y?0:1;if(d.z>d[ax])ax=2;
 int mid=(a+b)/2;
 nth_element(objects.begin()+a,objects.begin()+mid,objects.begin()+b,[&](Obj& x,Obj& y){return x.c[ax]<y.c[ax];});
 build(a,mid);n.right=build(mid,b);}
 return i;
}
inline float hitbox(V a,V b,float limit){
 V l=low(a,b),h=high(a,b);
 float t=max(max(l.x,l.y),l.z);return (t<=min(min(h.x,h.y),h.z)&&t<limit&&min(min(h.x,h.y),h.z)>0)?t:1e6;
}
struct Hit{float t;int i;V n;};
Hit trace(V o,V d,float limit=100,bool shadow=false){
 Ray r{o,d,inv(d)};Hit h{limit,-1,{}};
 int stack[48],top=0;stack[top++]=1;
 while(top){
  int i=stack[--top];auto& b=nodes[i];
  if(hitbox((b.l-o)*r.iv,(b.h-o)*r.iv,h.t)>=h.t)continue;
  if(b.right){stack[top++]=i+1;stack[top++]=b.right;continue;}
  for(int j=b.first;j<b.end;j++){
   Obj& s=objects[j];V u=s.transform(o-s.c),v=s.transform(d),iv=inv(v),q=s.h;
   float t=hitbox((q*(-1)-u)*iv,(q-u)*iv,h.t);
   if(t>=h.t||t<.00005)continue;
   V n{};
   if(s.type==0){
    float bevel=s.bevel;V a=q-span(bevel);
    for(int k=0;k<6;k++){
     V p=u+v*t;V diff=p-low(a,high(p,a*(-1)));float len=sqrtf(diff.dot(diff));n=diff.norm();
     if(len<bevel+.00008)break;
     t+=(len-bevel)/max(.25f,-n.dot(v));
    }
    V p=u+v*t;V diff=p-low(a,high(p,a*(-1)));if(diff.dot(diff)>(bevel+.001)*(bevel+.001))continue;
    n=diff.norm();
   }else{
    V p=u*inv(q),w=v*inv(q);if(s.type==2){p.z=0;w.z=0;}
    float A=w.dot(w),B=w.dot(p),C=p.dot(p)-1,D=B*B-A*C;if(D<0)continue;
    float t0=(-B-sqrtf(D))/A,t1=(-B+sqrtf(D))/A;
    if(t0>t)t=t0;
    if(t>t1||t>=h.t)continue;
    n=(p+w*t)*inv(q);
    if(s.type==2){float z=u.z+v.z*t;if(fabs(z)>q.z+.00005)continue;
     if(fabs(z)>q.z-.00005)n={0,0,copysignf(1,z)};}
   }
   if(t<h.t){h={t,j,s.world(n).norm()};if(shadow)return h;}
  }
 }
 return h;
}
thread_local unsigned state=23455;
float rnd(){state^=state<<13;state^=state>>17;state^=state<<5;return (state&0xffffff)*5.96046448e-8f;}
V dir(){float a=rnd()*6.283185f,z=2*rnd()-1,u=sqrtf(1-z*z);return {u*cosf(a),u*sinf(a),z};}
float hash3(float a,float b,float c){
 unsigned v=(int(a)*73856093u)^(int(b)*19349663u)^(int(c)*83492791u);
 v^=v>>16;v*=0x7feb352d;v^=v>>15;return (v&65535)/65535.f;
}
float noise(V p){
 V a{floorf(p.x),floorf(p.y),floorf(p.z)},t=p-a;
 float v=0;
 for(int k=0;k<8;k++){int i=k&1,j=(k>>1)&1,l=(k>>2)&1;v+=hash3(a.x+i,a.y+j,a.z+l)*(i?t.x:1-t.x)*(j?t.y:1-t.y)*(l?t.z:1-t.z);}
 return v;
}
const V white{1,.96,.89},day{.93,.97,1},light{1,.795,.52};
V shade(V p,V n,V eye,Obj& obj,int samples){
 if(obj.id==21)return V{.48f,.78f,1.15f}*(1.9f-.6f*eye.z);
 if(obj.id>=19)return obj.col*(.67f+.25f*n.z+.35f*max(0.f,-n.x));
 if(obj.id==11)return day*(2.45f+p.z*.8f);
 if(obj.id==12)return light*3;
 V base=obj.col;
 if(obj.id==3||obj.id==4||obj.zone>=0){
  V grain=p*V{3,68,31}+span(float(obj.zone));
  base=base*(.71f+.43f*noise(grain)+.21f*noise(grain*3));
 }else base=base*(.91f+.19f*noise(p*(obj.id==9?225.f:75.f)));
 p=p+n*.002f;
 V sum{};float ao=0;bool right=p.x>-1.51f;float y=p.y>0?1.73f:-1.73f;
 for(int k=0;k<samples;k++){
  V d=(dir()+n).norm();Hit a=trace(p,d,2.25f,true);
  ao+=min(1.f,a.t*1.14f);
  V l=right?V{4.255f,y+(rnd()-.5f)*2.16f,.22f+rnd()*2.38f}:V{-2.88f+rnd()-.5f,y+rnd()-.5f,2.62f};
  V v=l-p;float dist=sqrtf(v.dot(v));d=v.norm();
  float cs=max(n.dot(d),0.f);
  if(cs>0&&trace(p,d,dist,true).i<0)
    sum=sum+(right?day:light)*(cs*(right?5.4f:2.f)/(1.45f+dist*dist));
  V q=right?V{.36f+rnd()*2.1f,y+rnd()-.5f,2.66f}:V{-1.58f,y+rnd()-.5f,2.0f};
  v=q-p;dist=sqrtf(v.dot(v));d=v.norm();cs=max(n.dot(d),0.f);
  if(cs>0&&trace(p,d,dist,true).i<0)sum=sum+light*(cs*.85f/(1.12f+dist*dist));
  if(right&&y>0){d=(V{1,.24,.46}+dir()*.035).norm();cs=n.dot(d);
   if(cs>0){Hit sh=trace(p,d);if(sh.i>=0&&objects[sh.i].id==11)sum=sum+light*(cs*2.7f);}}
 }
 ao/=samples;
 V result=(white*((.095f+.39f*ao*ao)*(.77f+.23f*n.z))+sum*(1.f/samples))*base;
 V bounce=eye-n*(2*eye.dot(n));Hit refl=trace(p,bounce);
 if(refl.i>=0){
  Obj& second=objects[refl.i];float spec=obj.id==5||obj.id==6||obj.id==13?.25f:obj.zone>=0?.047f:.014f;
  result=result+second.col*(spec*(second.id==11?1.92f:.53f));
 }
 return result;
}
int main(int argc,char** argv){
 bool studio=argc>11;ifstream in(studio?"unreal/ApartmentTour/Content/Tour/studio.csv":"unreal/ApartmentTour/Content/Tour/interior.csv");string line;
 while(getline(in,line)){
  replace(line.begin(),line.end(),',',' ');istringstream ss(line);string kind;V e;Obj s{};
  ss>>kind>>s.c.x>>s.c.y>>s.c.z>>s.h.x>>s.h.y>>s.h.z>>e.x>>e.y>>e.z>>s.col.x>>s.col.y>>s.col.z>>s.zone>>s.id>>s.bevel;
  s.h=s.h*.5f;s.bevel=min(max(.0002f,s.bevel),min(s.h.x,min(s.h.y,s.h.z))*.96f);
  s.x=rot({1,0,0},e);s.y=rot({0,1,0},e);s.z=rot({0,0,1},e);
  s.extent=abs3(s.x)*s.h.x+abs3(s.y)*s.h.y+abs3(s.z)*s.h.z;
  s.type=kind=="box"?0:kind=="orb"?1:2;objects.push_back(s);
 }
 if(objects.empty())return 2;
 build(0,objects.size());
 string name=argv[1];int w=atoi(argv[2]),h=atoi(argv[3]),samples=atoi(argv[4]);
 V cam{float(atof(argv[5])),float(atof(argv[6])),float(atof(argv[7]))};
 float yaw=atof(argv[8]),pitch=atof(argv[9]),scale=atof(argv[10]);
 V right{cosf(yaw),-sinf(yaw),0},forward{sinf(yaw)*cosf(pitch),cosf(yaw)*cosf(pitch),sinf(pitch)},up{-sinf(yaw)*sinf(pitch),-cosf(yaw)*sinf(pitch),cosf(pitch)};
 vector<unsigned char> buf(w*h*3),mask(w*h);
 atomic<int> row=0;
 auto worker=[&]{
  for(int j;(j=row++)<h;){
   state=8321345u+j*823u;
   for(int i=0;i<w;i++){
    float u=((i+.5f)/w-.5f)*2,v=(.5f-(j+.5f)/h)*2;
    float a=u*3.14159265f,b=v*1.57079633f;
    V ray=scale>0?(right*(u*scale)+up*(v*scale*h/w)+forward).norm():V{sinf(a)*cosf(b),cosf(a)*cosf(b),sinf(b)};
    Hit hit=trace(cam,ray);V color=white;
    if(hit.i>=0){
     auto& obj=objects[hit.i];color=shade(cam+ray*hit.t,hit.n,ray,obj,samples);
     V point=cam+ray*hit.t+hit.n*.08f;
     int zone=studio?(point.x>=3.8f?4:point.x<-1.65f?(point.y>=.45f?3:0):(point.x<.65f&&point.y>=.25f?2:1)):point.x<-1.5f?(point.y>0?3:0):(point.y>0?2:1);
     mask[j*w+i]=obj.zone>=0?obj.zone+1:obj.id==0 && fabs(hit.n.z)<.2f ? zone+(studio?9:5):0;
    }
    for(int c=0;c<3;c++){
     float val=color[c]*1.18f;
     val=val*(2.51f*val+.03f)/(val*(2.43f*val+.59f)+.14f);
     buf[(j*w+i)*3+c]=int(powf(clamp(val,0.f,1.f),.48f)*255+.5f);
    }
   }
  }
 };
 vector<thread> threads;for(int k=0;k<7;k++)threads.emplace_back(worker);for(auto& t:threads)t.join();
 ofstream f(name+".ppm",ios::binary);f<<"P6\n"<<w<<" "<<h<<"\n255\n";f.write((char*)buf.data(),buf.size());
 ofstream m(name+".pgm",ios::binary);m<<"P5\n"<<w<<" "<<h<<"\n255\n";m.write((char*)mask.data(),mask.size());
}
