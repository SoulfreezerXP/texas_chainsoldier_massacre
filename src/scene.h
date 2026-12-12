#pragma once

#include "enemy.h"
#include "building_visual.h"

namespace game {
// Static level content and its provisional material artwork.
// Individual geometry remains in the unchanged CollisionWorld.
class Scene {
    CollisionHandler& collision;
    CollisionWorld& world;
    Enemy enemies[EnemyCount];
    BuildingVisual building{{1000,560},{16,16,544,464},{2,464,0,560,480}};
    int n=0,enemyCount=0;
    void addTerrain(int x,int y,int w,int h,int tag,int holeLeft=0,int holeTop=0,int holeRight=0,int holeBottom=0,U art=1){
        world.addGridObject({double(x),double(y)},tag,w,h,TerrainUnit,tag!=Steel,[=](int localX,int localY)->U{
            const int wx=x+localX,wy=y+localY;
            if(wx>=holeLeft&&wx<holeRight&&wy>=holeTop&&wy<holeBottom)return 0;
            return art;
        });
    }
public:
    constexpr explicit Scene(CollisionHandler& handler):collision(handler),world(handler.world()),enemies{}{}
    int robotCells() const{return n;}
    void reset(bool regression=false){
        n=0;enemyCount=0;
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
        for(auto& enemy:enemies)enemy.attach(collision);
        if(regression){
            for(int e=0;e<RegressionEnemyCount;++e)n+=enemies[enemyCount++].resetRegression(tx[e],ty[e],e%2?-1:1);
            return;
        }
        const auto spawn=[&](int x,int y,int variant,int direction,bool vertical,float speed,double range){
            n+=enemies[enemyCount++].reset(x,y,variant,direction,vertical,speed,range);
        };
        // Five indoor inhabitants; one standing, four walking.
        spawn(1280,930,0,1,false,36,18);
        spawn(1280,740,3,-1,false,52,58);
        spawn(1400,700,1,1,true,49,50);
        spawn(1370,930,2,-1,false,44,55);
        spawn(1200,670,3,1,false,0,0);
        // Fifty outdoor pedestrians on staggered, bounded patrols.
        // Leave the doorway and initial player position free.
        for(int i=0;i<30;++i){
            const int row=i/10,col=i%10;
            const int x=650+col*119+(row%2)*18;
            const int y=1100+row*125+(i*17)%23;
            spawn(x,y,i%4,i%2?1:-1,row%2==1,48.f+(i%7)*7,42+(i%4)*12);
        }
        for(int i=0;i<20;++i){
            const int side=i/10,j=i%10;
            const int x=(side?1680:680)+(j%3)*93;
            const int y=490+(j/3)*153+(j%3)*27;
            spawn(x,y,i%4,i%2?-1:1,j%2==0,48.f+(i%6)*8,48+(i%3)*15);
        }
    }
    void update(float dt){for(int i=0;i<enemyCount;++i)enemies[i].update(dt);}
    void resolveDefeats(ParticleSystem& particles){for(int i=0;i<enemyCount;++i)enemies[i].resolveDefeat(particles);}
    void updateBuilding(WorldCoordinates position){building.update(position);}
    bool roofVisible() const{return building.roofVisible();}
    template<class Target>
    void drawOverhead(Target& renderer) const{building.draw(renderer);}
    int inhabitants() const{return enemyCount;}
    int remaining() const{int count=0;for(int i=0;i<enemyCount;++i)if(enemies[i].alive())++count;return count;}
    template<class Target>
    void drawLights(Target& renderer) const{
        renderer.light({1280,1075},200,0xffba70,.92f);
        renderer.light({1648,853},175,0x8db6ce,.52f);
        if(!building.roofVisible()){
            renderer.light({1170,920},240,0xffcc89,.84f);
            renderer.light({1270,680},205,0xffe0b0,.7f);
            renderer.light({1430,720},170,0xa6c9e6,.56f);
        }
    }
    double enemyX(int i) const{return i>=0&&i<enemyCount&&enemies[i].valid()?enemies[i].pose().position.x:0;}
    double enemyY(int i) const{return i>=0&&i<enemyCount&&enemies[i].valid()?enemies[i].pose().position.y:0;}
    double enemyAnimation(int i) const{return i>=0&&i<enemyCount?enemies[i].animationPosition():0;}
    template<class Target>
    void drawEnemies(Target& target) const{for(int i=0;i<enemyCount;++i)enemies[i].draw(target);}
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
        const auto view=renderer.view();
        for(int y=int(view.top/80)*80;y<view.bottom;y+=80)for(int x=int(view.left/80)*80;x<view.right;x+=80){
            const U seed=U(x+23)*73856093u^U(y+31)*19349663u;
            const int gx=x+int(seed%49),gy=y+int((seed>>9)%49);
            if((gx>970&&gx<1590&&gy>530&&gy<1070)||(gx>1190&&gx<1370&&gy>=1010))continue;
            if(gx>1580&&gx<1720&&gy>790&&gy<912)continue;
            const int size=18+int((seed>>15)%19);
            renderer.texturedQuad(axisAligned(gx,gy,size,size),{4,int(seed%4)*64,112,64,64});
        }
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
