// Top-down game composition. Geometry, gameplay, effects and rendering are separate.
#include "player.h"
#include "scene.h"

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

namespace game {
class Game {
    CollisionHandler collision;
    ParticleSystem particles;
    Player player{collision};
    Saw saw{collision,particles};
    Scene scene{collision};
    Renderer renderer;
    bool bot=false;
    int botStage=0,result=0;
    float clockTime=0;
    void updateBot(){
        const auto p=player.position();
        if(botStage==0&&p.y<=760)++botStage;
        if(botStage==1&&p.x>=1400)++botStage;
        if(botStage==2&&saw.aimedNorth())++botStage;
        if(botStage==3&&p.y<=500){
            bot=false;player.setMovement(0,0,0);
            result=saw.robotCount()==scene.robotCells()&&saw.terrainCount()>0?1:-1;
        }
        if(bot)player.setMovement(botStage==1?1:0,(botStage==0||botStage==3)?-1:0,botStage==1?1:4);
    }
public:
    void reset(bool regression=false){
        bot=false;botStage=result=0;clockTime=0;
        collision.reset();particles.reset();player.reset(!regression);saw.reset(player.position());scene.reset(regression);scene.updateBuilding(player.position());
    }
    void move(int x,int y,int target){if(!bot)player.setMovement(x,y,target);}
    void press(bool value){if(!bot)saw.press(value);}
    void enableSaw(bool value){if(!bot)saw.setEnabled(value);}
    void startBot(){if(saw.isEnabled()){reset(true);bot=true;}}
    bool runningBot() const{return bot;}
    int botResult() const{return result;}
    bool active() const{return saw.active(bot);}
    float time() const{return clockTime;}
    const Player& getPlayer() const{return player;}
    const Saw& getSaw() const{return saw;}
    const Scene& getScene() const{return scene;}
    CollisionHandler& getCollision(){return collision;}
    const ParticleSystem& getParticles() const{return particles;}
    const Renderer& getRenderer() const{return renderer;}
    float cameraX() const{return clamp(float(player.position().x-W*.5),0,float(WorldWidth-W));}
    float cameraY() const{return clamp(float(player.position().y-H*.5),0,float(WorldHeight-H));}
    // Keep the existing motion substeps and ordering for gameplay regression tests.
    void update(float dt){
        dt=clamp(dt,0,.035f);if(dt<=0)return;
        const int steps=int(dt*TicksPerSecond)+1;
        const float h=dt/steps;
        for(int k=0;k<steps;++k){
            clockTime+=h;
            if(bot)updateBot();
            else scene.update(h);
            const int before=saw.robotCount();
            saw.update(h,player.facingDirection(),player.turnReference(),bot);
            player.update(h,saw,active());
            saw.finishStep(h,bot);
            if(saw.robotCount()!=before)scene.resolveDefeats(particles);
        }
        scene.updateBuilding(player.position());
        particles.update(dt,collision);
    }
    int draw(){
        renderer.begin(player.position());
        scene.drawBackground(renderer);
        particles.drawStains(renderer);
        scene.drawTerrain(renderer);
        particles.draw(renderer);
        scene.drawEnemies(renderer);
        player.draw(renderer);
        saw.draw(renderer);
        scene.drawOverhead(renderer);
        scene.drawLights(renderer);
        renderer.light(player.position(),290,0xffdcb1,.72f);
        if(active()){
            const auto& p=saw.pose();
            renderer.light({p.position.x+p.cosine*48,p.position.y+p.sine*48},95,0xff8c38,.2f+.7f*saw.motorLoad());
        }
        return renderer.size();
    }
};
// No process-global gameplay fields; one explicitly owned game instance.
// The freestanding reactor has no host-managed C++ startup routine.
// Require constant initialization, including the references to owned subsystems.
static constinit Game gameInstance{};
} // namespace game

