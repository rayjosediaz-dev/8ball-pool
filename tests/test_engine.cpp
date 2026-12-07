#include "PoolEngine.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
int main(){
 using namespace panther;
 PoolEngine engine;
 engine.setBalls({{{0.5,0.5},{0,0},true},{{0.8,0.5},{0,0},true}});
 auto prior=engine.balls();
 auto path=engine.predict(2.0);
 assert(!path.empty());
 assert(engine.balls()[0].position.x==prior[0].position.x);
 engine.shoot(0,{1,0},2.0);
 for(int i=0;i<70;i++)engine.step(1.0/120.0);
 assert(engine.balls()[1].velocity.x>0.0);
 PoolEngine rail;
 rail.setBalls({{{2.50,0.6},{1.0,0},true}});
 rail.step(0.02);
 assert(rail.balls()[0].velocity.x<0);
 assert(rail.balls()[0].position.x<=2.54-0.028575+1e-8);
 std::cout<<"Physics tests passed\n";
}