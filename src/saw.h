#pragma once

#include "saw_geometry.h"
#include "particle_system.h"

namespace game {
// Saw-specific effect policy; particles outlive their emitter.
class CutEffect {
    U rng=872341u;
    int removed=0,dug=0;
    float load=0;
    float rnd(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return float(rng>>8)/16777216.f;}
    void emit(ParticleSystem& particles,double fx,double fy,float x,float y,U c,float size,bool oil){
        if(particles.size()>=Max)return;
        const float a=rnd()*6.2831853f,speed=40+rnd()*170;
        particles.emit(x,y,float(cosine(a)*speed+fx*50),float(sine(a)*speed+fy*50),
                       .35f+rnd()*.8f,size,c,oil);
    }
public:
    void reset(){rng=872341u;removed=dug=0;load=0;}
    int robotCount() const{return removed;}
    int terrainCount() const{return dug;}
    float motorLoad() const{return load;}
    void update(float dt){load=max(0,load-dt*4);}
    void removedQuad(ParticleSystem& particles,double fx,double fy,int tag,
                     const CollisionQuad& q,const OrientedQuad& transformed){
        load=1;
        const float x=float(transformed.center.x),y=float(transformed.center.y);
        if(isCuttableTerrain(tag)){
            ++dug;emit(particles,fx,fy,x,y,tag==Wood?0xb18a61:0x9a7049,2+rnd()*3,false);
        }else if(tag==Robot){
            ++removed;emit(particles,fx,fy,x-1,y-1,q.color,2,false);
            constexpr U colors[]={0x641d17,0x9e2f20,0xd24928,0xee7250};
            for(int k=0;k<12;++k)emit(particles,fx,fy,x-1,y-1,colors[k%4],1+rnd()*2,true);
        }
    }
};

class Saw {
    CollisionHandler& collision;
    ParticleSystem& particles;
    constexpr CollisionWorld& world(){return collision.world();}
    constexpr const CollisionWorld& world() const{return collision.world();}
    int id=-1;
    bool held=false,enabled=false;
    double chainPhase=0;
    static constexpr int MaxTeeth=int(SawGeometry::ToothPathLength/SawGeometry::ToothPitch)+2;
    WorldCoordinates teeth[MaxTeeth]{};
    int toothCount=0;
    CutEffect effect;
    void prepareTeeth(){
        toothCount=0;
        for(double distance=chainPhase;distance<=SawGeometry::ToothPathLength;distance+=SawGeometry::ToothPitch)
            teeth[toothCount++]=SawGeometry::toothCenter(distance,sine,cosine);
    }
    static float signedAngle(float delta){
        while(delta>Pi)delta-=2*Pi;
        while(delta< -Pi)delta+=2*Pi;
        return delta;
    }
    void onRemoved(int tag,const CollisionQuad& q,const OrientedQuad& transformed){
        effect.removedQuad(particles,pose().cosine,pose().sine,tag,q,transformed);
    }
    void rotate(float dt,int facing,int referenceDirection,bool cutting){
        const float target=(facing-1)*HalfPi;
        float delta=signedAngle(target-pose().rotation);
        if(referenceDirection){
            const float reference=(referenceDirection-1)*HalfPi;
            const float relativeTarget=signedAngle(target-reference);
            const float relativeCurrent=signedAngle(pose().rotation-reference);
            constexpr float tolerance=.0001f;
            if(absValue(absValue(relativeTarget)-HalfPi)<tolerance
                &&absValue(relativeCurrent)<=HalfPi+tolerance)
                delta=relativeTarget-relativeCurrent;
        }
        const float turn=clamp(delta,-TurnSpeed*dt,TurnSpeed*dt);
        if(turn==0)return;
        const double start=pose().rotation;
        const int steps=cutting?rotationSteps(turn,pose().rotationRadius,MaxAngularPointTravel):1;
        for(int i=1;i<=steps;++i){
            double angle=start+turn*(double(i)/steps);
            if(angle>=2*Pi)angle-=2*Pi;
            if(angle<0)angle+=2*Pi;
            world().setPose(id,pose().position,angle,cosine(angle),sine(angle));
            if(cutting)cut();
        }
    }
public:
    constexpr Saw(CollisionHandler& handler,ParticleSystem& p):collision(handler),particles(p){}
    void reset(WorldCoordinates position){
        held=false;chainPhase=0;effect.reset();
        id=SawGeometry::add(world(),position,SawTag);
        world().setPose(id,position,3*HalfPi,0,-1);
        prepareTeeth();
    }
    const Object& pose() const{return world().objects[id];}
    int objectId() const{return id;}
    void follow(WorldCoordinates position){
        world().setPose(id,position,pose().rotation,pose().cosine,pose().sine);
    }
    bool isEnabled() const{return enabled;}
    void setEnabled(bool value){enabled=value;held=false;}
    void press(bool value){held=value;}
    bool active(bool bot) const{return enabled&&(held||bot);}
    double phase() const{return chainPhase;}
    int robotCount() const{return effect.robotCount();}
    int terrainCount() const{return effect.terrainCount();}
    float motorLoad() const{return effect.motorLoad();}
    bool aimedNorth() const{return absolute(signedAngle(3*HalfPi-pose().rotation))<.0001;}
    void update(float dt,int facing,int reference,bool bot){
        const bool cutting=active(bot);
        if(cutting){
            chainPhase+=SawGeometry::ChainSpeed*dt;
            while(chainPhase>=SawGeometry::ToothPitch)chainPhase-=SawGeometry::ToothPitch;
            prepareTeeth();
            cut();
        }
        rotate(dt,facing,reference,cutting);
    }
    void finishStep(float dt,bool bot){
        if(active(bot))cut();
        effect.update(dt);
    }
    void cut(){
        world().visit(world().objectBounds(id),id,[&](int chunk){
            const int tag=world().objects[world().chunks[chunk].objectId].tag;
            if(isCuttableTerrain(tag)||tag==Robot)
                world().remove(chunk,[&](const OrientedQuad& q){return world().objectOverlapsQuad(id,q);},
                    [&](const CollisionQuad& q,const OrientedQuad& p){onRemoved(tag,q,p);});
            return false;
        });
    }
    // Preserve the existing straight-cut assistance for this refactoring.
    // Its 28-unit width still needs a separate gameplay decision.
    void cutTerrain(double l,double t,double r,double b){
        const auto drill=axisAligned(l,t,r-l,b-t);
        world().visit(drill.bounds(),-1,[&](int chunk){
            const int tag=world().objects[world().chunks[chunk].objectId].tag;
            if(isCuttableTerrain(tag))
                world().remove(chunk,[&](const OrientedQuad& q){return overlaps(drill,q);},
                    [&](const CollisionQuad& q,const OrientedQuad& p){onRemoved(tag,q,p);});
            return false;
        });
    }
    template<class Target>
    void draw(Target& renderer) const {
        if(!enabled)return;
        // Draw the same prepared silhouette that participates in cutting.
        // Decorative details stay inside it and do not change collision.
        const auto& saw=world().objects[id];
        for(int chunk=saw.firstChunk;chunk<saw.firstChunk+saw.chunkCount;++chunk){
            const auto shape=world().activeShape(chunk);
            for(int i=shape.first;i<shape.first+shape.count;++i)
                renderer.quad(world().worldQuad(chunk,world().quads[i]),0x34434c);
        }
        // All artwork uses the actual Saw Object transform. These small
        // inset decorations never extend the cutting silhouette.
        const auto sawRect=[&](double x,double y,double w,double h,U color){
            const auto& o=world().objects[id];
            const double lx=x-o.pivot.x+w*.5,ly=y-o.pivot.y+h*.5;
            renderer.quad({{o.position.x+o.cosine*lx-o.sine*ly,
                            o.position.y+o.sine*lx+o.cosine*ly},
                           o.cosine,o.sine,w*.5,h*.5},color);
        };
        constexpr int inset=3;
        constexpr int faceRadius=SawGeometry::HalfWidth-inset;
        sawRect(SawGeometry::HousingLength,inset,
                SawGeometry::TipCenter-SawGeometry::HousingLength,2*faceRadius,0x71838f);
        for(int x=SawGeometry::TipCenter;x<SawGeometry::TipCenter+faceRadius;++x){
            int half=0;
            while((x+.5-SawGeometry::TipCenter)*(x+.5-SawGeometry::TipCenter)
                  +(half+.5)*(half+.5)<=faceRadius*faceRadius)++half;
            if(half)sawRect(x,SawGeometry::HalfWidth-half,1,2*half,0x71838f);
        }
        sawRect(SawGeometry::HousingLength+2,SawGeometry::HalfWidth-3,
                SawGeometry::TipCenter-SawGeometry::HousingLength+2,6,0xc4d1d6);
        for(int i=0;i<toothCount;++i)
            sawRect(teeth[i].x-1,teeth[i].y-1,2,2,0xd3dde2);
        sawRect(0,3,SawGeometry::HousingLength,18,0xc68a35);
        sawRect(2,5,5,14,0x38434b);
    }
};
} // namespace game
