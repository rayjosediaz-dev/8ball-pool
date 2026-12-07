#include "PoolEngine.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace panther {
namespace {
double dot(Vec2 a,Vec2 b){return a.x*b.x+a.y*b.y;}
double length(Vec2 a){return std::sqrt(dot(a,a));}
Vec2 normalized(Vec2 a){double l=length(a);return l>1e-12?a*(1.0/l):Vec2{};}
}
PoolEngine::PoolEngine(Settings s):settings_(s){
 if(s.width<=2*s.radius||s.height<=2*s.radius||s.radius<=0||
 s.restitution<0||s.restitution>1||s.railRestitution<0||s.railRestitution>1||
 s.rollingFriction<0)throw std::invalid_argument("Invalid table settings");
}
void PoolEngine::setBalls(std::vector<Ball> b){balls_=std::move(b);}
void PoolEngine::shoot(std::size_t index,Vec2 direction,double speed){
 if(index>=balls_.size()||!balls_[index].active||speed<0)throw std::invalid_argument("Invalid shot");
 balls_[index].velocity=normalized(direction)*speed;
}
void PoolEngine::step(double dt){
 if(dt<=0||dt>0.05)throw std::invalid_argument("dt must be in (0,0.05]");
 const double r=settings_.radius;
 for(auto& b:balls_){
  if(!b.active)continue;
  const double v=length(b.velocity);
  if(v>0){double after=std::max(0.0,v-settings_.rollingFriction*dt);
   b.velocity=after>1e-6?b.velocity*(after/v):Vec2{};}
  b.position=b.position+b.velocity*dt;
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
std::vector<Sample> PoolEngine::predict(double seconds,double dt)const{
 if(seconds<0||seconds>120||dt<=0||dt>0.05)throw std::invalid_argument("Invalid prediction parameters");
 PoolEngine copy=*this;std::vector<Sample> out;
 auto snapshot=[&](double t){Sample s;s.time=t;for(auto& b:copy.balls_)s.positions.push_back(b.position);out.push_back(std::move(s));};
 snapshot(0);
 double t=0;
 while(t+1e-10<seconds){double h=std::min(dt,seconds-t);copy.step(h);t+=h;snapshot(t);}
 return out;
}
}