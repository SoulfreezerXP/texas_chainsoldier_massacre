#pragma once

#include "collision_world.h"

namespace game {
using namespace collision;
using U = unsigned;
extern "C" double sine(double);
extern "C" double cosine(double);

constexpr int W=960,H=540,TerrainUnit=4,Max=14000,EnemyCount=55,RegressionEnemyCount=3;
constexpr double WorldWidth=WorldColumns*ChunkSize,WorldHeight=WorldRows*ChunkSize;
constexpr int TicksPerSecond=120;
constexpr float FixedDt=1.f/TicksPerSecond;
constexpr float Speed=320;
constexpr float BodyHalfExtent=13*.75f,DrillingHalfExtent=14;
constexpr double PlayerWidth=52,PlayerHeight=52;
constexpr float DiagonalScale=.7071067811865475f;
constexpr float SpawnX=1280,SpawnY=1190;
constexpr float StartSpeed=Speed*(8.f/9.f),Acceleration=(Speed-StartSpeed)/.05f;
constexpr float Pi=3.14159265358979323846f,HalfPi=Pi*.5f,TurnSpeed=HalfPi/.15f;
constexpr double MaxAngularPointTravel=1.0;
enum ObjectTag { Wood=1, Steel=2, Furniture=3, Robot=4, PlayerTag=5, SawTag=6 };
inline float min(float a,float b){return a<b?a:b;}
inline float max(float a,float b){return a>b?a:b;}
inline float clamp(float a,float l,float r){return min(max(a,l),r);}
inline float absValue(float a){return a<0?-a:a;}
inline bool isTerrain(int tag){return tag==Wood||tag==Steel||tag==Furniture;}
inline bool isCuttableTerrain(int tag){return tag==Wood||tag==Furniture;}
} // namespace game
