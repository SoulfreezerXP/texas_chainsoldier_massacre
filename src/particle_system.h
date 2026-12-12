#pragma once

#include "collision_handler.h"
#include "renderer.h"

namespace game {
enum class ParticleKind { Debris, Blood, Fragment };

// Both moving particles and persistent marks use the same authored liquid
// texture and oriented world-space footprint. Landing changes ownership,
// not appearance.
inline constexpr float BloodOpacity=.92f;
inline SpriteFrame bloodFrame(int variant){return {4,256+64*variant,112,64,64};}
struct BloodMark {
    float x,y,halfWidth,halfHeight,fx,fy;
    int variant;
    template<class Target>
    void draw(Target& renderer,float alpha) const {
        renderer.texturedQuad({{x,y},fx,fy,halfWidth,halfHeight},bloodFrame(variant),alpha);
    }
};

class GroundDecals {
    static constexpr int CellSize=32,MarksPerCell=24;
    static constexpr int Columns=(int(WorldWidth)+CellSize-1)/CellSize;
    static constexpr int Rows=(int(WorldHeight)+CellSize-1)/CellSize;
    static constexpr float MaxHalfExtent=24,Life=120,Fade=35;
    struct Mark {BloodMark image;float born;};
    struct Cell {Mark marks[MarksPerCell]{};int used=0;};
    Cell cells[Rows][Columns]{};
    int count=0,sweep=0;
    float clock=0;
    void expire(Cell& cell){
        int next=0;
        for(int i=0;i<cell.used;++i)
            if(clock-cell.marks[i].born<Life)cell.marks[next++]=cell.marks[i];
        count-=cell.used-next;cell.used=next;
    }
public:
    void reset(){for(auto& row:cells)for(auto& cell:row)cell.used=0;count=sweep=0;clock=0;}
    int size() const{return count;}
    void update(float dt){
        clock+=dt;
        // Amortized expiry; no full-world or full-pool scan each tick.
        for(int i=0;i<32;++i){
            expire(cells[sweep/Columns][sweep%Columns]);
            if(++sweep==Rows*Columns)sweep=0;
        }
    }
    void add(BloodMark image){
        if(image.x<0||image.y<0||image.x>=WorldWidth||image.y>=WorldHeight||
           image.halfWidth<=0||image.halfHeight<=0)return;
        image.halfWidth=min(MaxHalfExtent,image.halfWidth);
        image.halfHeight=min(MaxHalfExtent,image.halfHeight);
        auto& cell=cells[int(image.y)/CellSize][int(image.x)/CellSize];
        expire(cell);
        int oldest=0;
        for(int i=0;i<cell.used;++i){
            auto& m=cell.marks[i];
            const float dx=m.image.x-image.x,dy=m.image.y-image.y;
            // Keep overlapping marks organic; merge only near-identical deposits.
            if(dx*dx+dy*dy<1.0f&&m.image.variant==image.variant){
                if(image.halfWidth*image.halfHeight>=m.image.halfWidth*m.image.halfHeight)
                    m.image=image;
                m.born=clock;return;
            }
            if(m.born<cell.marks[oldest].born)oldest=i;
        }
        int index=oldest;
        if(cell.used<MarksPerCell){index=cell.used++;++count;}
        cell.marks[index]={image,clock};
    }
    template<class Target>
    void draw(Target& renderer) const {
        const auto v=renderer.view();
        constexpr float margin=MaxHalfExtent*2;
        const int left=int(maximum(0,(v.left-margin)/CellSize));
        const int top=int(maximum(0,(v.top-margin)/CellSize));
        const int right=int(minimum(Columns-1,(v.right+margin)/CellSize));
        const int bottom=int(minimum(Rows-1,(v.bottom+margin)/CellSize));
        for(int y=top;y<=bottom;++y)for(int x=left;x<=right;++x){
            const auto& cell=cells[y][x];
            for(int i=0;i<cell.used;++i){
                const auto& m=cell.marks[i];
                const float alpha=BloodOpacity*clamp((Life-(clock-m.born))/Fade,0,1);
                if(alpha>0)m.image.draw(renderer,alpha);
            }
        }
    }
};

class ParticleSystem {
    struct Part {
        float x,y,vx,vy,life,size,fx,fy;
        U color;
        ParticleKind kind;
        int variant;
    };
    static constexpr int Capacity=3000;
    Part parts[Capacity]{};
    GroundDecals stains;
    int np=0;
    U serial=0;
    static BloodMark bloodPose(const Part& p){
        const double speed=__builtin_sqrt(double(p.vx)*p.vx+double(p.vy)*p.vy);
        // Decelerate and broaden gradually during the last quarter second;
        // a settled particle is visually identical to its ground mark.
        const float settle=clamp(1-p.life/.28f,0,1);
        const float h=p.size*.5f*(1+1.5f*settle);
        const float w=h*(1+float(minimum(2.4,speed/120))*(1-settle));
        return {p.x,p.y,w,h,p.fx,p.fy,p.variant};
    }
public:
    void reset(){np=0;serial=0;stains.reset();}
    int size() const{return np;}
    int stainCount() const{return stains.size();}
    void stain(float x,float y,float size){
        // Contact deposits remain possible even if the particle pool is full.
        // Stable orientation and variant for repeated contact at the same spot.
        if(x<0||y<0||x>=WorldWidth||y>=WorldHeight)return;
        const U seed=U(int(x))*73856093u^U(int(y))*19349663u;
        constexpr float fx[]={1,0,-1,0},fy[]={0,1,0,-1};
        const int turn=int(seed%4);
        stains.add({x,y,size*.5f,size*.5f,fx[turn],fy[turn],int((seed>>8)%3)});
    }
    void emit(float x,float y,float vx,float vy,float life,float size,U color,ParticleKind kind){
        if(np>=Capacity)return;
        const double speed=__builtin_sqrt(double(vx)*vx+double(vy)*vy);
        const U seed=++serial*2654435761u;
        parts[np++]={x,y,vx,vy,life,size,speed>1?float(vx/speed):1.f,
            speed>1?float(vy/speed):0.f,color,kind,int((seed>>16)%3)};
    }
    void update(float dt,CollisionHandler& collision){
        if(dt<=0)return;
        stains.update(dt);
        int next=0;
        for(int i=0;i<np;++i){
            auto p=parts[i];const float oldX=p.x,oldY=p.y;
            p.x+=p.vx*dt;p.y+=p.vy*dt;
            const float friction=p.kind==ParticleKind::Blood?(p.life<.28f?12.f:2.6f):3.f;
            const float drag=max(0,1-dt*friction);
            p.vx*=drag;p.vy*=drag;p.life-=dt;
            if(collision.tagAt(p.x,p.y,isTerrain,Steel)){
                p.x=oldX;p.y=oldY;p.vx=p.vy=0;
            }
            if(p.life<=0){
                if(p.kind==ParticleKind::Blood)stains.add(bloodPose(p));
            }else parts[next++]=p;
        }
        np=next;
    }
    template<class Target>
    void drawStains(Target& renderer) const{stains.draw(renderer);}
    template<class Target>
    void draw(Target& renderer) const {
        for(int i=0;i<np;++i){
            const auto& p=parts[i];
            if(p.kind==ParticleKind::Blood){bloodPose(p).draw(renderer,BloodOpacity);continue;}
            const float alpha=min(1,p.life*3);
            if(p.kind==ParticleKind::Debris){renderer.rect(p.x,p.y,p.size,p.size,p.color,alpha);continue;}
            renderer.texturedQuad({{p.x,p.y},p.fx,p.fy,p.size*.8,p.size*.5},
                {4,448,112,64,64},alpha);
        }
    }
};
} // namespace game
