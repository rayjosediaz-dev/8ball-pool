#pragma once
#include <vector>
#include <utility>
#include <cstddef>
namespace panther {
struct Vec2 { double x=0,y=0; Vec2 operator+(Vec2 v)const{return {x+v.x,y+v.y};} Vec2 operator-(Vec2 v)const{return {x-v.x,y-v.y};} Vec2 operator*(double s)const{return {x*s,y*s};} };
struct Ball { Vec2 position; Vec2 velocity; bool active=true; };
struct Settings { double width=2.54,height=1.27,radius=0.028575,restitution=0.88,railRestitution=0.82,rollingFriction=0.42; };
struct Sample { double time; std::vector<Vec2> positions; };
class PoolEngine {
public:
 explicit PoolEngine(Settings settings = {});
 void setBalls(std::vector<Ball> balls);
 const std::vector<Ball>& balls() const { return balls_; }
 void shoot(std::size_t ballIndex, Vec2 direction, double speed);
 void step(double dt);
 std::vector<Sample> predict(double seconds,double dt=1.0/120.0) const;
private:
 Settings settings_;
 std::vector<Ball> balls_;
};
}