#include "../src/player.h"
#include <cassert>
#include <cmath>

extern "C" double sine(double x){return std::sin(x);}
extern "C" double cosine(double x){return std::cos(x);}

namespace {
struct TextSink {
    int sprites=0;
    int rectangles=0;
    int quads=0;
    void rect(double,double,double,double,game::U,float=1){++rectangles;}
    void quad(const collision::OrientedQuad&,game::U,float=1){++quads;}
    void texturedQuad(const collision::OrientedQuad&,game::SpriteFrame){++quads;}
    void sprite(collision::WorldCoordinates,double,double,game::SpriteFrame){++sprites;}
};
}

int main(){
    static game::CollisionHandler collision;
    static game::ParticleSystem particles;
    game::Player player(collision);
    game::Saw saw(collision,particles);
    collision.reset();
    player.reset();
    saw.reset(player.position());
    saw.setEnabled(true);
    player.setMovement(1,0,1);
    saw.update(game::FixedDt,1,0,false);
    player.update(game::FixedDt,saw,false);
    const auto position=player.position();
    const auto cursor=player.animationPosition();
    const auto phase=saw.phase();
    TextSink sink;
    const auto& readOnlyPlayer=player;
    const auto& readOnlySaw=saw;
    readOnlyPlayer.draw(sink);
    readOnlySaw.draw(sink);
    readOnlyPlayer.draw(sink);
    assert(sink.sprites==2&&sink.rectangles==2&&sink.quads>0);
    assert(player.position().x==position.x&&player.position().y==position.y);
    assert(player.animationPosition()==cursor&&saw.phase()==phase);
    game::WalkAnimation normal,slow;
    for(int i=0;i<12;++i){
        normal.update(game::FixedDt,true,true);
        slow.update(game::FixedDt*.5f,true,true);
    }
    assert(std::abs(normal.position()-2*slow.position())<1e-8);
    const auto paused=slow.position();
    slow.update(0,true,true);
    assert(slow.position()==paused);
}
