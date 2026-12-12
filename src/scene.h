#pragma once

#include "enemy.h"

namespace game {
// Static level content and its provisional material artwork.
// Individual geometry remains in the unchanged CollisionWorld.
class Scene {
    CollisionWorld& world;
    Enemy enemies[EnemyCount];
    int n=0;
    void addTerrain(int x,int y,int w,int h,int tag,int holeLeft=0,int holeTop=0,int holeRight=0,int holeBottom=0,U art=1){
        world.addGridObject({double(x),double(y)},tag,w,h,TerrainUnit,tag!=Steel,[=](int localX,int localY)->U{
            const int wx=x+localX,wy=y+localY;
            if(wx>=holeLeft&&wx<holeRight&&wy>=holeTop&&wy<holeBottom)return 0;
            return art;
        });
    }
public:
    constexpr explicit Scene(CollisionHandler& handler):world(handler.world()),
        enemies{Enemy(handler),Enemy(handler),Enemy(handler)}{}
    int robotCells() const{return n;}
    void reset(){
        n=0;
        // Keep the original house footprint and holes, without overlapping walls.
        addTerrain(1000,560,544,16,Wood);
        addTerrain(1000,1024,544,16,Wood,1240,1024,1320,1040);
        addTerrain(1000,576,16,448,Wood);
        addTerrain(1544,560,16,480,Steel);
        addTerrain(1016,800,528,12,Wood,1240,800,1320,812);
        addTerrain(1332,576,12,224,Wood,1332,664,1344,736);
        addTerrain(1040,848,84,36,Furniture,0,0,0,0,1); // table
        addTerrain(1072,932,88,48,Furniture,0,0,0,0,2); // sofa
        addTerrain(1424,864,96,44,Furniture,0,0,0,0,3); // cabinet
        addTerrain(1040,600,108,36,Furniture,0,0,0,0,4); // bed
        addTerrain(1480,600,40,44,Steel);
        constexpr int tx[]={1280,1280,1400},ty[]={930,740,700};
        for(int e=0;e<EnemyCount;++e)n+=enemies[e].reset(tx[e],ty[e],e%2?-1:1);
    }
    void update(float dt){for(auto& enemy:enemies)enemy.update(dt);}
    double enemyX(int i) const{return i>=0&&i<EnemyCount?enemies[i].pose().position.x:0;}
    template<class Target>
    void drawEnemies(Target& target) const{for(const auto& enemy:enemies)enemy.draw(target);}
    // The tiles are authored in a single static environment sheet.
    template<class Target>
    static void tileArea(Target& target,int x,int y,int w,int h,int tile){
        const auto view=target.view();
        const int startX=int(maximum(0,(view.left-x)/32))*32;
        const int startY=int(maximum(0,(view.top-y)/32))*32;
        for(int dy=startY;dy<h&&y+dy<view.bottom;dy+=32)
            for(int dx=startX;dx<w&&x+dx<view.right;dx+=32){
                const int tw=int(minimum(32,w-dx)),th=int(minimum(32,h-dy));
                target.texturedQuad(axisAligned(x+dx,y+dy,tw,th),{2,tile*32,0,tw,th});
            }
    }
    template<class Target>
    void drawBackground(Target& renderer) const{
        tileArea(renderer,0,0,int(WorldWidth),int(WorldHeight),0);
        tileArea(renderer,1216,1040,128,560,1);
        tileArea(renderer,1000,560,560,480,2);
        tileArea(renderer,1016,576,316,224,3);
        tileArea(renderer,1344,576,200,224,3);
        // Small exterior structure, visual-only in this first art pass.
        renderer.rect(1612,822,100,84,0x202c24,.35f);
        tileArea(renderer,1600,808,100,84,4);
        renderer.rect(1600,848,100,4,0x574735);
    }
    template<class Target>
    void drawTerrain(Target& renderer){
        world.visit(renderer.view(),-1,[&](int id){
            const auto& chunk=world.chunks[id];
            const auto& object=world.objects[chunk.objectId];
            const int tag=object.tag;
            if(!isTerrain(tag))return false;
            const auto shape=world.activeShape(id);
            for(int i=shape.first;i<shape.first+shape.count;++i){
                const auto& q=world.quads[i];
                if(!q.alive)continue;
                for(double y=0;y<q.height;y+=TerrainUnit)for(double x=0;x<q.width;x+=TerrainUnit){
                    const auto tile=world.transform(id,q.x+x,q.y+y,TerrainUnit,TerrainUnit);
                    const int lx=int(chunk.offset.x+q.x+x),ly=int(chunk.offset.y+q.y+y);
                    SpriteFrame frame{2,(tag==Steel?5:4)*32+lx%32,ly%32,4,4};
                    if(tag==Furniture){
                        const int u=int(lx*48/object.width),v=int(ly*48/object.height);
                        const int right=int((lx+4)*48/object.width),bottom=int((ly+4)*48/object.height);
                        frame={2,int(q.color-1)*48+u,32+v,right-u,bottom-v};
                    }
                    renderer.texturedQuad(tile,frame);
                }
            }
            return false;
        });
    }
};
} // namespace game
