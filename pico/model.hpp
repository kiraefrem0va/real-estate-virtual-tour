#pragma once
#include <array>
#include <vector>
#include <string>
#include <cmath>
#include <stdexcept>
#include <sstream>
using V=std::array<float,3>;
struct Vertex{ V p,n,color;float floor,id; };
static_assert(sizeof(Vertex)==44);
constexpr V spots[2][5]={
 {{-2.75,-1.62,1.58},{.78,-1.69,2.1},{.18,.93,.89},{-2.69,1.39,-.42},{}},
 {{-2.66,-.91,1.57},{.98,-.53,.66},{.02,.48,-.37},{-2.79,1.02,.30},{4.36,-.38,1.29}}};
inline std::vector<Vertex> build(const std::string &text){
 std::vector<Vertex> mesh;
 std::istringstream input(text);
 std::string line;
 while(std::getline(input,line)){
  if(line.empty())continue;
  std::istringstream row(line);
  std::string field,kind;std::getline(row,kind,',');
  float a[14];
  for(auto &value:a){
   if(!std::getline(row,field,','))throw std::runtime_error("Invalid model");
   value=std::stof(field);
  }
  auto add=[&](V p,V n){
   for(int j=0;j<3;j++)p[j]*=.5f*a[j+3];
   for(int j=0;j<3;j++){
    int u=(j+1)%3,v=(j+2)%3;
    float c=cosf(a[6+j]),s=sinf(a[6+j]);
    for(V* b:{&p,&n}){
     float x=(*b)[u],y=(*b)[v];(*b)[u]=x*c-y*s;(*b)[v]=x*s+y*c;
    }
   }
   for(int j=0;j<3;j++)p[j]+=a[j];
   mesh.push_back({p,n,{a[9],a[10],a[11]},a[12],a[13]});
  };
  const int quad[6][2]={{0,0},{1,0},{1,1},{0,0},{1,1},{0,1}};
  if(kind=="box"){
   for(int j=0;j<3;j++)for(int s:{-1,1}){
    V n={};n[j]=s;
    for(auto &ab:quad){
     V p=n;p[(j+1)%3]=2*ab[0]-1;p[(j+2)%3]=2*ab[1]-1;add(p,n);
    }
   }
  }else{
   constexpr float pi=3.141592654f;
   bool cyl=kind=="cyl";int steps=cyl?1:8;
   for(int l=0;l<steps;l++)for(int k=0;k<16;k++){
    for(auto &ab:quad){
     float t=(k+ab[0])*pi/8,ph=pi*((l+ab[1])/float(steps)-.5f);
     V radial={cosf(t),sinf(t),0};
     V p=cyl?V{cosf(t),sinf(t),2.f*ab[1]-1}:V{cosf(t)*cosf(ph),sinf(t)*cosf(ph),sinf(ph)};
     add(p,cyl?radial:p);
    }
    if(cyl)for(float z:{-1.f,1.f}){
     add({0,0,z},{0,0,z});
     for(int i:{k,k+1})add({cosf(i*pi/8),sinf(i*pi/8),z},{0,0,z});
    }
   }
  }
 }
 if(mesh.empty())throw std::runtime_error("Empty model");
 return mesh;
}
struct Controls {
 int apt=0,room=0,hover=-1;
 float styles[2][5]={},u=-1,v=-1,progress=0;
 long long since=0;bool locked=false;
 int style()const{return int(styles[apt][room]);}
 int update(V head,V dir,long long time,bool focus){
  u=v=-1;
  if(focus && dir[2]<-.01f){
   float t=(-1.55f-head[2])/dir[2];
   if(t>0){u=.5f+(head[0]+t*dir[0])/2;v=(-.32f-head[1]-t*dir[1])/.45f;}
  }
  int btn=-1;
  if(u>=0&&u<1&&v>=134.f/288&&v<275.f/288){
   float x=u*4; if(x-int(x)>.03125f&&x-int(x)<.96875f)btn=int(x);
  }
  if(btn!=hover||!focus){hover=btn;since=time;locked=false;}
  progress=btn<0?0:float(time-since)/1.5e9f;
  if(btn<0||locked||time-since<1500000000LL)return -1;
  locked=true;
  return btn;
 }
 void select(int btn){
  if(btn==0)room=(room+1)%(4+apt);
  if(btn==1){float &s=styles[apt][room];s=(int(s)+1)%3;}
  if(btn==2){apt=1-apt;room=0;for(auto &s:styles[apt])s=0;}
 }
};
