#pragma once
#include <vector>
#include <utility>
#include <cstddef>
namespace panther {
struct Vec2 { double x=0,y=0; Vec2 operator+(Vec2 v)const{return {x+v.x,y+v.y};} Vec2 operator-(Vec2 v)const{return {x-v.x,y-v.y};} Vec2 operator*(double s)const{return {x*s,y*s};} };
struct Ball { Vec2 position; Vec2 velocity; bool active=true; double spin=0; };
struct Settings { double width=2.54,height=1.27,radius=0.028575,restitution=0.88,railRestitution=0.82,rollingFriction=0.42,pocketRadius=0.073,spinDecay=2.0,spinCurve=0.012; };
struct Sample { double time; std::vector<Vec2> positions; std::vector<bool> active; };
struct ShotPlan { bool valid=false; std::size_t target=0,pocket=0; Vec2 direction{}; double speed=0,spin=0; double score=-1e9; };
struct AssistOptions { bool autoAim=true,autoPlay=true,autoPocket=true,autoPower=true,autoSpin=true; double fixedSpeed=2.0,fixedSpin=0; std::size_t fixedPocket=0; };
class PoolEngine {
public:
 explicit PoolEngine(Settings settings = {});
 void setBalls(std::vector<Ball> balls);
 const std::vector<Ball>& balls() const { return balls_; }
 const Settings& settings() const { return settings_; }
 std::vector<Vec2> pockets() const;
 void shoot(std::size_t ballIndex, Vec2 direction, double speed);
 void shoot(std::size_t ballIndex, Vec2 direction, double speed, double spin);
 void step(double dt);
 std::vector<Sample> predict(double seconds,double dt=1.0/120.0) const;
 ShotPlan planShot(std::size_t cueIndex=0,AssistOptions options={}) const;
 bool autoPlay(std::size_t cueIndex=0,AssistOptions options={});
private:
 Settings settings_;
 std::vector<Ball> balls_;
};
}
