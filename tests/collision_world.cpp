#include "../src/collision_world.h"
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace collision;
static CollisionWorld world;
static bool near(double a,double b) { return std::abs(a-b)<1e-9; }

int main() {
    // SAT for axis-aligned and rotated rectangle pairs, including AABB false positives.
    const auto box=axisAligned(0,0,10,10);
    assert(overlaps(box,axisAligned(9,9,2,2)));
    assert(!overlaps(box,axisAligned(10,0,2,2)));
    const double diagonal=std::sqrt(.5);
    const OrientedQuad rotated{{0,0},diagonal,diagonal,10,1};
    const auto corner=axisAligned(6,-7,1,1);
    assert(intersects(rotated.bounds(),corner.bounds()));
    assert(!overlaps(rotated,corner));
    assert(overlaps(rotated,axisAligned(4,4,1,1)));
    const OrientedQuad crossing{{0,0},diagonal,-diagonal,10,1};
    assert(overlaps(rotated,crossing));
    const OrientedQuad distant{{20,20},diagonal,-diagonal,10,1};
    assert(!overlaps(rotated,distant));

    // Continuous endpoints, diagonal test positions and object-specific angular steps.
    BresenhamPath path({.25,1.75},{19.5,-5.125});
    WorldCoordinates p,previous{.25,1.75};
    int steps=0;
    while(path.next(p)) {
        assert(std::abs(p.x-previous.x)<=1.000001);
        assert(std::abs(p.y-previous.y)<=1.000001);
        previous=p;++steps;
        assert(steps<=20);
    }
    assert(steps==20&&near(p.x,19.5)&&near(p.y,-5.125));
    assert(rotationSteps(.5,100,1)>rotationSteps(.5,10,1));
    assert(rotationSteps(-.5,100,1)==rotationSteps(.5,100,1));

    // One large Object, three local chunks, prepared identical intact coverage.
    world.clear();
    const int wall=world.addGridObject({320,320},1,96,32,4,true,[](int,int){return 1u;});
    assert(wall==0&&!world.failed&&world.objects[wall].chunkCount==3);
    for(int id=0;id<3;++id) {
        const auto& c=world.chunks[id];
        assert(c.layer1.count==1&&c.layer2.count==64&&!c.fineActive);
        assert(world.quads[c.layer1.first].width==32&&world.quads[c.layer1.first].height==32);
        for(int y=0;y<32;y+=4)for(int x=0;x<32;x+=4)
            assert(world.contains(id,{320.0+id*32+x+2,322.0+y}));
    }
    const auto cut=axisAligned(352,324,4,4);
    int removed=0;
    world.visit(cut.bounds(),-1,[&](int id){
        world.remove(id,[&](const OrientedQuad& q){return overlaps(cut,q);},
            [&](const CollisionQuad&,const OrientedQuad&){++removed;});
        return false;
    });
    assert(removed==1&&world.fineChunkCount()==1&&world.chunks[1].fineActive);
    assert(!world.contains(1,{354,326}));
    assert(world.contains(1,{358,326})&&world.contains(0,{350,326}));
    // Repeated cutting cannot remove or emit the same quad twice.
    world.remove(1,[&](const OrientedQuad& q){return overlaps(cut,q);},
        [&](const CollisionQuad&,const OrientedQuad&){++removed;});
    assert(removed==1);
    // Shared transform: a wall translated and rotated as one Object remains
    // continuous, while registrations change and chunk data stays local.
    world.setPose(wall,{640,640},.7853981633974483,diagonal,diagonal);
    auto a=world.transform(0,0,0,32,32),b=world.transform(1,0,0,32,32);
    assert(near(b.center.x-a.center.x,32*diagonal));
    assert(near(b.center.y-a.center.y,32*diagonal));
    int old=0;world.visit({310,310,430,360},-1,[&](int){++old;return false;});
    assert(old==0);
    int seen[3]{};
    world.visit(world.objectBounds(wall),-1,[&](int id){++seen[id];return false;});
    assert(seen[0]==1&&seen[1]==1&&seen[2]==1&&!world.failed);
    const int probe=world.addRectangle({b.center.x,b.center.y},2,-2,-2,4,4);
    world.setPose(probe,{b.center.x,b.center.y},-.7853981633974483,diagonal,-diagonal);
    assert(world.objectOverlapsChunk(probe,1));
    world.setPose(probe,{100,100},0,1,0);
    assert(!world.objectOverlapsChunk(probe,1));

    // Non-destructible geometry needs no fine layer. An irregular silhouette
    // preserves its holes in both prepared layers before material removal.
    world.clear();
    const int irregular=world.addGridObject({64,64},1,32,32,4,true,[](int x,int y){return x<8||y<8?1u:0u;});
    assert(irregular==0);
    auto& chunk=world.chunks[0];
    assert(chunk.layer1.count==2&&chunk.layer2.count==28);
    assert(!world.contains(0,{84,84})&&world.contains(0,{66,84}));
    chunk.fineActive=true;
    assert(!world.contains(0,{84,84})&&world.contains(0,{66,84}));
    const int steel=world.addGridObject({128,64},2,32,32,4,false,[](int,int){return 1u;});
    assert(world.chunks[world.objects[steel].firstChunk].layer2.count==0&&!world.failed);
    std::puts("PASS SAT, Bresenham, angular steps, ObjectChunk registration and two-layer destruction");
}