using namespace game;
extern "C" {
void reset(){gameInstance.reset();}
void reset_regression(){gameInstance.reset(true);}
void move_axes(int x,int y,int target){gameInstance.move(x,y,target);}
void move(int d){move_axes(d==1?1:d==3?-1:0,d==2?1:d==4?-1:0,d);}
int movement_x(){return gameInstance.getPlayer().axisX();}
int movement_y(){return gameInstance.getPlayer().axisY();}
float movement_velocity_x(){return gameInstance.getPlayer().velocityX();}
float movement_velocity_y(){return gameInstance.getPlayer().velocityY();}
void set_saw_enabled(int enabled){gameInstance.enableSaw(enabled!=0);}
int saw_enabled(){return gameInstance.getSaw().isEnabled();}
int turn_reference(){return gameInstance.getPlayer().turnReference();}
void press(int p){gameInstance.press(p!=0);}
void start_bot(){gameInstance.startBot();}
int active(){return gameInstance.active();}
int running_bot(){return gameInstance.runningBot();}
int count(){return gameInstance.getScene().robotCells();}
int roof_visible(){return gameInstance.getScene().roofVisible();}
double enemy_x(int i){return gameInstance.getScene().enemyX(i);}
double enemy_y(int i){return gameInstance.getScene().enemyY(i);}
double enemy_animation(int i){return gameInstance.getScene().enemyAnimation(i);}
int inhabitants(){return gameInstance.getScene().inhabitants();}
int remaining(){return gameInstance.getScene().remaining();}
int level_complete(){return gameInstance.getScene().remaining()==0;}
int cut_count(){return gameInstance.getSaw().robotCount();}
int effect_pulse_count(){return gameInstance.getSaw().pulseCount();}
int terrain_cut_count(){return gameInstance.getSaw().terrainCount();}
int bot_result(){return gameInstance.botResult();}
int move_direction(){return gameInstance.getPlayer().moveDirection();}
int facing_direction(){return gameInstance.getPlayer().facingDirection();}
float saw_angle(){return float(gameInstance.getSaw().pose().rotation);}
int terrain_at(int x,int y){return gameInstance.getCollision().tagAt(double(x)*TerrainUnit+TerrainUnit*.5,double(y)*TerrainUnit+TerrainUnit*.5,isTerrain,Steel);}
int collision_storage_ok(){return !gameInstance.getCollision().world().failed;}
int collision_object_count(){return gameInstance.getCollision().world().objectCount;}
int collision_chunk_count(){return gameInstance.getCollision().world().chunkCount;}
int fine_chunk_count(){return gameInstance.getCollision().world().fineChunkCount();}
double saw_chain_phase(){return gameInstance.getSaw().phase();}
int saw_quad_count(){
    const auto& w=gameInstance.getCollision().world();
    const auto& o=gameInstance.getSaw().pose();
    int n=0;for(int i=o.firstChunk;i<o.firstChunk+o.chunkCount;++i)n+=w.activeShape(i).count;
    return n;
}
int saw_contains_local(double x,double y){
    const auto& saw=gameInstance.getSaw();
    const auto& o=saw.pose();const auto fx=o.cosine,fy=o.sine;
    return gameInstance.getCollision().world().objectOverlapsQuad(saw.objectId(),
        {{o.position.x+fx*x-fy*y,o.position.y+fy*x+fx*y},fx,fy,.001,.001});
}
double player_object_width(){return gameInstance.getPlayer().pose().width;}
double player_object_height(){return gameInstance.getPlayer().pose().height;}
int player_chunk_count(){return gameInstance.getPlayer().pose().chunkCount;}
double player_x(){return gameInstance.getPlayer().position().x;}
double player_y(){return gameInstance.getPlayer().position().y;}
float camera_x(){return gameInstance.cameraX();}
float camera_y(){return gameInstance.cameraY();}
float render_camera_x(){return float(gameInstance.getRenderer().view().left);}
float render_camera_y(){return float(gameInstance.getRenderer().view().top);}
float motor_load(){return gameInstance.getSaw().motorLoad();}
float time_value(){return gameInstance.time();}
int particle_count(){return gameInstance.getParticles().size();}
int stain_count(){return gameInstance.getParticles().stainCount();}
int animation_index(){return gameInstance.getPlayer().animationIndex();}
double animation_position(){return gameInstance.getPlayer().animationPosition();}
int animation_layer(){return gameInstance.getPlayer().frame().layer;}
int animation_frame_x(){return gameInstance.getPlayer().frame().x;}
int animation_frame_y(){return gameInstance.getPlayer().frame().y;}
int texture_width(){return SheetWidth;}
int texture_height(){return SheetHeight;}
int texture_layers(){return SheetLayers;}
int instance_stride(){return sizeof(Instance)/sizeof(float);}
int instance_capacity(){return Max*2;}
int instance_dropped(){return gameInstance.getRenderer().droppedCount();}
const void* instance_data(){return gameInstance.getRenderer().data();}
int light_count(){return gameInstance.getRenderer().lightsSize();}
const void* light_data(){return gameInstance.getRenderer().lightData();}
void step(float dt){gameInstance.update(dt);}
int render(){return gameInstance.draw();}
}
