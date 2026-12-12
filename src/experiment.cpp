// Top-down experiment: movement and destruction over a geometric collision world.
#include "collision_world.h"
#include "saw_geometry.h"

using namespace collision;
using U = unsigned;
extern "C" double sine(double);
extern "C" double cosine(double);

// The existing freestanding WASM build has no C library runtime.
extern "C" void* memset(void* destination,int value,__SIZE_TYPE__ count) {
    auto* bytes=static_cast<volatile unsigned char*>(destination);
    for(__SIZE_TYPE__ i=0;i<count;++i) bytes[i]=static_cast<unsigned char>(value);
    return destination;
}
extern "C" void* memcpy(void* destination,const void* source,__SIZE_TYPE__ count) {
    auto* out=static_cast<volatile unsigned char*>(destination);
    const auto* in=static_cast<const unsigned char*>(source);
    for(__SIZE_TYPE__ i=0;i<count;++i) out[i]=in[i];
    return destination;
}
constexpr int W=960,H=540,TerrainUnit=4,Max=14000,EnemyCount=3;
constexpr double WorldWidth=WorldColumns*ChunkSize,WorldHeight=WorldRows*ChunkSize;
constexpr float Speed=320;
constexpr float BodyHalfExtent=13*.75f,DrillingHalfExtent=14;
// The unrotated collision body is smaller than the full visual envelope.
// A 52-unit square contains the existing rotating character and walking animation.
constexpr double PlayerWidth=52,PlayerHeight=52;
constexpr float DiagonalScale=.7071067811865475f;
constexpr float SpawnX=1280,SpawnY=1190;
// Immediate high starting speed, then a short acceleration ramp.
constexpr float StartSpeed=Speed*(8.f/9.f),Acceleration=(Speed-StartSpeed)/.05f;
constexpr float Pi=3.14159265358979323846f,HalfPi=Pi*.5f,TurnSpeed=HalfPi/.15f;
// Initial test resolution in world units, not a fixed angular increment.
constexpr double MaxAngularPointTravel=1.0;
enum ObjectTag { Wood=1, Steel=2, Furniture=3, Robot=4, Player=5, Saw=6 };
struct Part{float x,y,vx,vy,life,size;U color;bool oil;};
struct Stain{float x,y,size;U color;};
struct Instance{float x,y,w,h,r,g,b,a,texture,fx,fy;};
static unsigned char sprite[22*30*4];
static CollisionWorld world;
static int playerObject,sawObject;
static Part parts[Max];static Stain stains[Max];static Instance instances[Max*2];
static int n,np,ns,ni,removed,dug,direction,facing,lastHorizontalDirection,lastVerticalDirection,botStage,result;
static bool held,bot,sawEnabled=false;
static int movementX,movementY;
static float movementSpeed;
static double px,py,angle,forwardX,forwardY;
static float cx,cy,clockTime,load,walkTime;
static double chainPhase;
static U rng;
static float min(float a,float b){return a<b?a:b;}
static float max(float a,float b){return a>b?a:b;}
static float clamp(float a,float l,float r){return min(max(a,l),r);}
static float absValue(float a){return a<0?-a:a;}
static float rnd(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return float(rng>>8)/16777216.f;}
static bool isTerrain(int tag){return tag==Wood||tag==Steel||tag==Furniture;}
static bool isCuttableTerrain(int tag){return tag==Wood||tag==Furniture;}
static int materialAt(double x,double y){
    if(x<0||y<0||x>=WorldWidth||y>=WorldHeight)return Steel;
    int result=0;
    world.visit({x,y,x,y},-1,[&](int chunk){
        const int tag=world.objects[world.chunks[chunk].objectId].tag;
        if(!isTerrain(tag)||!world.contains(chunk,{x,y}))return false;
        result=tag;return true;
    });
    return result;
}
// Body and saw have independent collision geometry and gameplay roles.
static void syncSawPose(){world.setPose(sawObject,{px,py},angle,forwardX,forwardY);}
static bool tryMoveTo(double x,double y){
    if(x-BodyHalfExtent<0||y-BodyHalfExtent<0||x+BodyHalfExtent>WorldWidth||y+BodyHalfExtent>WorldHeight)return false;
    world.setPose(playerObject,{x,y},0,1,0);
    const bool blocked=world.visit(world.objectBounds(playerObject),playerObject,[&](int chunk){
        return isTerrain(world.objects[world.chunks[chunk].objectId].tag)&&world.objectOverlapsChunk(playerObject,chunk);
    });
    if(blocked){world.setPose(playerObject,{px,py},0,1,0);return false;}
    px=x;py=y;syncSawPose();return true;
}
static void addTerrain(int x,int y,int w,int h,int tag,int holeLeft=0,int holeTop=0,int holeRight=0,int holeBottom=0){
    world.addGridObject({double(x),double(y)},tag,w,h,TerrainUnit,tag!=Steel,[=](int localX,int localY)->U{
        const int wx=x+localX,wy=y+localY;
        if(wx>=holeLeft&&wx<holeRight&&wy>=holeTop&&wy<holeBottom)return 0;
        return 1;
    });
}
static void camera(){cx=clamp(px-W*.5f,0,WorldWidth-W);cy=clamp(py-H*.5f,0,WorldHeight-H);}
static void rect(float x,float y,float w,float h,U c,float a=1){
    x-=cx;y-=cy;if(ni>=Max*2||x+w<0||x>W||y+h<0||y>H)return;
    instances[ni++]={x,y,w,h,float(c>>16&255)/255,float(c>>8&255)/255,float(c&255)/255,a,0,1,0};
}
static int axisX(){return movementX;}
static int axisY(){return movementY;}
static float directionScale(){return movementX&&movementY?DiagonalScale:1.f;}
static float signedAngle(float delta){
    while(delta>Pi)delta-=2*Pi;
    while(delta< -Pi)delta+=2*Pi;
    return delta;
}
static void rememberDirection(int d){
    if(d==1||d==3)lastHorizontalDirection=d;
    else if(d==2||d==4)lastVerticalDirection=d;
}
// Input axes are independent; the travel direction is normalized and facing stays separate.
static void setMovement(int x,int y,int target){
    const int nextX=x<0?-1:x>0?1:0,nextY=y<0?-1:y>0?1:0;
    // Keep speed when steering through a shared direction, restart only from
    // rest or a direction change with no continuing component.
    if(!nextX&&!nextY)movementSpeed=0;
    else if(!((nextX&&nextX==movementX)||(nextY&&nextY==movementY)))movementSpeed=StartSpeed;
    movementX=nextX;movementY=nextY;
    direction=target>=1&&target<=4?target:0;
    if(movementX)rememberDirection(movementX>0?1:3);
    if(movementY)rememberDirection(movementY>0?2:4);
    if(direction){facing=direction;rememberDirection(direction);}
}
// Integrate scalar travel distance before projecting onto the unit direction.
static float travelDistance(float dt){
    const float speed=movementSpeed;
    const float ramp=min(dt,max(0,(Speed-speed)/Acceleration));
    const float endSpeed=min(Speed,speed+Acceleration*ramp);
    movementSpeed=endSpeed;
    return (speed+endSpeed)*.5f*ramp+endSpeed*(dt-ramp);
}
static int turnReference(){
    return facing%2?lastVerticalDirection:lastHorizontalDirection;
}
static void cut();
// Keep the swing on the semicircle of the most recent perpendicular movement.
// Releasing a movement key does not erase the reference.
static void rotate(float dt,bool cutting){
    const float target=(facing-1)*HalfPi;
    float delta=signedAngle(target-angle);
    const int referenceDirection=turnReference();
    if(referenceDirection){
        const float reference=(referenceDirection-1)*HalfPi;
        const float relativeTarget=signedAngle(target-reference);
        const float relativeCurrent=signedAngle(angle-reference);
        constexpr float tolerance=.0001f;
        if(absValue(absValue(relativeTarget)-HalfPi)<tolerance
            &&absValue(relativeCurrent)<=HalfPi+tolerance){
            delta=relativeTarget-relativeCurrent;
        }
    }
    const float turn=clamp(delta,-TurnSpeed*dt,TurnSpeed*dt);
    if(turn==0)return;
    const double start=angle;
    // Bound the farthest point's arc travel, based on the actual object geometry.
    const int steps=cutting?rotationSteps(turn,world.objects[sawObject].rotationRadius,MaxAngularPointTravel):1;
    for(int i=1;i<=steps;++i){
        angle=start+turn*(double(i)/steps);
        if(angle>=2*Pi)angle-=2*Pi;
        if(angle<0)angle+=2*Pi;
        forwardX=cosine(angle);forwardY=sine(angle);
        syncSawPose();
        if(cutting)cut();
    }
}
// Store the oriented rectangle's origin and orthonormal basis for the renderer.
static void localRect(float x,float y,float w,float h,U color,float alpha=1){
    if(ni>=Max*2)return;
    const float fx=forwardX,fy=forwardY;
    instances[ni++]={float(px+fx*x-fy*y-cx),float(py+fy*x+fx*y-cy),w,h,
        float(color>>16&255)/255,float(color>>8&255)/255,float(color&255)/255,alpha,0,fx,fy};
}
static void emit(float x,float y,U c,float size,bool oil){
    if(np>=Max)return;
    float a=rnd()*6.2831853f,speed=40+rnd()*170;
    parts[np++]={x,y,float(cosine(a)*speed+forwardX*50),float(sine(a)*speed+forwardY*50),.35f+rnd()*.8f,size,c,oil};
}
static void onRemoved(int tag,const CollisionQuad& q,const OrientedQuad& transformed){
    load=1;
    const float x=float(transformed.center.x),y=float(transformed.center.y);
    if(isCuttableTerrain(tag)){
        ++dug;emit(x,y,tag==Wood?0xb18a61:0x9a7049,2+rnd()*3,false);
    }else if(tag==Robot){
        ++removed;emit(x-1,y-1,q.color,2,false);
        constexpr U colors[]={0x641d17,0x9e2f20,0xd24928,0xee7250};
        for(int k=0;k<12;++k)emit(x-1,y-1,colors[k%4],1+rnd()*2,true);
    }
}
static void cutTerrain(double l,double t,double r,double b){
    const auto drill=axisAligned(l,t,r-l,b-t);
    world.visit(drill.bounds(),-1,[&](int chunk){
        const int tag=world.objects[world.chunks[chunk].objectId].tag;
        if(isCuttableTerrain(tag))
            world.remove(chunk,[&](const OrientedQuad& q){return overlaps(drill,q);},
                [&](const CollisionQuad& q,const OrientedQuad& p){onRemoved(tag,q,p);});
        return false;
    });
}
static void cut(){
    world.visit(world.objectBounds(sawObject),sawObject,[&](int chunk){
        const int tag=world.objects[world.chunks[chunk].objectId].tag;
        if(isCuttableTerrain(tag)||tag==Robot)
            world.remove(chunk,[&](const OrientedQuad& q){return world.objectOverlapsQuad(sawObject,q);},
                [&](const CollisionQuad& q,const OrientedQuad& p){onRemoved(tag,q,p);});
        return false;
    });
}
// Advance through discrete test poses; only a blocked step needs axis sliding.
// Exact fractional displacement is preserved in free space.
static void moveAlongPath(double dx,double dy,bool cutting){
    WorldCoordinates previous{px,py},point;
    BresenhamPath path(previous,{px+dx,py+dy});
    while(path.next(point)){
        const double sx=point.x-previous.x,sy=point.y-previous.y;
        previous=point;
        if(!tryMoveTo(px+sx,py+sy)){
            if(sx&&sy){tryMoveTo(px+sx,py);tryMoveTo(px,py+sy);}
        }
        if(cutting)cut();
    }
}
static void drawWorldQuad(const OrientedQuad& q,U color){
    const double w=q.halfWidth*2,h=q.halfHeight*2;
    const double x=q.center.x-q.cosine*q.halfWidth+q.sine*q.halfHeight;
    const double y=q.center.y-q.sine*q.halfWidth-q.cosine*q.halfHeight;
    if(q.cosine==1&&q.sine==0){rect(float(x),float(y),float(w),float(h),color);return;}
    if(ni>=Max*2||!intersects(q.bounds(),{cx,cy,cx+W,cy+H}))return;
    instances[ni++]={float(x-cx),float(y-cy),float(w),float(h),
        float(color>>16&255)/255,float(color>>8&255)/255,float(color&255)/255,1,0,float(q.cosine),float(q.sine)};
}
static void drawTerrainAndRobots(bool robots){
    world.visit({cx,cy,cx+W,cy+H},-1,[&](int id){
        const auto& chunk=world.chunks[id];
        const int tag=world.objects[chunk.objectId].tag;
        if(robots){
            if(tag!=Robot)return false;
            for(int i=chunk.layer2.first;i<chunk.layer2.first+chunk.layer2.count;++i){
                const auto& q=world.quads[i];if(q.alive)drawWorldQuad(world.worldQuad(id,q),q.color);
            }
        }else if(isTerrain(tag)){
            const auto shape=world.activeShape(id);
            for(int i=shape.first;i<shape.first+shape.count;++i){
                const auto& q=world.quads[i];if(!q.alive)continue;
                // Preserve the previous 4-unit artwork pattern independently of
                // the coarse collision shape; absent fine quads draw nothing.
                for(double y=0;y<q.height;y+=TerrainUnit)for(double x=0;x<q.width;x+=TerrainUnit){
                    const auto tile=world.transform(id,q.x+x,q.y+y,TerrainUnit,TerrainUnit);
                    U color=tag==Wood?0xb6a08b:tag==Steel?0x627987:0x8c5c37;
                    const int tx=int(tile.center.x/TerrainUnit),ty=int(tile.center.y/TerrainUnit);
                    if((tx+ty)%5==0)color=tag==Wood?0x9c806c:tag==Steel?0x80939e:0xa77249;
                    drawWorldQuad(tile,color);
                }
            }
        }
        return false;
    });
}
extern "C" {
void reset(){
    n=np=ns=ni=removed=dug=direction=botStage=result=0;facing=4;held=bot=false;
    lastHorizontalDirection=0;lastVerticalDirection=4;movementX=movementY=0;movementSpeed=0;
    px=SpawnX;py=SpawnY;clockTime=load=walkTime=0;chainPhase=0;rng=872341u;
    angle=3*HalfPi;forwardX=0;forwardY=-1;
    world.clear();
    playerObject=world.addRectangle({px,py},Player,PlayerWidth,PlayerHeight,
        {PlayerWidth*.5,PlayerHeight*.5},
        {PlayerWidth*.5-BodyHalfExtent,PlayerHeight*.5-BodyHalfExtent,
         PlayerWidth*.5+BodyHalfExtent,PlayerHeight*.5+BodyHalfExtent});
    sawObject=SawGeometry::add(world,{px,py},Saw);
    syncSawPose();
    for(int i=0;i<22*30*4;++i)sprite[i]=0;
    // Keep the original house footprint and holes, without overlapping walls.
    addTerrain(1000,560,544,16,Wood);
    addTerrain(1000,1024,544,16,Wood,1240,1024,1320,1040);
    addTerrain(1000,576,16,448,Wood);
    addTerrain(1544,560,16,480,Steel);
    addTerrain(1016,800,528,12,Wood,1240,800,1320,812);
    addTerrain(1332,576,12,224,Wood,1332,664,1344,736);
    addTerrain(1040,848,84,36,Furniture);addTerrain(1072,932,88,48,Furniture);
    addTerrain(1424,864,96,44,Furniture);addTerrain(1040,600,108,36,Furniture);
    addTerrain(1480,600,40,44,Steel);
    constexpr int tx[]={1280,1280,1400},ty[]={930,740,700};
    for(int e=0;e<EnemyCount;++e)world.addGridObject({double(tx[e]-12),double(ty[e]-14)},Robot,24,28,2,true,[&](int localX,int localY)->U{
        const int x=localX/2,y=localY/2;
        const bool head=y<5&&x>=3&&x<=8,body=y>=4&&y<=10&&x>=2&&x<=9,arms=y>=5&&y<=9&&(x==0||x==1||x==10||x==11),legs=y>=11&&((x>=2&&x<=4)||(x>=7&&x<=9));
        if(!(head||body||arms||legs))return 0;
        ++n;
        U color=head||arms?0xb5ab82:legs?0x3c4651:0x596e50;
        if(head&&y==2)color=0x5e4936;
        return color;
    });
    camera();
}
void move_axes(int x,int y,int target){if(!bot)setMovement(x,y,target);}
void move(int d){move_axes(d==1?1:d==3?-1:0,d==2?1:d==4?-1:0,d);}
int movement_x(){return movementX;}
int movement_y(){return movementY;}
float movement_velocity_x(){return axisX()*movementSpeed*directionScale();}
float movement_velocity_y(){return axisY()*movementSpeed*directionScale();}
// Keep the previous cutting experiment available for regression tests.
void set_saw_enabled(int enabled){if(!bot){sawEnabled=enabled!=0;held=false;}}
int saw_enabled(){return sawEnabled;}
int turn_reference(){return turnReference();}
void press(int p){if(!bot)held=p!=0;}
void start_bot(){if(sawEnabled){reset();bot=true;}}
int active(){return sawEnabled&&(held||bot);}int running_bot(){return bot;}int count(){return n;}
int cut_count(){return removed;}int terrain_cut_count(){return dug;}int bot_result(){return result;}
int move_direction(){return direction;}int facing_direction(){return facing;}
float saw_angle(){return angle;}
int terrain_at(int x,int y){return materialAt(double(x)*TerrainUnit+TerrainUnit*.5,double(y)*TerrainUnit+TerrainUnit*.5);}
int collision_storage_ok(){return !world.failed;}
int collision_object_count(){return world.objectCount;}
int collision_chunk_count(){return world.chunkCount;}
int fine_chunk_count(){return world.fineChunkCount();}
double saw_chain_phase(){return chainPhase;}
int saw_quad_count(){const auto& o=world.objects[sawObject];int n=0;for(int i=o.firstChunk;i<o.firstChunk+o.chunkCount;++i)n+=world.activeShape(i).count;return n;}
int saw_contains_local(double x,double y){return world.objectOverlapsQuad(sawObject,{{px+forwardX*x-forwardY*y,py+forwardY*x+forwardX*y},forwardX,forwardY,.001,.001});}
double player_object_width(){return world.objects[playerObject].width;}
double player_object_height(){return world.objects[playerObject].height;}
int player_chunk_count(){return world.objects[playerObject].chunkCount;}
double player_x(){return px;}double player_y(){return py;}float camera_x(){return cx;}float camera_y(){return cy;}
float motor_load(){return load;}float time_value(){return clockTime;}int particle_count(){return np;}
const void* sprite_data(){return sprite;}const void* instance_data(){return instances;}
void step(float dt){
    dt=clamp(dt,0,.035f);if(dt<=0)return;
    int steps=int(dt*120)+1;float h=dt/steps;
    for(int k=0;k<steps;++k){
        clockTime+=h;
        if(bot){
            // Aim before advancing through the third robot. The narrow bar
            // cannot cover a complete robot during an arbitrary moving turn.
            if(botStage==0&&py<=760)++botStage;
            if(botStage==1&&px>=1400)++botStage;
            if(botStage==2&&absolute(signedAngle(3*HalfPi-angle))<.0001)++botStage;
            if(botStage==3&&py<=500){bot=false;setMovement(0,0,0);result=removed==n&&dug>0?1:-1;}
            if(bot)setMovement(botStage==1?1:0,(botStage==0||botStage==3)?-1:0,botStage==1?1:4);
        }
        if(active()){
            chainPhase+=SawGeometry::ChainSpeed*h;
            while(chainPhase>=SawGeometry::ToothPitch)chainPhase-=SawGeometry::ToothPitch;
            cut();
        }
        rotate(h,active());
        if(movementX||movementY){
            // Motor state does not change the movement response.
            const float distance=travelDistance(h)*directionScale();
            const double dx=axisX()*distance,dy=axisY()*distance;
            // Retain the original straight drilling clearance in the saw experiment.
            if(active()&&!(movementX&&movementY)&&forwardX*axisX()+forwardY*axisY()>.999f)
                cutTerrain(minimum(px,px+dx)-DrillingHalfExtent,minimum(py,py+dy)-DrillingHalfExtent,
                           maximum(px,px+dx)+DrillingHalfExtent,maximum(py,py+dy)+DrillingHalfExtent);
            const double oldX=px,oldY=py;
            moveAlongPath(dx,dy,active());
            if(px!=oldX||py!=oldY)walkTime+=h;
        }
        if(active())cut();
        load=max(0,load-h*4);
    }
    camera();
    int next=0;
    for(int i=0;i<np;++i){auto p=parts[i];p.x+=p.vx*dt;p.y+=p.vy*dt;
        float drag=max(0,1-dt*3);p.vx*=drag;p.vy*=drag;p.life-=dt;
        if(materialAt(p.x,p.y)){p.x-=p.vx*dt;p.y-=p.vy*dt;p.vx=p.vy=0;}
        if(p.life<=0){if(p.oil&&ns<Max)stains[ns++]={p.x,p.y,p.size*2,p.color};}
        else parts[next++]=p;
    }np=next;
}
int render(){
    ni=0;
    rect(0,0,WorldWidth,WorldHeight,0x354738);
    for(int y=int(cy/32)*32;y<cy+H;y+=32)for(int x=int(cx/32)*32;x<cx+W;x+=32)
        if((x/32+y/32)%2==0)rect(x,y,32,32,0x384b3b);
    rect(1216,1040,128,560,0x686457);
    rect(1000,560,560,480,0x846d55);
    rect(1016,576,316,224,0x6f7a76);
    rect(1344,576,200,224,0x77766b);
    for(int x=1020;x<1544;x+=32)rect(x,812,1,212,0x685746);
    for(int y=832;y<1024;y+=32)rect(1016,y,528,1,0x685746);
    drawTerrainAndRobots(false);
    for(int i=0;i<ns;++i){auto p=stains[i];rect(p.x,p.y,p.size,p.size,p.color,.8f);}
    drawTerrainAndRobots(true);
    // Temporary top-view character, facing follows the most recent movement.
    rect(px-16,py-16,32,32,0x141c19,.45f);
    float stride=(movementX||movementY)?sine(walkTime*24)*5:0;
    localRect(-18+stride,-10,13,8,0x303b49);localRect(-18-stride,2,13,8,0x41566c);
    localRect(-9,-12,20,24,0x282b30);
    localRect(-5,-17,16,6,0xc8956e);localRect(-5,11,16,6,0xd6a47b);
    localRect(1,-8,15,16,0xd6a47b);localRect(-1,-8,6,16,0xc3a36a);localRect(12,-8,3,16,0x171b20);
    if(sawEnabled){
        // Draw the same prepared silhouette that participates in cutting.
        // Decorative details stay inside it and do not change collision.
        const auto& saw=world.objects[sawObject];
        for(int chunk=saw.firstChunk;chunk<saw.firstChunk+saw.chunkCount;++chunk){
            const auto shape=world.activeShape(chunk);
            for(int i=shape.first;i<shape.first+shape.count;++i)
                drawWorldQuad(world.worldQuad(chunk,world.quads[i]),0x34434c);
        }
        // All artwork uses the actual Saw Object transform. These small
        // inset decorations never extend the cutting silhouette.
        const auto sawRect=[&](double x,double y,double w,double h,U color){
            const auto& o=world.objects[sawObject];
            const double lx=x-o.pivot.x+w*.5,ly=y-o.pivot.y+h*.5;
            drawWorldQuad({{o.position.x+o.cosine*lx-o.sine*ly,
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
        for(double distance=chainPhase;distance<=SawGeometry::ToothPathLength;distance+=SawGeometry::ToothPitch){
            const auto tooth=SawGeometry::toothCenter(distance,sine,cosine);
            sawRect(tooth.x-1,tooth.y-1,2,2,0xd3dde2);
        }
        sawRect(0,3,SawGeometry::HousingLength,18,0xc68a35);
        sawRect(2,5,5,14,0x38434b);
    }
    for(int i=0;i<np;++i){auto p=parts[i];rect(p.x,p.y,p.size,p.size,p.color,min(1,p.life*3));}
    return ni;
}
}
