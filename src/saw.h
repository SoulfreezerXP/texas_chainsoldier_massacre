#pragma once

#include "saw_geometry.h"
#include "particle_system.h"

namespace game {
// Saw-specific effect policy; particles outlive their emitter.
class CutEffect {
    U rng=872341u;
    int removed=0,dug=0,pulses=0;
    float load=0,heat=0,burstCooldown=0;
    struct Wave {float x=0,y=0,fx=0,fy=0,delay=0,scale=1;int remaining=0;};
    Wave waves[4]{};
    float rnd(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return float(rng>>8)/16777216.f;}
    // Stable variation between targets, independent of how their cells are cut.
    static float intensity(int objectId){
        const U key=U(objectId+1)*2654435761u;
        return .72f+float((key>>28)&7u)*.145f;
    }
    void emit(ParticleSystem& particles,double fx,double fy,float x,float y,U c,float size,
              ParticleKind kind,float speedScale=1){
        const float a=rnd()*6.2831853f,speed=(45+rnd()*175)*speedScale;
        particles.emit(x,y,float(cosine(a)*speed+fx*50),float(sine(a)*speed+fy*50),
                       .35f+rnd()*.95f,size,c,kind);
    }
public:
    void reset(){rng=872341u;removed=dug=pulses=0;load=heat=burstCooldown=0;for(auto& wave:waves)wave={};}
    int robotCount() const{return removed;}
    int terrainCount() const{return dug;}
    int pulseCount() const{return pulses;}
    float motorLoad() const{return load;}
    void update(float dt,ParticleSystem& particles){
        load=max(0,load-dt*4);
        heat=max(0,heat-dt*2.5f);
        burstCooldown=max(0,burstCooldown-dt);
        for(auto& wave:waves){
            if(wave.remaining<=0)continue;
            wave.delay-=dt;
            if(wave.delay>0)continue;
            ++pulses;
            const int amount=9+int((4+rnd()*8)*wave.scale);
            for(int k=0;k<amount;++k){
                const float size=(3+rnd()*5)*(.85f+wave.scale*.12f);
                emit(particles,wave.fx,wave.fy,wave.x,wave.y,0xb12b36,size,
                     ParticleKind::Blood,wave.scale*(.65f+rnd()*.6f));
            }
            --wave.remaining;wave.delay=.045f+rnd()*.13f;
        }
    }
    void removedQuad(ParticleSystem& particles,double fx,double fy,int tag,int objectId,
                     const CollisionQuad& q,const OrientedQuad& transformed){
        load=1;
        const float x=float(transformed.center.x),y=float(transformed.center.y);
        if(isCuttableTerrain(tag)){
            ++dug;emit(particles,fx,fy,x,y,tag==Wood?0xb18a61:0x9a7049,2+rnd()*3,ParticleKind::Debris);
        }else if(tag==Robot){
            ++removed;heat=min(1,heat+.035f);
            const float strength=intensity(objectId);
            // Deposit the same small liquid artwork at contact points even if
            // the bounded transient pool is exhausted.
            if(removed%6==1)particles.stain(x,y,(9+rnd()*10)*strength);
            const int drops=2+int((2+rnd()*3)*strength);
            for(int k=0;k<drops;++k)
                emit(particles,fx,fy,x,y,0xb12b36,(3+rnd()*5)*(.7f+.35f*strength),
                     ParticleKind::Blood,.8f+rnd()*.55f*strength);
            if(rnd()<.085f)
                emit(particles,fx,fy,x,y,q.color,4+rnd()*5,ParticleKind::Debris,1.1f);
            if(rnd()<.04f)
                emit(particles,fx,fy,x,y,0xd2c3a2,6+rnd()*6,ParticleKind::Fragment,1.1f);
            // Up to four independent timed accents, with occasional stronger
            // profiles. Simulation time, not render frames, schedules them.
            if(burstCooldown<=0&&heat>.3f&&rnd()<.06f){
                for(auto& wave:waves){
                    if(wave.remaining>0)continue;
                    const float scale=rnd()<.13f?2.7f+rnd()*1.3f:1.15f+rnd()*1.15f;
                    wave={x,y,float(fx),float(fy),.02f+rnd()*.09f,scale,
                          2+int(rnd()*3)};
                    burstCooldown=.12f+rnd()*.23f;
                    break;
                }
            }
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
    void onRemoved(int tag,int objectId,const CollisionQuad& q,const OrientedQuad& transformed){
        effect.removedQuad(particles,pose().cosine,pose().sine,tag,objectId,q,transformed);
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
    int pulseCount() const{return effect.pulseCount();}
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
        effect.update(dt,particles);
    }
    void cut(){
        world().visit(world().objectBounds(id),id,[&](int chunk){
            const int tag=world().objects[world().chunks[chunk].objectId].tag;
            if(isCuttableTerrain(tag)||tag==Robot)
                world().remove(chunk,[&](const OrientedQuad& q){return world().objectOverlapsQuad(id,q);},
                    [&](const CollisionQuad& q,const OrientedQuad& p){onRemoved(tag,world().chunks[chunk].objectId,q,p);});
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
                    [&](const CollisionQuad& q,const OrientedQuad& p){onRemoved(tag,world().chunks[chunk].objectId,q,p);});
            return false;
        });
    }
    template<class Target>
    void draw(Target& renderer) const {
        if(!enabled)return;
        // The 58 x 24 envelope contains a narrower 20-unit guide bar.
        const auto& o=pose();
        const double lx=SawGeometry::Width*.5-o.pivot.x,ly=SawGeometry::Height*.5-o.pivot.y;
        renderer.texturedQuad({{o.position.x+o.cosine*lx-o.sine*ly,
                                o.position.y+o.sine*lx+o.cosine*ly},
                               o.cosine,o.sine,SawGeometry::Width*.5,SawGeometry::Height*.5},
                              {4,0,0,4*SawGeometry::Width,4*SawGeometry::Height});
        const auto sawRect=[&](double x,double y,double w,double h,U color){
            const auto& o=world().objects[id];
            const double lx=x-o.pivot.x+w*.5,ly=y-o.pivot.y+h*.5;
            renderer.quad({{o.position.x+o.cosine*lx-o.sine*ly,
                            o.position.y+o.sine*lx+o.cosine*ly},
                           o.cosine,o.sine,w*.5,h*.5},color);
        };
        for(int i=0;i<toothCount;++i)
            sawRect(teeth[i].x-1,teeth[i].y-1,2,2,0xd3dde2);
    }
};
} // namespace game
