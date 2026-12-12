#pragma once

#include "enemy.h"
#include "building_visual.h"

namespace game {
// Static level content and its provisional material artwork.
// Individual geometry remains in the unchanged CollisionWorld.
class Scene {
    CollisionWorld& world;
    Enemy enemies[EnemyCount];
    BuildingVisual building{{1000,560},{16,16,544,464},{2,464,0,560,480}};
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
    void updateBuilding(WorldCoordinates position){building.update(position);}
    bool roofVisible() const{return building.roofVisible();}
    template<class Target>
    void drawOverhead(Target& renderer) const{building.draw(renderer);}
    double enemyX(int i) const{return i>=0&&i<EnemyCount?enemies[i].pose().position.x:0;}
    template<class Target>
    void drawEnemies(Target& target) const{for(const auto& enemy:enemies)enemy.draw(target);}
    // Repeat authored material regions at their native world-pixel scale.
    template<class Target>
    static void tileArea(Target& target,int x,int y,int w,int h,SpriteFrame frame){
        const auto view=target.view();
        const int startX=int(maximum(0,(view.left-x)/frame.width))*frame.width;
        const int startY=int(maximum(0,(view.top-y)/frame.height))*frame.height;
        for(int dy=startY;dy<h&&y+dy<view.bottom;dy+=frame.height)
            for(int dx=startX;dx<w&&x+dx<view.right;dx+=frame.width){
                const int tw=int(minimum(frame.width,w-dx)),th=int(minimum(frame.height,h-dy));
                target.texturedQuad(axisAligned(x+dx,y+dy,tw,th),{frame.layer,frame.x,frame.y,tw,th});
            }
    }
    template<class Target>
    void drawBackground(Target& renderer) const{
        tileArea(renderer,0,0,int(WorldWidth),int(WorldHeight),{2,0,0,192,192});
        tileArea(renderer,1216,1040,128,560,{2,192,0,128,128});
        tileArea(renderer,1000,560,560,480,{2,192,128,128,128});
        tileArea(renderer,1016,576,316,224,{2,320,0,128,128});
        tileArea(renderer,1344,576,200,224,{2,320,0,128,128});
        // Existing visual-only exterior structure.
        tileArea(renderer,1600,808,100,84,{2,320,128,64,64});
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
                    SpriteFrame frame{2,(tag==Steel?384:320)+lx%64,128+ly%64,4,4};
                    if(tag==Furniture){
                        constexpr SpriteFrame furniture[]={{2,0,256,168,72},{2,168,256,176,96},
                            {2,0,352,192,88},{2,192,352,216,72}};
                        const auto image=furniture[q.color-1];
                        const int u=int(lx*image.width/object.width),v=int(ly*image.height/object.height);
                        const int right=int((lx+4)*image.width/object.width),bottom=int((ly+4)*image.height/object.height);
                        frame={2,image.x+u,image.y+v,right-u,bottom-v};
                    }
                    renderer.texturedQuad(tile,frame);
                }
            }
            return false;
        });
    }
};
} // namespace game
