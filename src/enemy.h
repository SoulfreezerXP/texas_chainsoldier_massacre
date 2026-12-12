#pragma once

#include "collision_handler.h"
#include "renderer.h"

namespace game {
// A short patrol, using the existing destructible humanoid shape.
// No combat AI; damaged geometry remains at the contact position.
class Enemy {
    CollisionHandler& collision;
    int id=-1;
    double homeX=0;
    int direction=1;
public:
    constexpr explicit Enemy(CollisionHandler& handler):collision(handler){}
    int reset(int x,int y,int facing){
        homeX=x-12;direction=facing;
        int cells=0;
        id=collision.world().addGridObject({homeX,double(y-14)},Robot,24,28,2,true,[&](int localX,int localY)->U{
            const int px=localX/2,py=localY/2;
            const bool head=py<5&&px>=3&&px<=8,body=py>=4&&py<=10&&px>=2&&px<=9;
            const bool arms=py>=5&&py<=9&&(px<2||px>9);
            const bool legs=py>=11&&((px>=2&&px<=4)||(px>=7&&px<=9));
            if(!(head||body||arms||legs))return 0;
            ++cells;
            if(head){
                if(py<2||px==3||px==8)return 0x49332b;
                return py==2&&(px==4||px==7)?0x40312c:py==4?0xb47756:0xe1b08a;
            }
            if(arms)return py>=8?0xc38d68:0x66765a;
            if(legs)return py==13?0x292c30:0x3e4650;
            if(px==2||px==9||py==10)return 0x3a4836;
            return (px+py)%4==0?0x81916d:0x58694b;
        });
        return cells;
    }
    const Object& pose() const{return collision.world().objects[id];}
    bool damaged() const{
        const auto& o=pose();
        for(int i=o.firstChunk;i<o.firstChunk+o.chunkCount;++i)
            if(collision.world().chunks[i].fineActive)return true;
        return false;
    }
    void update(float dt){
        if(damaged())return;
        const auto p=pose().position;
        const double x=p.x+direction*36*dt;
        if(absolute(x-homeX)>18){direction=-direction;return;}
        if(!collision.tryMove(id,{x,p.y},{0,0,WorldWidth-24,WorldHeight-28},isTerrain))
            direction=-direction;
    }
    template<class Target>
    void draw(Target& target) const{
        const auto& world=collision.world();
        const auto& o=pose();
        if(!intersects(world.objectBounds(id),target.view()))return;
        if(!damaged())target.rect(o.position.x-2,o.position.y+2,28,28,0x151c17,.3f);
        for(int chunk=o.firstChunk;chunk<o.firstChunk+o.chunkCount;++chunk){
            const auto shape=world.chunks[chunk].layer2;
            for(int i=shape.first;i<shape.first+shape.count;++i){
                const auto& q=world.quads[i];
                if(q.alive)target.quad(world.worldQuad(chunk,q),q.color);
            }
        }
    }
};
} // namespace game
