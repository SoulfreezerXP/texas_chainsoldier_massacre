#pragma once

// Authored chainsaw bar geometry. No special runtime collision algorithm.
#include "collision_world.h"

struct SawGeometry {
    static constexpr int Start=11, End=69, HalfWidth=12;
    static constexpr int Width=End-Start, Height=2*HalfWidth;
    static constexpr int BarHalfWidth=10;
    static constexpr int TipCenter=Width-BarHalfWidth;
    static constexpr int HousingLength=16;
    static constexpr double ToothRadius=BarHalfWidth-2.5;
    static constexpr double ToothStraight=TipCenter-HousingLength;
    static constexpr double ToothArc=3.14159265358979323846*ToothRadius;
    static constexpr double ToothPathLength=2*ToothStraight+ToothArc;
    static constexpr double ToothPitch=5.0;
    static constexpr double ChainSpeed=85.0;

    // Distance along the exposed chain, measured from the housing along
    // the upper rail, round the nose and back along the lower rail.
    template<class Sin,class Cos>
    static collision::WorldCoordinates toothCenter(double distance,Sin sin,Cos cos) {
        if(distance<=ToothStraight)
            return {HousingLength+distance,HalfWidth-ToothRadius};
        distance-=ToothStraight;
        if(distance<=ToothArc) {
            const double a=distance/ToothRadius;
            return {TipCenter+ToothRadius*sin(a),HalfWidth-ToothRadius*cos(a)};
        }
        return {TipCenter-(distance-ToothArc),HalfWidth+ToothRadius};
    }

    // Sample one-world-unit cells at their centers. Merge occupied cells
    // into the ordinary coarse CollisionShape when the Object is created.
    static unsigned sample(int x,int y) {
        const double dx=x+.5-TipCenter,dy=y+.5-HalfWidth;
        const bool housing=x<17;
        const bool bar=dx<=0?collision::absolute(dy)<BarHalfWidth:dx*dx+dy*dy<=BarHalfWidth*BarHalfWidth;
        return housing||bar?0x71838f:0;
    }
    static int add(collision::CollisionWorld& world,collision::WorldCoordinates position,int tag) {
        return world.addGridObject(position,tag,Width,Height,1,false,sample,{-Start,HalfWidth});
    }
};
