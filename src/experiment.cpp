// Top-down experiment: free movement and a locally destructible house.
using U = unsigned;
extern "C" float sine(float);
extern "C" float cosine(float);
constexpr int W=960,H=540,Cell=4,NX=600,NY=400,Max=14000,EnemyCount=3;
constexpr float WorldWidth=NX*Cell,WorldHeight=NY*Cell,Speed=320;
constexpr float BodyHalfExtent=13*.75f,DrillingHalfExtent=14;
constexpr float DiagonalScale=.7071067811865475f;
constexpr float SpawnX=1280,SpawnY=1190;
// Immediate high starting speed, then a short acceleration ramp.
constexpr float StartSpeed=Speed*(8.f/9.f),Acceleration=(Speed-StartSpeed)/.05f;
constexpr float Pi=3.14159265358979323846f,HalfPi=Pi*.5f,TurnSpeed=HalfPi/.15f;
constexpr float SawStart=11,SawEnd=65,SawHalfWidth=17,MaxCutAngle=Pi/180;
struct Pixel{float x,y;U color;bool alive;};
struct Part{float x,y,vx,vy,life,size;U color;bool oil;};
struct Stain{float x,y,size;U color;};
struct Instance{float x,y,w,h,r,g,b,a,texture,fx,fy;};
static unsigned char terrain[NY][NX],sprite[22*30*4];
static Pixel pixels[EnemyCount*168];
static Part parts[Max];static Stain stains[Max];static Instance instances[Max*2];
static int n,np,ns,ni,removed,dug,direction,facing,lastHorizontalDirection,lastVerticalDirection,botStage,result;
static bool held,bot,sawEnabled=false;
static int movementX,movementY;
static float movementSpeed;
static float px,py,cx,cy,clockTime,load,walkTime,angle,forwardX,forwardY;
static U rng;
static float min(float a,float b){return a<b?a:b;}
static float max(float a,float b){return a>b?a:b;}
static float clamp(float a,float l,float r){return min(max(a,l),r);}
static float absValue(float a){return a<0?-a:a;}
static float rnd(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return float(rng>>8)/16777216.f;}
static int cell(float x){return x<0?-1:int(x/Cell);}
static int material(int x,int y){return x<0||y<0||x>=NX||y>=NY?2:terrain[y][x];}
// Only the smaller body footprint collides; neither the sprite nor the saw does.
static bool solid(float x,float y){for(int j=cell(y-BodyHalfExtent);j<=cell(y+BodyHalfExtent-.01f);++j)
    for(int i=cell(x-BodyHalfExtent);i<=cell(x+BodyHalfExtent-.01f);++i)if(material(i,j))return true;return false;}
