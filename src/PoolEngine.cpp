#include "PoolEngine.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace panther {
namespace {
double dot(Vec2 a,Vec2 b){return a.x*b.x+a.y*b.y;}
double length(Vec2 a){return std::sqrt(dot(a,a));}
Vec2 normalized(Vec2 a){double l=length(a);return l>1e-12?a*(1.0/l):Vec2{};}
double distance(Vec2 a,Vec2 b){return length(a-b);}
bool finite(Vec2 p){return std::isfinite(p.x)&&std::isfinite(p.y);}
}
PoolEngine::PoolEngine(Settings s):settings_(s){
 if(!std::isfinite(s.width)||!std::isfinite(s.height)||!std::isfinite(s.radius)||
 s.width<=2*s.radius||s.height<=2*s.radius||s.radius<=0||
 s.restitution<0||s.restitution>1||s.railRestitution<0||s.railRestitution>1||
 s.rollingFriction<0||s.pocketRadius<=s.radius||s.spinDecay<0||s.spinCurve<0||
 !std::isfinite(s.pocketRadius)||!std::isfinite(s.rollingFriction)||
 !std::isfinite(s.spinDecay)||!std::isfinite(s.spinCurve))throw std::invalid_argument("Invalid table settings");
}
void PoolEngine::setBalls(std::vector<Ball> b){
 for(const auto& ball:b)if(!finite(ball.position)||!finite(ball.velocity)||!std::isfinite(ball.spin))throw std::invalid_argument("Invalid ball");
 balls_=std::move(b);
}
std::vector<Vec2> PoolEngine::pockets()const{
 return {{0,0},{settings_.width/2,0},{settings_.width,0},
 {0,settings_.height},{settings_.width/2,settings_.height},{settings_.width,settings_.height}};
}
void PoolEngine::shoot(std::size_t index,Vec2 direction,double speed){shoot(index,direction,speed,0);}
void PoolEngine::shoot(std::size_t index,Vec2 direction,double speed,double spin){
 if(index>=balls_.size()||!balls_[index].active||!finite(direction)||!std::isfinite(speed)||!std::isfinite(spin)||speed<0||std::abs(spin)>1||(speed>0&&length(direction)<1e-12))throw std::invalid_argument("Invalid shot");
 balls_[index].velocity=normalized(direction)*speed;
 balls_[index].spin=spin;
}
void PoolEngine::step(double dt){
 if(!std::isfinite(dt)||dt<=0||dt>0.05)throw std::invalid_argument("dt must be in (0,0.05]");
 const double r=settings_.radius;
 double maxSpeed=0;for(const auto& b:balls_)if(b.active)maxSpeed=std::max(maxSpeed,length(b.velocity));
 const int steps=std::max(1,std::min(128,static_cast<int>(std::ceil(maxSpeed*dt/(r*0.45)))));
 const double h=dt/steps;
 const auto holes=pockets();
 for(int sub=0;sub<steps;++sub){
  for(auto& b:balls_){
   if(!b.active)continue;
   const double v=length(b.velocity);
   if(v>0){
    Vec2 tangent{-b.velocity.y/v,b.velocity.x/v};
    b.velocity=b.velocity+tangent*(settings_.spinCurve*b.spin*v*h);
    double now=length(b.velocity),after=std::max(0.0,now-settings_.rollingFriction*h);
    b.velocity=after>1e-6?b.velocity*(after/now):Vec2{};
   }
   b.spin*=std::exp(-settings_.spinDecay*h);
   b.position=b.position+b.velocity*h;
   bool pocketed=false;
   for(const auto& p:holes)if(distance(b.position,p)<=settings_.pocketRadius){b.active=false;b.velocity={};b.spin=0;pocketed=true;break;}
   if(pocketed)continue;
   if(b.position.x<r){b.position.x=r;b.velocity.x=std::abs(b.velocity.x)*settings_.railRestitution;}
   if(b.position.x>settings_.width-r){b.position.x=settings_.width-r;b.velocity.x=-std::abs(b.velocity.x)*settings_.railRestitution;}
   if(b.position.y<r){b.position.y=r;b.velocity.y=std::abs(b.velocity.y)*settings_.railRestitution;}
   if(b.position.y>settings_.height-r){b.position.y=settings_.height-r;b.velocity.y=-std::abs(b.velocity.y)*settings_.railRestitution;}
  }
  for(std::size_t i=0;i<balls_.size();++i)for(std::size_t j=i+1;j<balls_.size();++j){
   auto& a=balls_[i];auto& b=balls_[j];if(!a.active||!b.active)continue;
   Vec2 delta=b.position-a.position;double dist=length(delta);
   if(dist>=2*r)continue;
   Vec2 normal=dist>1e-9?delta*(1.0/dist):Vec2{1,0};
   double overlap=2*r-dist;
   a.position=a.position-normal*(overlap*0.5);
   b.position=b.position+normal*(overlap*0.5);
   double relative=dot(b.velocity-a.velocity,normal);
   if(relative<0){
    double impulse=-(1+settings_.restitution)*relative*0.5;
    a.velocity=a.velocity-normal*impulse;
    b.velocity=b.velocity+normal*impulse;
   }
  }
 }
}
std::vector<Sample> PoolEngine::predict(double seconds,double dt)const{
 if(!std::isfinite(seconds)||seconds<0||seconds>120||!std::isfinite(dt)||dt<=0||dt>0.05)throw std::invalid_argument("Invalid prediction parameters");
 PoolEngine copy=*this;std::vector<Sample> out;
 auto snapshot=[&](double t){Sample s;s.time=t;for(auto& b:copy.balls_){s.positions.push_back(b.position);s.active.push_back(b.active);}out.push_back(std::move(s));};
 snapshot(0);
 double t=0;
 while(t+1e-10<seconds){double h=std::min(dt,seconds-t);copy.step(h);t+=h;snapshot(t);}
 return out;
}
ShotPlan PoolEngine::planShot(std::size_t cueIndex,AssistOptions options)const{
 ShotPlan best;
 if(cueIndex>=balls_.size()||!balls_[cueIndex].active)return best;
 const auto holes=pockets();const auto cue=balls_[cueIndex].position;
 for(std::size_t i=0;i<balls_.size();++i){
  if(i==cueIndex||!balls_[i].active)continue;
  Vec2 target=balls_[i].position;
  for(std::size_t p=0;p<holes.size();++p){
   if(!options.autoPocket && p!=options.fixedPocket)continue;
   Vec2 toPocket=normalized(holes[p]-target);if(length(toPocket)<0.5)continue;
   Vec2 ghost=target-toPocket*(settings_.radius*2);
   Vec2 aim=normalized((options.autoAim?ghost:target)-cue);
   if(length(aim)<0.5)continue;
   double travel=distance(cue,ghost)+distance(target,holes[p]);
   double required=std::sqrt(std::max(0.0,2*settings_.rollingFriction*travel));
   for(double boost:{1.1,1.35,1.7,2.1}){
    double speed=options.autoPower?std::clamp(required*boost+0.25,0.35,5.0):options.fixedSpeed;
    for(double spin:(options.autoSpin?std::vector<double>{0,-0.3,0.3}:std::vector<double>{options.fixedSpin})){
     if(!std::isfinite(speed)||speed<0||!std::isfinite(spin)||std::abs(spin)>1)continue;
     PoolEngine trial=*this;trial.shoot(cueIndex,aim,speed,spin);
     for(int frame=0;frame<960;++frame){
      trial.step(1.0/120.0);
      bool moving=false;for(auto& b:trial.balls_)if(b.active&&length(b.velocity)>1e-5){moving=true;break;}
      if(!moving)break;
     }
     bool sunk=!trial.balls_[i].active;
     bool scratch=!trial.balls_[cueIndex].active;
     double score=(sunk?1000.0:0.0)-(scratch?1100.0:0.0);
     if(!sunk)score-=distance(trial.balls_[i].position,holes[p])*15;
     if(!options.autoPocket)score-=p*0.0001;
     score-=speed*0.2;
     if(score>best.score){best={true,i,p,aim,speed,spin,score};}
    }
   }
  }
 }
 return best;
}
bool PoolEngine::autoPlay(std::size_t cueIndex,AssistOptions options){
 if(!options.autoPlay)return false;
 ShotPlan plan=planShot(cueIndex,options);
 if(!plan.valid)return false;
 shoot(cueIndex,plan.direction,plan.speed,plan.spin);
 return true;
}
}
