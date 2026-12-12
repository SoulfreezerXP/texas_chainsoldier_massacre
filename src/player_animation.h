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
    int cursor=0;
public:
    void reset(){cursor=0;}
    void advance(){if(++cursor==WalkTicks)cursor=0;}
    int index() const{return cursor;}
    SpriteFrame frame(bool walking) const {
        return walking?walkFrame(walkSequence.frames[cursor]):IdleFrame;
    }
};
} // namespace game
