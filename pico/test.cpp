#include "model.hpp"
#include <fstream>
#include <cassert>
#include <iostream>
int main(){
 Controls c;
 for(int i=0;i<2;i++){
  std::ifstream f(i?"assets/studio.csv":"assets/interior.csv");
  auto m=build(std::string(std::istreambuf_iterator<char>(f),{}));
  assert(m.size()%3==0);
  for(auto &v:m)for(float x:v.p)assert(std::isfinite(x));
  std::cout<<m.size()/3<<" triangles\n";
  assert(c.apt==i);
  for(int j=0;j<4+i;j++){
   assert(c.room==j);
   for(int k=0;k<3;k++){assert(c.style()==k);c.select(1);}
   assert(c.style()==0);c.select(0);
  }
  assert(c.room==0);c.select(2);
 }
 for(int i=0;i<4;i++){
  V d={-.75f+i*.5f,-.64f,-1.55f};
  assert(c.update({},d,1,true)==-1);
  assert(c.update({},d,1499999999,true)==-1);
  assert(c.update({},d,1500000001,true)==i);
  assert(c.update({},d,5000000000,true)==-1);
  assert(c.update({},d,6000000000,false)==-1);
  assert(c.update({},d,7000000000,true)==-1);
  assert(c.update({},{0,0,-1},9000000000,true)==-1);
 }
 std::cout<<"Both routes, finishes, dwell, lockout, focus PASS\n";
}
