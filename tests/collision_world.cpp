#include "../src/collision_world.h"
#include "../src/saw_geometry.h"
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
    // The complete Object is partitioned even if only one chunk collides.
    world.clear();
    const int player=world.addRectangle({100,100},5,34,34,{17,17},{5,5,29,29});
    assert(player==0&&!world.failed);
    const auto& o=world.objects[player];
    assert(o.width==34&&o.height==34&&o.chunkCount==4);
    const double widths[]={32,2,32,2},heights[]={32,32,2,2};
    const double xs[]={0,32,0,32},ys[]={0,0,32,32};
    double area=0;
    for(int i=0;i<4;++i) {
        const auto& c=world.chunks[i];
        assert(c.width==widths[i]&&c.height==heights[i]);
        assert(c.offset.x==xs[i]&&c.offset.y==ys[i]);
        assert(c.layer1.count==(i==0?1:0));
        area+=c.width*c.height;
    }
    assert(area==34*34);
    const auto& q=world.quads[world.chunks[0].layer1.first];
    assert(q.x==5&&q.y==5&&q.width==24&&q.height==24);
    assert(world.objectOverlapsQuad(player,axisAligned(99,99,2,2)));
    assert(!world.objectOverlapsQuad(player,axisAligned(115,115,1,1)));
    world.setPose(player,{200,200},1.5707963267948966,0,1);
    const auto transformed=world.worldQuad(0,q);
    assert(near(transformed.center.x,200)&&near(transformed.center.y,200));
    assert(!world.objectOverlapsQuad(player,axisAligned(215,215,1,1)));
    // A collision rectangle may cross chunk boundaries without enlarging
    // the object or changing the union of collision quads.
    world.clear();
    const int split=world.addRectangle({100,100},5,52,52,{26,26},{16.25,16.25,35.75,35.75});
    double collisionArea=0;
    for(int i=0;i<world.objects[split].chunkCount;++i) {
        const auto shape=world.chunks[i].layer1;
        assert(shape.count==1);
        const auto& part=world.quads[shape.first];
        collisionArea+=part.width*part.height;
    }
    assert(near(collisionArea,19.5*19.5));
    assert(world.objectOverlapsQuad(split,axisAligned(109,99,1,1)));
    assert(!world.objectOverlapsQuad(split,axisAligned(109.75,99,1,1)));
    // Completely empty authored regions still have their geometric chunks.
    world.clear();
    const int sparse=world.addGridObject({0,0},1,64,64,4,true,
        [](int x,int y){return x<32&&y<32?1u:0u;});
    assert(world.objects[sparse].chunkCount==4);
    for(int i=1;i<4;++i) assert(world.chunks[i].layer1.count==0&&world.chunks[i].layer2.count==0);
    assert(!world.objectOverlapsQuad(sparse,axisAligned(40,40,4,4))&&!world.failed);
    // The same authored chainsaw shape as the playable experiment.
    world.clear();
    const int saw=SawGeometry::add(world,{100,100},6);
    const auto& blade=world.objects[saw];
    assert(blade.width==58&&blade.height==24&&blade.chunkCount==2&&!world.failed);
    int quadCount=0;double bladeArea=0,expectedArea=0;
    for(int i=0;i<blade.chunkCount;++i) {
        const auto& chunk=world.chunks[i];
        assert(chunk.layer2.count==0);
        quadCount+=chunk.layer1.count;
        for(int j=chunk.layer1.first;j<chunk.layer1.first+chunk.layer1.count;++j)
            bladeArea+=world.quads[j].width*world.quads[j].height;
    }
    assert(quadCount<58&&quadCount>2);
    for(int y=0;y<SawGeometry::Height;++y)for(int x=0;x<SawGeometry::Width;++x) {
        const double dx=x+.5-48,dy=y+.5-12;
        const bool expected=x<17||(dx<=0?std::abs(dy)<10:dx*dx+dy*dy<=100);
        expectedArea+=expected;
        assert(world.objectOverlapsQuad(saw,axisAligned(111+x+.25,88+y+.25,.5,.5))==expected);
    }
    assert(bladeArea==expectedArea);
    assert(!world.objectOverlapsQuad(saw,axisAligned(168,88,1,1)));
    assert(world.objectOverlapsQuad(saw,axisAligned(168,99,1,1)));
    world.setPose(saw,{300,300},.7853981633974483,diagonal,diagonal);
    for(int y=0;y<24;++y)for(int x=0;x<58;++x) {
        const double lx=11+x+.5,ly=y+.5-12;
        const OrientedQuad probe{{300+diagonal*(lx-ly),300+diagonal*(lx+ly)},diagonal,diagonal,.2,.2};
        assert(world.objectOverlapsQuad(saw,probe)==(SawGeometry::sample(x,y)!=0));
    }
    // Chain path is continuous at both tangent points and follows the nose.
    const auto tooth=[](double d){return SawGeometry::toothCenter(d,[](double a){return std::sin(a);},[](double a){return std::cos(a);});};
    const auto top=tooth(SawGeometry::ToothStraight);
    const auto tip=tooth(SawGeometry::ToothStraight+SawGeometry::ToothArc*.5);
    const auto bottom=tooth(SawGeometry::ToothStraight+SawGeometry::ToothArc);
    assert(near(top.x,48)&&near(top.y,4.5));
    assert(near(tip.x,55.5)&&near(tip.y,12));
    assert(near(bottom.x,48)&&near(bottom.y,19.5));
    for(double d=0;d<=SawGeometry::ToothPathLength;d+=.1) {
        const auto q=tooth(d);
        // Every sampled cell touched by a two-unit decorative tooth is occupied.
        for(int y=int(q.y-1);y<int(std::ceil(q.y+1));++y)
            for(int x=int(q.x-1);x<int(std::ceil(q.x+1));++x)
                assert(x>=0&&x<58&&y>=0&&y<24&&SawGeometry::sample(x,y));
    }
    std::printf("PASS rounded chainsaw geometry: %d merged quads, %.0f occupied unit cells\\n",quadCount,bladeArea);
    std::puts("PASS SAT, Bresenham, angular steps, ObjectChunk registration, explicit extents and two-layer destruction");
}
