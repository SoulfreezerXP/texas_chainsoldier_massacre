#pragma once

// Authored chainsaw bar geometry. No special runtime collision algorithm.
#include "collision_world.h"

struct SawGeometry {
    static constexpr int Start=11, End=65, HalfWidth=17;
    static constexpr int Width=End-Start, Height=2*HalfWidth;
    static constexpr int TipCenter=Width-HalfWidth;

    // Sample one-world-unit cells at their centers. Merge occupied cells
    // into the ordinary coarse CollisionShape when the Object is created.
    static unsigned sample(int x,int y) {
        const double dx=x+.5-TipCenter,dy=y+.5-HalfWidth;
        return dx<=0 || dx*dx+dy*dy<=HalfWidth*HalfWidth ? 0x71838f : 0;
    }
    static int add(collision::CollisionWorld& world,collision::WorldCoordinates position,int tag) {
        return world.addGridObject(position,tag,Width,Height,1,false,sample,{-Start,HalfWidth});
    }
};
