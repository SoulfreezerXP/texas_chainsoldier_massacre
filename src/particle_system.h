#pragma once

#include "collision_handler.h"
#include "renderer.h"

namespace game {
class ParticleSystem {
    struct Part{float x,y,vx,vy,life,size;U color;bool oil;};
    struct Stain{float x,y,size;U color;};
    Part parts[Max]{};
    Stain stains[Max]{};
    int np=0,ns=0;
public:
    void reset(){np=ns=0;}
    int size() const{return np;}
    // An emitter provides direction, material and initial velocity.
    void emit(float x,float y,float vx,float vy,float life,float size,U color,bool oil){
        if(np<Max)parts[np++]={x,y,vx,vy,life,size,color,oil};
    }
    void update(float dt,CollisionHandler& collision){
        int next=0;
        for(int i=0;i<np;++i){
            auto p=parts[i];p.x+=p.vx*dt;p.y+=p.vy*dt;
            const float drag=max(0,1-dt*3);p.vx*=drag;p.vy*=drag;p.life-=dt;
            if(collision.tagAt(p.x,p.y,isTerrain,Steel)){p.x-=p.vx*dt;p.y-=p.vy*dt;p.vx=p.vy=0;}
            if(p.life<=0){if(p.oil&&ns<Max)stains[ns++]={p.x,p.y,p.size*2,p.color};}
            else parts[next++]=p;
        }
        np=next;
    }
    template<class Target>
    void drawStains(Target& renderer) const {
        for(int i=0;i<ns;++i){const auto& p=stains[i];renderer.rect(p.x,p.y,p.size,p.size,p.color,.8f);}
    }
    template<class Target>
    void draw(Target& renderer) const {
        for(int i=0;i<np;++i){const auto& p=parts[i];renderer.rect(p.x,p.y,p.size,p.size,p.color,min(1,p.life*3));}
    }
};
} // namespace game
