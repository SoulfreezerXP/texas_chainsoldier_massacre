#pragma once

#include "renderer.h"

namespace game {
// Visual-only building coverage. Its walls retain their existing collision objects.
class BuildingVisual {
    WorldCoordinates origin;
    Bounds interior; // Relative to origin; independent of doorway/collision damage.
    SpriteFrame roof;
    bool visible=true;
public:
    constexpr BuildingVisual(WorldCoordinates position,Bounds localInterior,SpriteFrame image)
        :origin(position),interior(localInterior),roof(image){}
    void update(WorldCoordinates player){
        const double x=player.x-origin.x,y=player.y-origin.y;
        visible=!(x>=interior.left&&x<interior.right&&y>=interior.top&&y<interior.bottom);
    }
    bool roofVisible() const{return visible;}
    template<class Target>
    void draw(Target& target) const{
        if(visible)target.texturedQuad(axisAligned(origin.x,origin.y,roof.width,roof.height),roof);
    }
};
} // namespace game
