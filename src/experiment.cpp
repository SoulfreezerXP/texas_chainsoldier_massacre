// Pixel Experiment 003: C++ simulation and batched WebGL2 instance data.
// Freestanding C++23, no system dependencies. Browser host owns WebGL and audio.
using U = unsigned;
extern "C" float sine(float); extern "C" float cosine(float);
constexpr int W=480,H=280,S=5,OX=280,OY=61,Max=14000;
struct Pixel {float x,y;U color;bool alive;};
struct Part {float x,y,vx,vy,life,s;U color;bool oil;};
struct Stain {float x,y,s;U color;};
struct Instance {float x,y,w,h,r,g,b,a,texture;};
static Pixel pixels[660]; static Part parts[Max]; static Stain stains[Max]; static Instance instances[Max*2]; static unsigned char sprite[22*30*4];
static int n,np,ns,ni,removed,botRow,phase,result; static bool held,bot; static float sx,sy,tx,ty,clockTime,load; static U rng;
static float min(float a,float b){return a<b?a:b;} static float max(float a,float b){return a>b?a:b;} static float clamp(float a,float lo,float hi){return min(max(a,lo),hi);} static float rnd(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return float(rng>>8)/16777216.f;}
static float roundValue(float x){return float(int(x+(x<0?-.5f:.5f)));}
static void rect(float x,float y,float w,float h,U c,float a=1,float texture=0){if(ni>=Max*2)return;instances[ni++]={x,y,w,h,float(c>>16&255)/255,float(c>>8&255)/255,float(c&255)/255,a,texture};}
extern "C" {
void reset(){n=np=ns=removed=botRow=phase=result=0;held=bot=false;sx=tx=120;sy=ty=140;clockTime=load=0;rng=872341u;
for(int i=0;i<22*30*4;i++)sprite[i]=0;
for(int y=0;y<30;y++)for(int x=0;x<22;x++){
bool head=y>=1&&y<=7&&x>=6&&x<=15,neck=y==8&&x>=9&&x<=12,body=y>=9&&y<=20&&x>=5&&x<=16,arms=y>=10&&y<=21&&((x>=1&&x<=3)||(x>=18&&x<=20)),shoulder=y>=9&&y<=12&&x>=3&&x<=18,legs=y>=21&&y<=28&&((x>=5&&x<=9)||(x>=12&&x<=16)),feet=y==29&&((x>=4&&x<=9)||(x>=12&&x<=17));
if(!(head||neck||body||arms||shoulder||legs||feet))continue;
U c=(x+y)%5==0?0x687c8c:0xa9b8c2;if(x==5||x==16||y==9||y==20)c=0x546776;if(head&&y>=3&&y<=4&&((x>=7&&x<=8)||(x>=13&&x<=14)))c=0x7cddff;if(body&&y>=12&&y<=16&&x>=9&&x<=12)c=0x2d87bf;
pixels[n++]={float(OX+x*S),float(OY+y*S),c,true};int k=(y*22+x)*4;sprite[k]=c>>16;sprite[k+1]=c>>8;sprite[k+2]=c;sprite[k+3]=255;
}}
void target(float x,float y){if(!bot){tx=clamp(x,52,W-3);ty=clamp(y,12,H-12);}}
void press(int p){held=p!=0&&!bot;}
void start_bot(){reset();bot=true;}
int active(){return held||bot;} int running_bot(){return bot;} int count(){return n;} int cut_count(){return removed;} int bot_result(){return result;} float motor_load(){return load;} float time_value(){return clockTime;} int particle_count(){return np;}
const void* sprite_data(){return sprite;} const void* instance_data(){return instances;}
void step(float dt){dt=clamp(dt,0,.035f);clockTime+=dt;
if(bot){tx=phase?OX+22*S+52:OX-10;ty=OY+4+botRow*12;if((sx-tx)*(sx-tx)+(sy-ty)*(sy-ty)<1){if(!phase)phase=1;else{phase=0;if(++botRow>=13){bot=false;int dead=0;for(int i=0;i<n;i++)if(!pixels[i].alive)dead++;result=removed==n&&dead==removed?1:-1;}}}}
float dx=tx-sx,dy=ty-sy,d=__builtin_sqrtf(dx*dx+dy*dy);if(d>0){float a=min(1,440*dt/d);sx+=dx*a;sy+=dy*a;}
if(active())for(int i=0;i<n;i++){auto& p=pixels[i];if(!p.alive||p.x+S<sx-51||p.x>sx+2||p.y+S<sy-7||p.y>sy+7)continue;p.alive=false;removed++;load=1;
if(np<Max)parts[np++]={p.x,p.y,50+rnd()*110,(rnd()-.5f)*140-25,1.5f,S,p.color,false};
constexpr U colors[]={0x0649b8,0x0975f0,0x18aaff,0x65dcff};for(int j=0;j<18&&np<Max;j++){float angle=-3.14159265f*.52f+(rnd()-.5f)*2.5f,speed=65+rnd()*240;parts[np++]={p.x+2,p.y+2,cosine(angle)*speed+65,sine(angle)*speed,1.6f+rnd()*1.1f,float(1+int(rnd()*4)),colors[j%4],true};}}
load=max(0,load-dt*4);int next=0;for(int i=0;i<np;i++){auto p=parts[i];p.x+=p.vx*dt;p.y+=p.vy*dt;p.vy+=210*dt;p.life-=dt;if(p.oil&&p.y>=H-15&&p.life>0){if(ns<Max)stains[ns++]={clamp(p.x,0,W-3),H-15+rnd()*5,p.s*2+rnd()*5,p.color};p.life=0;}if(p.life>0&&p.y<H-10)parts[next++]=p;}np=next;}
int render(){ni=0;for(int x=0;x<W;x+=20)rect(x,0,1,H,0x24313d);for(int y=0;y<H;y+=20)rect(0,y,W,1,0x24313d);for(int i=0;i<ns;i++){auto p=stains[i];rect(roundValue(p.x),roundValue(p.y),p.s,2,p.color);}rect(OX+2,OY+148,108,5,0x101820);
if(!removed)rect(OX,OY,22*S,30*S,0xffffff,1,1);else for(int i=0;i<n;i++){auto p=pixels[i];if(p.alive)rect(p.x,p.y,S,S,p.color);}
for(int i=0;i<np;i++){auto p=parts[i];rect(roundValue(p.x),roundValue(p.y),p.s,p.s,p.color,min(1,p.life*2));}
float x=roundValue(sx),y=roundValue(sy);rect(x-79,y-12,26,24,0x293642);rect(x-75,y-9,24,18,0xe2a04b);rect(x-51,y-7,52,14,0x6b7b87);rect(x-48,y-4,47,8,0xb8c6ce);for(int i=0;i<8;i++){float px=x-50+(i*7+int(clockTime*65)%7)%49;rect(px,y-9,3,3,0x27313b);rect(px,y+6,3,3,0x27313b);}return ni;}
}
