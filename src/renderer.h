#pragma once

#include "game_types.h"

namespace game {
// All layers have equal dimensions. Image references are integer pixel regions.
constexpr int FrameSize=52,SheetColumns=4,SheetRows=2;
constexpr int SheetWidth=FrameSize*SheetColumns,SheetHeight=FrameSize*SheetRows;
constexpr int SheetLayers=2,WalkFrames=8,WalkTicks=32;
struct SpriteFrame { int layer,x,y,width,height; };
constexpr SpriteFrame IdleFrame{0,0,0,FrameSize,FrameSize};
constexpr SpriteFrame walkFrame(int index) {
    return {1,(index%SheetColumns)*FrameSize,(index/SheetColumns)*FrameSize,FrameSize,FrameSize};
}
// Shared immutable sequence. Repeat references, not image pixels.
struct WalkSequence {
    unsigned short frames[WalkTicks]{};
    constexpr WalkSequence() {
        for(int i=0;i<WalkTicks;++i) frames[i]=static_cast<unsigned short>(i/4);
    }
};
inline constexpr WalkSequence walkSequence{};

class WalkAnimation {
    int cursor=0;
public:
    void reset(){cursor=0;}
    void advance(){if(++cursor==WalkTicks)cursor=0;}
    int index() const{return cursor;}
    SpriteFrame frame(bool walking) const {
        return walking?walkFrame(walkSequence.frames[cursor]):IdleFrame;
    }
};

// One CPU submission buffer; the browser owns the actual GPU resource.
struct Instance {
    float x,y,w,h,r,g,b,a,texture,fx,fy;
    float layer,u,v,uw,vh;
};
static_assert(sizeof(Instance)==16*sizeof(float));
class Renderer {
    Instance instances[Max*2]{};
    int count=0;
    float cx=0,cy=0;
    bool visible(Bounds b) const {return intersects(b,{cx,cy,cx+W,cy+H});}
    void submit(double x,double y,double w,double h,U color,float alpha,
                double fx,double fy,const SpriteFrame* frame=nullptr) {
        if(count>=Max*2)return;
        Instance value{float(x-cx),float(y-cy),float(w),float(h),
            float(color>>16&255)/255,float(color>>8&255)/255,float(color&255)/255,
            alpha,frame?1.f:0.f,float(fx),float(fy),0,0,0,1,1};
        if(frame) {
            value.layer=float(frame->layer);
            value.u=float(frame->x)/SheetWidth;value.v=float(frame->y)/SheetHeight;
            value.uw=float(frame->width)/SheetWidth;value.vh=float(frame->height)/SheetHeight;
        }
        instances[count++]=value;
    }
public:
    void begin(WorldCoordinates position) {
        count=0;
        cx=clamp(float(position.x-W*.5),0,float(WorldWidth-W));
        cy=clamp(float(position.y-H*.5),0,float(WorldHeight-H));
    }
    Bounds view() const{return {cx,cy,cx+W,cy+H};}
    int size() const{return count;}
    const void* data() const{return instances;}
    void rect(double x,double y,double w,double h,U color,float alpha=1) {
        if(!visible({x,y,x+w,y+h}))return;
        submit(x,y,w,h,color,alpha,1,0);
    }
    void quad(const OrientedQuad& q,U color,float alpha=1) {
        if(!visible(q.bounds()))return;
        const double x=q.center.x-q.cosine*q.halfWidth+q.sine*q.halfHeight;
        const double y=q.center.y-q.sine*q.halfWidth-q.cosine*q.halfHeight;
        submit(x,y,2*q.halfWidth,2*q.halfHeight,color,alpha,q.cosine,q.sine);
    }
    void sprite(WorldCoordinates center,double fx,double fy,SpriteFrame frame) {
        const OrientedQuad q{center,fx,fy,frame.width*.5,frame.height*.5};
        if(!visible(q.bounds()))return;
        const double x=center.x-fx*q.halfWidth+fy*q.halfHeight;
        const double y=center.y-fy*q.halfWidth-fx*q.halfHeight;
        submit(x,y,frame.width,frame.height,0xffffff,1,fx,fy,&frame);
    }
};
} // namespace game
