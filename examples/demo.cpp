#include "PoolEngine.hpp"
#include <iostream>
int main(){
 panther::PoolEngine engine;
 engine.setBalls({{{0.45,0.62},{0,0},true},{{1.30,0.62},{0,0},true}});
 engine.shoot(0,{1,0.08},2.1);
 for(const auto& sample:engine.predict(2.0,1.0/120.0)){
  if(sample.time==0||sample.time>1.99)
   std::cout<<"t="<<sample.time<<" cue=("<<sample.positions[0].x<<","<<sample.positions[0].y<<") target=("<<sample.positions[1].x<<","<<sample.positions[1].y<<")\n";
 }
}