#pragma once

#include "collision_handler.h"
#include "renderer.h"

namespace game {
enum class ParticleKind { Debris, Blood, Fragment };
class ParticleSystem {
    struct Part{float x,y,vx,vy,life,size;U color;ParticleKind kind;};
    struct Stain{float x,y,size;};
    Part parts[Max]{};
    Stain stains[Max]{};
    int np=0,ns=0;
public:
    void reset(){np=ns=0;}
    int size() const{return np;}
    // An emitter provides direction, material and initial velocity.
    void emit(float x,float y,float vx,float vy,float life,float size,U color,ParticleKind kind){
        if(np<Max)parts[np++]={x,y,vx,vy,life,size,color,kind};
    }
    void update(float dt,CollisionHandler& collision){
        int next=0;
        for(int i=0;i<np;++i){
            auto p=parts[i];p.x+=p.vx*dt;p.y+=p.vy*dt;
            const float drag=max(0,1-dt*3);p.vx*=drag;p.vy*=drag;p.life-=dt;
            if(collision.tagAt(p.x,p.y,isTerrain,Steel)){p.x-=p.vx*dt;p.y-=p.vy*dt;p.vx=p.vy=0;}
            if(p.life<=0){if(p.kind==ParticleKind::Blood&&ns<Max)stains[ns++]={p.x,p.y,p.size*2.7f};}
            else parts[next++]=p;
        }
        np=next;
    }
    template<class Target>
    void drawStains(Target& renderer) const {
        for(int i=0;i<ns;++i){const auto& p=stains[i];renderer.texturedQuad({{p.x,p.y},1,0,p.size*.5,p.size*.5},{4,384,112,64,64},.78f);}
    }
    template<class Target>
    void draw(Target& renderer) const {
        for(int i=0;i<np;++i){
            const auto& p=parts[i];const float alpha=min(1,p.life*3);
            if(p.kind==ParticleKind::Debris){renderer.rect(p.x,p.y,p.size,p.size,p.color,alpha);continue;}
            const double speed=__builtin_sqrt(double(p.vx)*p.vx+double(p.vy)*p.vy);
            const double fx=speed>1?p.vx/speed:1,fy=speed>1?p.vy/speed:0;
            const double stretch=p.kind==ParticleKind::Blood?1+minimum(2,speed/90):1.6;
            renderer.texturedQuad({{p.x,p.y},fx,fy,p.size*.5*stretch,p.size*.5},
                {4,p.kind==ParticleKind::Blood?320:448,112,64,64},alpha);
        }
    }
};
} // namespace game
