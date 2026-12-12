#pragma once

#include "renderer.h"

namespace game {
// The player owns the playback state. Its frame definitions are immutable
// and shared, independent of the renderer's instance submission.
constexpr int PlayerFrameSize=52,PlayerSheetColumns=4,WalkFrames=8,WalkTicks=32;
constexpr SpriteFrame IdleFrame{0,0,0,PlayerFrameSize,PlayerFrameSize};
constexpr SpriteFrame walkFrame(int index) {
    return {1,(index%PlayerSheetColumns)*PlayerFrameSize,
              (index/PlayerSheetColumns)*PlayerFrameSize,
              PlayerFrameSize,PlayerFrameSize};
}
struct WalkSequence {
    unsigned short frames[WalkTicks]{};
    constexpr WalkSequence() {
        for(int i=0;i<WalkTicks;++i) frames[i]=static_cast<unsigned short>(i/4);
    }
};
inline constexpr WalkSequence walkSequence{};

class WalkAnimation {
    // The slot rate describes the clip, not the number of update calls.
    // Preserve the original 32/120-second walk cycle.
    double cursor=0;
    SpriteFrame current=IdleFrame;
public:
    void reset(){cursor=0;current=IdleFrame;}
    int index() const{return int(cursor);}
    double position() const{return cursor;}
    SpriteFrame frame() const{return current;}
    void select(bool walking){
        current=walking?walkFrame(walkSequence.frames[index()]):IdleFrame;
    }
    void update(float dt,bool moved,bool walking){
        if(moved&&dt>0){
            cursor+=double(dt)*TicksPerSecond;
            // Keep the continuous cursor bounded for long-running games.
            while(cursor>=WalkTicks)cursor-=WalkTicks;
        }
        select(walking);
    }
};
} // namespace game
