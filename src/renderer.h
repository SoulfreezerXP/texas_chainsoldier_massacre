#pragma once

#include "game_types.h"

namespace game {
// Texture array resource dimensions; no object-specific animation data.
constexpr int SheetWidth=1024,SheetHeight=512,SheetLayers=5;
struct SpriteFrame { int layer,x,y,width,height; };

// One CPU submission buffer; the browser owns the actual GPU resource.
struct Instance {
    float x,y,w,h,r,g,b,a,texture,fx,fy;
    float layer,u,v,uw,vh;
};
static_assert(sizeof(Instance)==16*sizeof(float));
struct LightInstance {float x,y,radius,intensity,r,g,b,padding;};
static_assert(sizeof(LightInstance)==8*sizeof(float));
constexpr int MaxLights=8;
class Renderer {
    Instance instances[Max*2]{};
    int count=0,lightCount=0,dropped=0;
    LightInstance lights[MaxLights]{};
    float cx=0,cy=0;
    bool visible(Bounds b) const {return intersects(b,{cx,cy,cx+W,cy+H});}
    void submit(double x,double y,double w,double h,U color,float alpha,
                double fx,double fy,const SpriteFrame* frame=nullptr) {
        if(count>=Max*2){++dropped;return;}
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
        count=lightCount=dropped=0;
        // Snap only the presentation camera to the logical pixel grid.
        // World positions and collision geometry retain subpixel precision.
        cx=float(int(clamp(float(position.x-W*.5),0,float(WorldWidth-W))+.5f));
        cy=float(int(clamp(float(position.y-H*.5),0,float(WorldHeight-H))+.5f));
    }
    Bounds view() const{return {cx,cy,cx+W,cy+H};}
    int size() const{return count;}
    int droppedCount() const{return dropped;}
    const void* data() const{return instances;}
    int lightsSize() const{return lightCount;}
    const void* lightData() const{return lights;}
    void light(WorldCoordinates p,float radius,U color,float intensity){
        if(lightCount>=MaxLights||radius<=0||!visible({p.x-radius,p.y-radius,p.x+radius,p.y+radius}))return;
        lights[lightCount++]={float(p.x-cx),float(p.y-cy),radius,intensity,
            float(color>>16&255)/255,float(color>>8&255)/255,float(color&255)/255,0};
    }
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
    void texturedQuad(const OrientedQuad& q,SpriteFrame frame,float alpha=1) {
        const auto center=q.center;const auto fx=q.cosine,fy=q.sine;
        if(!visible(q.bounds()))return;
        const double x=center.x-fx*q.halfWidth+fy*q.halfHeight;
        const double y=center.y-fy*q.halfWidth-fx*q.halfHeight;
        submit(x,y,q.halfWidth*2,q.halfHeight*2,0xffffff,alpha,fx,fy,&frame);
    }
    void sprite(WorldCoordinates center,double fx,double fy,SpriteFrame frame) {
        texturedQuad({center,fx,fy,frame.width*.5,frame.height*.5},frame);
    }
};
} // namespace game
