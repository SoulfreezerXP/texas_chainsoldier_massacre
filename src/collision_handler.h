#pragma once

#include "game_types.h"

namespace game {
// Shared geometry and movement queries. Gameplay supplies its blocking policy.
class CollisionHandler {
    CollisionWorld geometry{};
public:
    CollisionWorld& world(){return geometry;}
    const CollisionWorld& world() const{return geometry;}
    void reset(){geometry.clear();}
    template<class Blocks>
    bool tryMove(int id,WorldCoordinates target,Bounds limits,Blocks blocks) {
        if(target.x<limits.left||target.y<limits.top||target.x>limits.right||target.y>limits.bottom)
            return false;
        const auto old=geometry.objects[id];
        geometry.setPose(id,target,old.rotation,old.cosine,old.sine);
        const bool blocked=geometry.visit(geometry.objectBounds(id),id,[&](int chunk){
            return blocks(geometry.objects[geometry.chunks[chunk].objectId].tag)
                &&geometry.objectOverlapsChunk(id,chunk);
        });
        if(blocked)geometry.setPose(id,old.position,old.rotation,old.cosine,old.sine);
        return !blocked;
    }
    int materialAt(double x,double y) {
        if(x<0||y<0||x>=WorldWidth||y>=WorldHeight)return Steel;
        int result=0;
        geometry.visit({x,y,x,y},-1,[&](int chunk){
            const int tag=geometry.objects[geometry.chunks[chunk].objectId].tag;
            if(!isTerrain(tag)||!geometry.contains(chunk,{x,y}))return false;
            result=tag;return true;
        });
        return result;
    }
};
} // namespace game
