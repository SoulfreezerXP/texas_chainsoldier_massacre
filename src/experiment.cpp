// Prototype 2: movement, local terrain destruction and humanoid targets.
// World coordinates and collision cells are independent of screen resolution.
using U = unsigned;
extern "C" float sine(float);
extern "C" float cosine(float);
constexpr int W=960,H=540,Cell=8,NX=512,NY=224,Ground=624,S=2,Enemies=3,Max=14000;
constexpr float WorldWidth=NX*Cell,WorldHeight=NY*Cell,Speed=420,Gravity=1800,JumpSpeed=1450;
constexpr float HalfWidth=12,Height=64;
struct Pixel {float x,y;U color;bool alive;};
struct Part {float x,y,vx,vy,life,s;U color;bool oil;};
struct Stain {float x,y,s;U color;};
struct Instance {float x,y,w,h,r,g,b,a,texture;};
static unsigned char terrain[NY][NX],sprite[22*30*4];
static Pixel pixels[Enemies*660];
static Part parts[Max]; static Stain stains[Max]; static Instance instances[Max*2];
static int n,np,ns,ni,removed,dug,direction,facing,botRow,result;
static bool held,bot,grounded;
static int verticalSaw;
static float jumpBuffer;
static bool tunnelJumpRequested;
static float px,py,vy,cx,cy,aimOffset,clockTime,load,walkTime;
static U rng;
static float min(float a,float b){return a<b?a:b;}
static float max(float a,float b){return a>b?a:b;}
static float clamp(float a,float lo,float hi){return min(max(a,lo),hi);}
static float absValue(float a){return a<0?-a:a;}
static float rnd(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return float(rng>>8)/16777216.f;}
static int cell(float x){return x<0?-1:int(x/Cell);}
static int material(int x,int y){if(x<0||x>=NX||y>=NY)return 2;if(y<0)return 0;return terrain[y][x];}
static bool solid(float x,float y,float w,float h){
    for(int j=cell(y);j<=cell(y+h-.01f);++j)
        for(int i=cell(x);i<=cell(x+w-.01f);++i)if(material(i,j))return true;
    return false;
}
static bool overlaps(float x,float y,float w,float h,float l,float t,float r,float b){
    return x+w>l&&x<r&&y+h>t&&y<b;
}
static void rect(float x,float y,float w,float h,U c,float a=1,float texture=0){
    x-=cx;y-=cy;if(ni>=Max*2||x+w<0||x>W||y+h<0||y>H)return;
    instances[ni++]={x,y,w,h,float(c>>16&255)/255,float(c>>8&255)/255,float(c&255)/255,a,texture};
}
static void emit(float x,float y,U color,float size,bool oil){
    if(np>=Max)return;
    parts[np++]={x,y,(rnd()-.5f)*300+facing*50,-40-rnd()*240,1.2f+rnd()*1.5f,size,color,oil};
}
static void blade(float& l,float& t,float& r,float& b){
    if(verticalSaw>0){l=px-17;r=px+17;t=py-28;b=py+49;}
    else if(verticalSaw<0){l=px-17;r=px+17;t=py-113;b=py-36;}
    else{float a=px+facing*12,z=px+facing*68;l=min(a,z);r=max(a,z);t=py+aimOffset-10;b=py+aimOffset+10;}
}
static void cutTerrain(float l,float t,float r,float b){
    for(int j=max(0,cell(t));j<=min(NY-1,cell(b));++j)
        for(int i=max(0,cell(l));i<=min(NX-1,cell(r));++i){
            if(terrain[j][i]!=1||!overlaps(i*Cell,j*Cell,Cell,Cell,l,t,r,b))continue;
            terrain[j][i]=0;++dug;load=1;
            for(int k=0;k<3;++k)emit(i*Cell+4,j*Cell+4,k%2?0x9b6946:0x694a37,2+rnd()*4,false);
        }
}
static void cut(){
    float l,t,r,b;blade(l,t,r,b);
    cutTerrain(l,t,r,b);
    for(int i=0;i<n;++i){
        auto& p=pixels[i];if(!p.alive||!overlaps(p.x,p.y,S,S,l,t,r,b))continue;
        p.alive=false;++removed;load=1;emit(p.x,p.y,p.color,S,false);
        constexpr U colors[]={0x641d17,0x9e2f20,0xd24928,0xee7250};
        for(int k=0;k<18;++k)emit(p.x+1,p.y+1,colors[k%4],1+rnd()*2,true);
    }
}
extern "C" {
void reset(){
    n=np=ns=removed=dug=direction=botRow=result=0;facing=1;held=bot=false;verticalSaw=0;grounded=true;jumpBuffer=0;tunnelJumpRequested=false;
    px=100;py=Ground;vy=cx=0;cy=Ground-H*.73f;aimOffset=-30;clockTime=load=walkTime=0;rng=872341u;
    for(int y=0;y<NY;++y)for(int x=0;x<NX;++x){
        const bool dirt=x>=128&&x<320&&y>=Ground/Cell&&y<166&&x!=224;
        const bool steel=(y>=Ground/Cell&&!dirt&&(x<128||x>=320||y>=166||x==224));
        terrain[y][x]=dirt?1:steel?2:0;
    }
    for(int i=0;i<22*30*4;++i)sprite[i]=0;
    constexpr int targets[]={480,720,900};
    for(int y=0;y<30;++y)for(int x=0;x<22;++x){
        bool head=y>=1&&y<=7&&x>=6&&x<=15,neck=y==8&&x>=9&&x<=12,body=y>=9&&y<=20&&x>=5&&x<=16,arms=y>=10&&y<=21&&((x>=1&&x<=3)||(x>=18&&x<=20)),shoulder=y>=9&&y<=12&&x>=3&&x<=18,legs=y>=21&&y<=28&&((x>=5&&x<=9)||(x>=12&&x<=16)),feet=y==29&&((x>=4&&x<=9)||(x>=12&&x<=17));
        if(!(head||neck||body||arms||shoulder||legs||feet))continue;
        U c=0x48535e;
        if(head||neck||arms)c=(x+y)%5?0xc99a76:0x986b55;
        if(head&&y<=2)c=0x514139;
        if(head&&y==4)c=0x762f28;
        if(body||shoulder)c=(x+y)%5?0x65746b:0x46534c;
        if(legs)c=0x384551;if(feet)c=0x242b31;
        for(int e=0;e<Enemies;++e)pixels[n++]={float(targets[e]+x*S),float(Ground-30*S+y*S),c,true};
        int k=(y*22+x)*4;sprite[k]=c>>16;sprite[k+1]=c>>8;sprite[k+2]=c;sprite[k+3]=255;
    }
}
void move(int d){if(!bot)direction=d<0?-1:d>0?1:0;}
void aim(float y){if(!bot){verticalSaw=y>py-cy+8?1:y<py-cy-Height?-1:0;aimOffset=clamp(y+cy-py,-52,-10);}}
void drill(int p){if(!bot){verticalSaw=p<0?-1:p>0?1:0;if(!verticalSaw)aimOffset=-30;}}
int saw_direction(){return verticalSaw;}
void jump(){if(!bot)jumpBuffer=.12f;}
// Returns 1 for upward aiming, 0 when Up requests a jump.
int request_up(){
    if(bot)return 0;
    bool tunnelSupport=false;
    if(held&&verticalSaw>0&&vy>=0){
        for(int j=max(0,cell(py-Height));j<=min(NY-1,cell(py+56));++j)
            for(int i=max(0,cell(px-30));i<=min(NX-1,cell(px+30));++i)
                if(terrain[j][i]==1)tunnelSupport=true;
    }
    if(grounded||tunnelSupport){jump();tunnelJumpRequested=tunnelSupport;return 0;}
    return 1;
}
void cancel_jump(){jumpBuffer=0;tunnelJumpRequested=false;}
void press(int p){if(!bot)held=p!=0;}
void start_bot(){reset();bot=true;}
int active(){return held||bot;} int running_bot(){return bot;} int count(){return n;}
int cut_count(){return removed;} int terrain_cut_count(){return dug;} int bot_result(){return result;}
float motor_load(){return load;} float time_value(){return clockTime;} int particle_count(){return np;}
float player_x(){return px;} float player_y(){return py;} float camera_x(){return cx;} float camera_y(){return cy;}
float saw_y(){return py+aimOffset-cy;} int facing_direction(){return facing;} int on_ground(){return grounded;}
int move_direction(){return direction;}
int terrain_at(int x,int y){return material(x,y);}
const void* sprite_data(){return sprite;} const void* instance_data(){return instances;}
void step(float dt){
    dt=clamp(dt,0,.035f);if(dt<=0)return;
    int steps=int(dt*120)+1;float h=dt/steps;
    for(int tick=0;tick<steps;++tick){
        clockTime+=h;
        if(bot){
            direction=botRow%2?-1:1;
            aimOffset=-50+botRow*20;
            if((direction>0&&px>=990)||(direction<0&&px<=390)){
                ++botRow;
                if(botRow>=3){bot=false;direction=0;result=removed==n?1:-1;}
                else{direction=-direction;aimOffset=-50+botRow*20;}
            }
        }
        if(direction)facing=direction;
        // A drill jump can push off nearby earth while descending a tunnel.
        bool drillSupport=false;
        if(jumpBuffer>0&&active()&&(verticalSaw!=0||tunnelJumpRequested)){
            for(int j=max(0,cell(py-Height));j<=min(NY-1,cell(py+56));++j)
                for(int i=max(0,cell(px-30));i<=min(NX-1,cell(px+30));++i)
                    if(terrain[j][i]==1)drillSupport=true;
        }
        if(jumpBuffer>0&&(grounded||(drillSupport&&vy>=0))){
            vy=-JumpSpeed;grounded=false;jumpBuffer=0;tunnelJumpRequested=false;
        }else {jumpBuffer=max(0,jumpBuffer-h);if(jumpBuffer==0)tunnelJumpRequested=false;}
        if(active())cut();
        float dx=direction*Speed*h;
        // Remove dirt from the swept body path, but never remove steel.
        // Horizontal cutting does not remove the floor under a standing player.
        if(active()&&dx!=0)
            cutTerrain(min(px,px+dx)-HalfWidth-2,py-Height-2,
                       max(px,px+dx)+HalfWidth+2,py-.05f);
        if(!solid(px+dx-HalfWidth,py-Height,2*HalfWidth,Height)){px+=dx;walkTime+=h*absValue(float(direction));}
        vy=min(vy+Gravity*h,900);
        float dy=vy*h;
        if(active()&&(dy<0||verticalSaw>0))
            cutTerrain(px-HalfWidth-2,min(py,py+dy)-Height-2,
                       px+HalfWidth+2,max(py,py+dy)+(verticalSaw>0?2:0));
        grounded=false;
        if(!solid(px-HalfWidth,py+dy-Height,2*HalfWidth,Height))py+=dy;
        else{
            // Resolve the remaining substep up to the nearest solid cell.
            float sign=dy<0?-1:1;
            for(float travel=0;travel+0.25f<=absValue(dy);travel+=0.25f){
                if(solid(px-HalfWidth,py+sign*.25f-Height,2*HalfWidth,Height))break;
                py+=sign*.25f;
            }
            grounded=dy>=0;vy=0;
        }
        if(active())cut();
        load=max(0,load-h*4);
    }
    cx=clamp(px-W*.42f,0,WorldWidth-W);
    cy=clamp(py-H*.73f,0,WorldHeight-H);
    int next=0;
    for(int i=0;i<np;++i){
        auto p=parts[i];p.x+=p.vx*dt;p.y+=p.vy*dt;p.vy+=380*dt;p.life-=dt;
        if(p.life>0&&material(cell(p.x),cell(p.y))){
            if(p.oil){if(ns<Max)stains[ns++]={p.x,p.y-2,p.s*2,p.color};p.life=0;}
            else{p.vx*=.5f;p.vy=-absValue(p.vy)*.25f;p.y-=3;}
        }
        if(p.life>0)parts[next++]=p;
    }np=next;
}
int render(){
    ni=0;
    // Render only visible cells; the terrain remains a compact material grid.
    for(int y=int(cy/96)*96;y<cy+H;y+=96)rect(cx,y,W,1,0x263645);
    for(int x=int(cx/128)*128;x<cx+W;x+=128)rect(x,cy,1,H,0x263645);
    for(int y=max(0,cell(cy));y<=min(NY-1,cell(cy+H));++y)
        for(int x=max(0,cell(cx));x<=min(NX-1,cell(cx+W));++x){
            int m=terrain[y][x];if(!m)continue;
            U c=m==1?((x*13+y*7)%7==0?0x9b6946:0x76513b):((x+y)%8==0?0x647681:0x394954);
            if(!material(x,y-1))c=m==1?0xb18757:0x84949c;
            rect(x*Cell,y*Cell,Cell,Cell,c);
        }
    for(int i=0;i<ns;++i){auto p=stains[i];rect(p.x,p.y,p.s,2,p.color);}
    // Intact targets use the sprite; damaged targets use surviving pixels.
    constexpr int targets[]={480,720,900};
    for(int e=0;e<Enemies;++e){
        bool damaged=false;for(int i=e;i<n;i+=Enemies)if(!pixels[i].alive){damaged=true;break;}
        if(!damaged)rect(targets[e],Ground-60,44,60,0xffffff,1,1);
        else for(int i=e;i<n;i+=Enemies){auto p=pixels[i];if(p.alive)rect(p.x,p.y,S,S,p.color);}
    }
    // Provisional articulated player: skin, tank top, dark glasses and walking legs.
    float stride=grounded&&direction?sine(walkTime*22)*10:0;
    float lift=grounded?0:8;
    rect(px-11+stride,py-23-lift,8,19,0x344c6c);
    rect(px+3-stride,py-23+lift*.5f,8,19,0x4d6a86);
    rect(px-13+stride,py-6-lift,12,6,0x22262b);
    rect(px+2-stride,py-6+lift*.5f,12,6,0x22262b);
    rect(px-13,py-45,26,23,0x292c33);
    rect(px-16,py-43,7,18,0xd39b70);rect(px+9,py-43,7,18,0xb67e58);
    rect(px-8,py-59,16,15,0xd6a47b);
    rect(px-9,py-63,18,6,0xc3a36a);
    rect(px-9,py-54,18,5,0x13181d);
    float l,t,r,b;blade(l,t,r,b);
    rect(l,t,r-l,b-t,0x8c9da6);
    if(verticalSaw){rect(l+7,t+2,r-l-14,b-t-4,0xd1d7d9);rect(px-13,verticalSaw>0?py-33:py-48,26,17,0xd59b40);
        for(int i=0;i<10;++i){float y=t+((i*7+(active()?int(clockTime*85)%7:0))%70);rect(l-2,y,3,3,0x303a44);rect(r,y,3,3,0x303a44);}}
    else{rect(l+3,t+5,r-l-6,b-t-10,0xd1d7d9);rect(px+facing*12-9,py+aimOffset-12,18,24,0xd59b40);
        for(int i=0;i<8;++i){float x=l+((i*7+(active()?int(clockTime*85)%7:0))%54);rect(x,t-2,3,3,0x303a44);rect(x,b,3,3,0x303a44);}}
    for(int i=0;i<np;++i){auto p=parts[i];rect(p.x,p.y,p.s,p.s,p.color,min(1,p.life*2));}
    return ni;
}
}
