#pragma once

#include "saw.h"
#include "player_animation.h"

namespace game {
class Player {
    CollisionHandler& collision;
    int id=-1;
    bool blockPeople=true;
    int movementX=0,movementY=0,direction=0,facing=4;
    int lastHorizontalDirection=0,lastVerticalDirection=4;
    float movementSpeed=0;
    WalkAnimation animation;
    double visualX=0,visualY=-1;
    void rememberDirection(int d){
        if(d==1||d==3)lastHorizontalDirection=d;
        else if(d==2||d==4)lastVerticalDirection=d;
    }
    float travelDistance(float dt){
        const float speed=movementSpeed;
        const float ramp=min(dt,max(0,(Speed-speed)/Acceleration));
        const float endSpeed=min(Speed,speed+Acceleration*ramp);
        movementSpeed=endSpeed;
        return (speed+endSpeed)*.5f*ramp+endSpeed*(dt-ramp);
    }
    bool tryMoveTo(double x,double y,Saw& saw){
        const Bounds limits{BodyHalfExtent,BodyHalfExtent,WorldWidth-BodyHalfExtent,WorldHeight-BodyHalfExtent};
        if(!collision.tryMove(id,{x,y},limits,[&](int tag){return isTerrain(tag)||(blockPeople&&tag==Robot);}))return false;
        saw.follow(position());return true;
    }
    void moveAlongPath(double dx,double dy,Saw& saw,bool cutting){
        WorldCoordinates previous=position(),point;
        BresenhamPath path(previous,{previous.x+dx,previous.y+dy});
        while(path.next(point)){
            const double sx=point.x-previous.x,sy=point.y-previous.y;
            previous=point;
            const auto p=position();
            if(!tryMoveTo(p.x+sx,p.y+sy,saw)){
                if(sx&&sy){
                    tryMoveTo(position().x+sx,position().y,saw);
                    tryMoveTo(position().x,position().y+sy,saw);
                }
            }
            if(cutting)saw.cut();
        }
    }
public:
    constexpr explicit Player(CollisionHandler& handler):collision(handler){}
    void reset(bool collideWithPeople=true){
        blockPeople=collideWithPeople;
        movementX=movementY=direction=0;facing=4;
        lastHorizontalDirection=0;lastVerticalDirection=4;movementSpeed=0;
        animation.reset();visualX=0;visualY=-1;
        id=collision.world().addRectangle({SpawnX,SpawnY},PlayerTag,PlayerWidth,PlayerHeight,
            {PlayerWidth*.5,PlayerHeight*.5},
            {PlayerWidth*.5-BodyHalfExtent,PlayerHeight*.5-BodyHalfExtent,
             PlayerWidth*.5+BodyHalfExtent,PlayerHeight*.5+BodyHalfExtent});
    }
    const Object& pose() const{return collision.world().objects[id];}
    WorldCoordinates position() const{return pose().position;}
    int axisX() const{return movementX;}
    int axisY() const{return movementY;}
    float directionScale() const{return movementX&&movementY?DiagonalScale:1.f;}
    float velocityX() const{return axisX()*movementSpeed*directionScale();}
    float velocityY() const{return axisY()*movementSpeed*directionScale();}
    int moveDirection() const{return direction;}
    int facingDirection() const{return facing;}
    int turnReference() const{return facing%2?lastVerticalDirection:lastHorizontalDirection;}
    bool walking() const{return movementX||movementY;}
    int animationIndex() const{return animation.index();}
    double animationPosition() const{return animation.position();}
    SpriteFrame frame() const{return animation.frame();}
    // Commands update intent; time advances only inside update.
    void setMovement(int x,int y,int target){
        const int nextX=x<0?-1:x>0?1:0,nextY=y<0?-1:y>0?1:0;
        if(!nextX&&!nextY)movementSpeed=0;
        else if(!((nextX&&nextX==movementX)||(nextY&&nextY==movementY)))movementSpeed=StartSpeed;
        movementX=nextX;movementY=nextY;
        direction=target>=1&&target<=4?target:0;
        if(movementX)rememberDirection(movementX>0?1:3);
        if(movementY)rememberDirection(movementY>0?2:4);
        if(direction){facing=direction;rememberDirection(direction);}
        animation.select(walking());
    }
    void update(float dt,Saw& saw,bool cutting){
        // Preserve the current shared visual facing without a draw-time Saw dependency.
        visualX=saw.pose().cosine;visualY=saw.pose().sine;
        if(!walking()){animation.update(dt,false,false);return;}
        const float distance=travelDistance(dt)*directionScale();
        const double dx=axisX()*distance,dy=axisY()*distance;
        const auto old=position();
        if(cutting&&!(movementX&&movementY)&&
            saw.pose().cosine*axisX()+saw.pose().sine*axisY()>.999f)
            saw.cutTerrain(minimum(old.x,old.x+dx)-DrillingHalfExtent,minimum(old.y,old.y+dy)-DrillingHalfExtent,
                           maximum(old.x,old.x+dx)+DrillingHalfExtent,maximum(old.y,old.y+dy)+DrillingHalfExtent);
        moveAlongPath(dx,dy,saw,cutting);
        animation.update(dt,position().x!=old.x||position().y!=old.y,true);
    }
    template<class Target>
    void draw(Target& renderer) const{
        const auto p=position();
        renderer.sprite(p,visualX,visualY,frame());
    }
};
} // namespace game