static bool overlap(float x,float y,float w,float h,float l,float t,float r,float b){
    return x+w>l&&x<r&&y+h>t&&y<b;
}
static void fill(int x,int y,int w,int h,unsigned char m){
    for(int j=y/Cell;j<(y+h)/Cell;++j)for(int i=x/Cell;i<(x+w)/Cell;++i)terrain[j][i]=m;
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
    const float start=angle;
    // Sample the swept blade at intervals no greater than one degree.
    const int steps=cutting?int(absValue(turn)/MaxCutAngle)+1:1;
    for(int i=1;i<=steps;++i){
        angle=start+turn*(float(i)/steps);
        if(angle>=2*Pi)angle-=2*Pi;
        if(angle<0)angle+=2*Pi;
        forwardX=cosine(angle);forwardY=sine(angle);
        if(cutting)cut();
    }
}
// Store the oriented rectangle's origin and orthonormal basis for the renderer.
static void localRect(float x,float y,float w,float h,U color,float alpha=1){
    if(ni>=Max*2)return;
    const float fx=forwardX,fy=forwardY;
    instances[ni++]={px+fx*x-fy*y-cx,py+fy*x+fx*y-cy,w,h,
        float(color>>16&255)/255,float(color>>8&255)/255,float(color&255)/255,alpha,0,fx,fy};
}
static void emit(float x,float y,U c,float size,bool oil){
    if(np>=Max)return;
    float a=rnd()*6.2831853f,speed=40+rnd()*170;
    parts[np++]={x,y,cosine(a)*speed+forwardX*50,sine(a)*speed+forwardY*50,.35f+rnd()*.8f,size,c,oil};
}
static void cutTerrain(float l,float t,float r,float b){
    for(int j=max(0,cell(t));j<=min(NY-1,cell(b));++j)
        for(int i=max(0,cell(l));i<=min(NX-1,cell(r));++i){
            unsigned char m=terrain[j][i];
            if((m!=1&&m!=3)||!overlap(i*Cell,j*Cell,Cell,Cell,l,t,r,b))continue;
            terrain[j][i]=0;++dug;load=1;
            emit(i*Cell+2,j*Cell+2,m==1?0xb18a61:0x9a7049,2+rnd()*3,false);
        }
}
// Exact separating-axis test between the oriented saw footprint and a square cell/pixel.
struct SawBox{
    float x,y,fx,fy,extentX,extentY;
    bool intersects(float left,float top,float size)const{
        constexpr float halfLength=(SawEnd-SawStart)*.5f;
        const float h=size*.5f,dx=left+h-x,dy=top+h-y;
        const float projection=h*(absValue(fx)+absValue(fy));
        return absValue(dx)<extentX+h&&absValue(dy)<extentY+h
            &&absValue(dx*fx+dy*fy)<halfLength+projection
            &&absValue(-dx*fy+dy*fx)<SawHalfWidth+projection;
    }
};
static SawBox sawBox(){
    constexpr float middle=(SawStart+SawEnd)*.5f,halfLength=(SawEnd-SawStart)*.5f;
    const float fx=forwardX,fy=forwardY;
    return {px+fx*middle,py+fy*middle,fx,fy,
        absValue(fx)*halfLength+absValue(fy)*SawHalfWidth,
        absValue(fy)*halfLength+absValue(fx)*SawHalfWidth};
}
static void cut(){
    const auto box=sawBox();
    // Broad phase only: never destroy the corners of the enclosing AABB.
    for(int j=max(0,cell(box.y-box.extentY));j<=min(NY-1,cell(box.y+box.extentY));++j)
        for(int i=max(0,cell(box.x-box.extentX));i<=min(NX-1,cell(box.x+box.extentX));++i){
            unsigned char material=terrain[j][i];
            if((material!=1&&material!=3)||!box.intersects(i*Cell,j*Cell,Cell))continue;
            terrain[j][i]=0;++dug;load=1;
            emit(i*Cell+2,j*Cell+2,material==1?0xb18a61:0x9a7049,2+rnd()*3,false);
        }
    for(int i=0;i<n;++i){auto& p=pixels[i];
        if(!p.alive||!box.intersects(p.x,p.y,2))continue;
        p.alive=false;++removed;load=1;emit(p.x,p.y,p.color,2,false);
        constexpr U colors[]={0x641d17,0x9e2f20,0xd24928,0xee7250};
        for(int k=0;k<12;++k)emit(p.x,p.y,colors[k%4],1+rnd()*2,true);
    }
}
extern "C" {
void reset(){
    n=np=ns=ni=removed=dug=direction=botStage=result=0;facing=4;held=bot=false;
    lastHorizontalDirection=0;lastVerticalDirection=4;movementX=movementY=0;movementSpeed=0;
    px=SpawnX;py=SpawnY;clockTime=load=walkTime=0;rng=872341u;
    angle=3*HalfPi;forwardX=0;forwardY=-1;
    for(int y=0;y<NY;++y)for(int x=0;x<NX;++x)terrain[y][x]=0;
    for(int i=0;i<22*30*4;++i)sprite[i]=0;
    // Open-roof test house, three rooms, south entrance, solid east wall.
    fill(1000,560,560,16,1);fill(1000,1024,560,16,1);
    fill(1000,560,16,480,1);fill(1544,560,16,480,2);
    fill(1240,1024,80,16,0);
    fill(1016,800,528,12,1);fill(1240,800,80,12,0);
    fill(1332,576,12,224,1);fill(1332,664,12,72,0);
    // Wooden furniture and one steel cabinet.
    fill(1040,848,84,36,3);fill(1072,932,88,48,3);
    fill(1424,864,96,44,3);fill(1040,600,108,36,3);
    fill(1480,600,40,44,2);
    constexpr int tx[]={1280,1280,1400},ty[]={930,740,700};
    for(int e=0;e<EnemyCount;++e)for(int y=0;y<14;++y)for(int x=0;x<12;++x){
        bool head=y<5&&x>=3&&x<=8,body=y>=4&&y<=10&&x>=2&&x<=9,arms=y>=5&&y<=9&&(x==0||x==1||x==10||x==11),legs=y>=11&&((x>=2&&x<=4)||(x>=7&&x<=9));
        if(!(head||body||arms||legs))continue;
        U color=head||arms?0xb5ab82:legs?0x3c4651:0x596e50;
        if(head&&y==2)color=0x5e4936;
        pixels[n++]={float(tx[e]-12+x*2),float(ty[e]-14+y*2),color,true};
    }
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
int terrain_at(int x,int y){return material(x,y);}
float player_x(){return px;}float player_y(){return py;}float camera_x(){return cx;}float camera_y(){return cy;}
float motor_load(){return load;}float time_value(){return clockTime;}int particle_count(){return np;}
const void* sprite_data(){return sprite;}const void* instance_data(){return instances;}
void step(float dt){
    dt=clamp(dt,0,.035f);if(dt<=0)return;
    int steps=int(dt*120)+1;float h=dt/steps;
    for(int k=0;k<steps;++k){
        clockTime+=h;
        if(bot){
            if(botStage==0&&py<=700)++botStage;
            if(botStage==1&&px>=1460)++botStage;
            if(botStage==2&&py<=500){bot=false;setMovement(0,0,0);result=removed==n&&dug>0?1:-1;}
            if(bot)setMovement(botStage==1?1:0,botStage==1?0:-1,botStage==1?1:4);
        }
        if(active())cut();
        rotate(h,active());
        if(movementX||movementY){
            // Motor state does not change the movement response.
            const float distance=travelDistance(h)*directionScale();
            const float dx=axisX()*distance,dy=axisY()*distance;
            // Retain the original straight drilling clearance in the saw experiment.
            if(active()&&!(movementX&&movementY)&&forwardX*axisX()+forwardY*axisY()>.999f)
                cutTerrain(min(px,px+dx)-DrillingHalfExtent,min(py,py+dy)-DrillingHalfExtent,
                           max(px,px+dx)+DrillingHalfExtent,max(py,py+dy)+DrillingHalfExtent);
            // Resolve each axis independently so a wall does not stop tangential travel.
            const float oldX=px,oldY=py;
            if(dx&&!solid(px+dx,py))px+=dx;
            if(dy&&!solid(px,py+dy))py+=dy;
            if(px!=oldX||py!=oldY)walkTime+=h;
        }
        if(active())cut();
        load=max(0,load-h*4);
    }
    camera();
    int next=0;
    for(int i=0;i<np;++i){auto p=parts[i];p.x+=p.vx*dt;p.y+=p.vy*dt;
        float drag=max(0,1-dt*3);p.vx*=drag;p.vy*=drag;p.life-=dt;
        if(material(cell(p.x),cell(p.y))){p.x-=p.vx*dt;p.y-=p.vy*dt;p.vx=p.vy=0;}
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
    for(int y=max(0,cell(cy));y<=min(NY-1,cell(cy+H));++y)
        for(int x=max(0,cell(cx));x<=min(NX-1,cell(cx+W));++x){
            int m=terrain[y][x];if(!m)continue;
            U color=m==1?0xb6a08b:m==2?0x627987:0x8c5c37;
            if((x+y)%5==0)color=m==1?0x9c806c:m==2?0x80939e:0xa77249;
            rect(x*Cell,y*Cell,Cell,Cell,color);
        }
    for(int i=0;i<ns;++i){auto p=stains[i];rect(p.x,p.y,p.size,p.size,p.color,.8f);}
    for(int i=0;i<n;++i){auto p=pixels[i];if(p.alive)rect(p.x,p.y,2,2,p.color);}
    // Temporary top-view character, facing follows the most recent movement.
    rect(px-16,py-16,32,32,0x141c19,.45f);
    float stride=(movementX||movementY)?sine(walkTime*24)*5:0;
    localRect(-18+stride,-10,13,8,0x303b49);localRect(-18-stride,2,13,8,0x41566c);
    localRect(-9,-12,20,24,0x282b30);
    localRect(-5,-17,16,6,0xc8956e);localRect(-5,11,16,6,0xd6a47b);
    localRect(1,-8,15,16,0xd6a47b);localRect(-1,-8,6,16,0xc3a36a);localRect(12,-8,3,16,0x171b20);
    if(sawEnabled){
    localRect(11,-12,19,24,0xc68a35);localRect(27,-9,38,18,0x71838f);
    localRect(29,-5,34,10,0xc4d1d6);
    for(int i=0;i<6;++i){float x=28+(i*6+(active()?int(clockTime*85)%6:0))%36;localRect(x,-11,3,3,0x26323b);localRect(x,8,3,3,0x26323b);}
    }
    for(int i=0;i<np;++i){auto p=parts[i];rect(p.x,p.y,p.size,p.size,p.color,min(1,p.life*3));}
    return ni;
}
}
