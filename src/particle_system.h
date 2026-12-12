#pragma once

#include "collision_handler.h"
#include "renderer.h"

namespace game {
enum class ParticleKind { Debris, Blood, Fragment };

// Keep the landed marks at their actual positions. Spatial buckets limit
// rendering and storage, not the shape or position of the artwork.
class GroundDecals {
    static constexpr int CellSize=32,MarksPerCell=24;
    static constexpr int Columns=(int(WorldWidth)+CellSize-1)/CellSize;
    static constexpr int Rows=(int(WorldHeight)+CellSize-1)/CellSize;
    static constexpr float MaxSize=24;
    struct Mark {float x,y,size;};
    struct Cell {Mark marks[MarksPerCell]{};int used=0,next=0;};
    Cell cells[Rows][Columns]{};
    int count=0;
public:
    void reset(){for(auto& row:cells)for(auto& cell:row){cell.used=0;cell.next=0;}count=0;}
    int size() const{return count;}
    void add(float x,float y,float size){
        if(x<0||y<0||x>=WorldWidth||y>=WorldHeight||size<=0)return;
        auto& cell=cells[int(y)/CellSize][int(x)/CellSize];
        for(int i=0;i<cell.used;++i){
            auto& m=cell.marks[i];
            const float dx=m.x-x,dy=m.y-y;
            if(dx*dx+dy*dy<2.25f){m.size=min(MaxSize,max(m.size,size));return;}
        }
        int index;
        if(cell.used<MarksPerCell){index=cell.used++;++count;}
        else{index=cell.next;cell.next=(cell.next+1)%MarksPerCell;}
        cell.marks[index]={x,y,min(MaxSize,size)};
    }
    template<class Target>
    void draw(Target& renderer) const {
        const auto v=renderer.view();
        const int left=int(maximum(0,(v.left-MaxSize)/CellSize));
        const int top=int(maximum(0,(v.top-MaxSize)/CellSize));
        const int right=int(minimum(Columns-1,(v.right+MaxSize)/CellSize));
        const int bottom=int(minimum(Rows-1,(v.bottom+MaxSize)/CellSize));
        for(int y=top;y<=bottom;++y)for(int x=left;x<=right;++x){
            const auto& cell=cells[y][x];
            for(int i=0;i<cell.used;++i){
                const auto& m=cell.marks[i];
                renderer.texturedQuad({{m.x,m.y},1,0,m.size*.5,m.size*.5},
                    {4,384,112,64,64},.78f);
            }
        }
    }
};

class ParticleSystem {
    struct Part{float x,y,vx,vy,life,size;U color;ParticleKind kind;};
    static constexpr int Capacity=3000;
    Part parts[Capacity]{};
    GroundDecals stains;
    int np=0;
public:
    void reset(){np=0;stains.reset();}
    int size() const{return np;}
    int stainCount() const{return stains.size();}
    void stain(float x,float y,float size){stains.add(x,y,size);}
    void emit(float x,float y,float vx,float vy,float life,float size,U color,ParticleKind kind){
        if(np<Capacity)parts[np++]={x,y,vx,vy,life,size,color,kind};
    }
    void update(float dt,CollisionHandler& collision){
        if(dt<=0)return;
        int next=0;
        for(int i=0;i<np;++i){
            auto p=parts[i];const float oldX=p.x,oldY=p.y;
            p.x+=p.vx*dt;p.y+=p.vy*dt;
            const float drag=max(0,1-dt*(p.kind==ParticleKind::Blood?2.6f:3.f));
            p.vx*=drag;p.vy*=drag;p.life-=dt;
            if(collision.tagAt(p.x,p.y,isTerrain,Steel)){
                p.x=oldX;p.y=oldY;p.vx=p.vy=0;
            }
            if(p.life<=0){
                if(p.kind==ParticleKind::Blood)stains.add(p.x,p.y,p.size*2.7f);
            }else parts[next++]=p;
        }
        np=next;
    }
    template<class Target>
    void drawStains(Target& renderer) const{stains.draw(renderer);}
    template<class Target>
    void draw(Target& renderer) const {
        for(int i=0;i<np;++i){
            const auto& p=parts[i];const float alpha=min(1,p.life*3);
            if(p.kind==ParticleKind::Debris){renderer.rect(p.x,p.y,p.size,p.size,p.color,alpha);continue;}
            const double speed=__builtin_sqrt(double(p.vx)*p.vx+double(p.vy)*p.vy);
            const double fx=speed>1?p.vx/speed:1,fy=speed>1?p.vy/speed:0;
            const double stretch=p.kind==ParticleKind::Blood?1+minimum(2.5,speed/120):1.6;
            renderer.texturedQuad({{p.x,p.y},fx,fy,p.size*.5*stretch,p.size*.5},
                {4,p.kind==ParticleKind::Blood?320:448,112,64,64},
                alpha*(p.kind==ParticleKind::Blood?.82f:1.f));
        }
    }
};
} // namespace game
