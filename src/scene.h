#pragma once

#include "renderer.h"

namespace game {
// Static level content and its provisional material artwork.
// Individual geometry remains in the unchanged CollisionWorld.
class Scene {
    CollisionWorld& world;
    int n=0;
    void addTerrain(int x,int y,int w,int h,int tag,int holeLeft=0,int holeTop=0,int holeRight=0,int holeBottom=0){
        world.addGridObject({double(x),double(y)},tag,w,h,TerrainUnit,tag!=Steel,[=](int localX,int localY)->U{
            const int wx=x+localX,wy=y+localY;
            if(wx>=holeLeft&&wx<holeRight&&wy>=holeTop&&wy<holeBottom)return 0;
            return 1;
        });
    }
public:
    constexpr explicit Scene(CollisionWorld& w):world(w){}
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
        addTerrain(1040,848,84,36,Furniture);addTerrain(1072,932,88,48,Furniture);
        addTerrain(1424,864,96,44,Furniture);addTerrain(1040,600,108,36,Furniture);
        addTerrain(1480,600,40,44,Steel);
        constexpr int tx[]={1280,1280,1400},ty[]={930,740,700};
        for(int e=0;e<EnemyCount;++e)world.addGridObject({double(tx[e]-12),double(ty[e]-14)},Robot,24,28,2,true,[&](int localX,int localY)->U{
            const int x=localX/2,y=localY/2;
            const bool head=y<5&&x>=3&&x<=8,body=y>=4&&y<=10&&x>=2&&x<=9,arms=y>=5&&y<=9&&(x==0||x==1||x==10||x==11),legs=y>=11&&((x>=2&&x<=4)||(x>=7&&x<=9));
            if(!(head||body||arms||legs))return 0;
            ++n;
            U color=head||arms?0xb5ab82:legs?0x3c4651:0x596e50;
            if(head&&y==2)color=0x5e4936;
            return color;
        });
    }
    template<class Target>
    void drawBackground(Target& renderer) const{
        const auto view=renderer.view();
        const auto cx=view.left,cy=view.top;
        renderer.rect(0,0,WorldWidth,WorldHeight,0x354738);
        for(int y=int(cy/32)*32;y<cy+H;y+=32)for(int x=int(cx/32)*32;x<cx+W;x+=32)
            if((x/32+y/32)%2==0)renderer.rect(x,y,32,32,0x384b3b);
        renderer.rect(1216,1040,128,560,0x686457);
        renderer.rect(1000,560,560,480,0x846d55);
        renderer.rect(1016,576,316,224,0x6f7a76);
        renderer.rect(1344,576,200,224,0x77766b);
        for(int x=1020;x<1544;x+=32)renderer.rect(x,812,1,212,0x685746);
        for(int y=832;y<1024;y+=32)renderer.rect(1016,y,528,1,0x685746);
    }
    template<class Target>
    void drawTerrainAndRobots(Target& renderer,bool robots){
        world.visit(renderer.view(),-1,[&](int id){
            const auto& chunk=world.chunks[id];
            const int tag=world.objects[chunk.objectId].tag;
            if(robots){
                if(tag!=Robot)return false;
                for(int i=chunk.layer2.first;i<chunk.layer2.first+chunk.layer2.count;++i){
                    const auto& q=world.quads[i];if(q.alive)renderer.quad(world.worldQuad(id,q),q.color);
                }
            }else if(isTerrain(tag)){
                const auto shape=world.activeShape(id);
                for(int i=shape.first;i<shape.first+shape.count;++i){
                    const auto& q=world.quads[i];if(!q.alive)continue;
                    // Preserve the previous 4-unit artwork pattern independently of
                    // the coarse collision shape; absent fine quads draw nothing.
                    for(double y=0;y<q.height;y+=TerrainUnit)for(double x=0;x<q.width;x+=TerrainUnit){
                        const auto tile=world.transform(id,q.x+x,q.y+y,TerrainUnit,TerrainUnit);
                        U color=tag==Wood?0xb6a08b:tag==Steel?0x627987:0x8c5c37;
                        const int tx=int(tile.center.x/TerrainUnit),ty=int(tile.center.y/TerrainUnit);
                        if((tx+ty)%5==0)color=tag==Wood?0x9c806c:tag==Steel?0x80939e:0xa77249;
                        renderer.quad(tile,color);
                    }
                }
            }
            return false;
        });
    }
};
} // namespace game
