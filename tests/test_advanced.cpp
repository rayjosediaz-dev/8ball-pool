#include "PoolEngine.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace panther;
int main(){
 PoolEngine e;assert(e.pockets().size()==6);
 e.setBalls({{{0.085,0.085},{-0.8,-0.8},true}});
 for(int i=0;i<40&&e.balls()[0].active;++i)e.step(1./120);
 assert(!e.balls()[0].active);
 PoolEngine rail;rail.setBalls({{{1.3,0.62},{2,0},true}});
 auto trajectory=rail.predict(3.0);assert(trajectory.size()>100);
 double highest=0;for(auto s:trajectory)highest=std::max(highest,s.positions[0].x);
 assert(highest>2.3);assert(rail.balls()[0].position.x==1.3);
 PoolEngine collision;collision.setBalls({{{0.5,0.5},{0,0},true},{{0.85,0.5},{0,0},true}});
 collision.shoot(0,{1,0},2);for(int i=0;i<90;++i)collision.step(1./120);
 assert(collision.balls()[1].position.x>0.85);
 PoolEngine spinLeft,spinRight;
 spinLeft.setBalls({{{0.5,0.6},{0,0},true}});spinRight.setBalls({{{0.5,0.6},{0,0},true}});
 spinLeft.shoot(0,{1,0},2,-1);spinRight.shoot(0,{1,0},2,1);
 for(int i=0;i<80;++i){spinLeft.step(1./120);spinRight.step(1./120);}
 assert(spinLeft.balls()[0].position.y<spinRight.balls()[0].position.y);
 PoolEngine autoEngine;autoEngine.setBalls({{{0.5,0.5},{0,0},true},{{1.0,0.5},{0,0},true}});
 auto before=autoEngine.balls();auto shot=autoEngine.planShot();
 assert(shot.valid&&shot.target==1&&shot.pocket<6&&shot.speed>0);
 assert(autoEngine.balls()[0].position.x==before[0].position.x);
 assert(autoEngine.autoPlay());assert(std::hypot(autoEngine.balls()[0].velocity.x,autoEngine.balls()[0].velocity.y)>0);
 AssistOptions off;off.autoPlay=false;assert(!autoEngine.autoPlay(0,off));
 std::cout<<"Advanced physics, six pockets, spin, prediction, planner and autoplay passed\n";
}
