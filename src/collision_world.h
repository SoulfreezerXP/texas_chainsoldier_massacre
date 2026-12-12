#pragma once

// CPU collision geometry. Rendering and gameplay responses are independent.
namespace collision {

constexpr int ChunkSize = 32;
constexpr int WorldColumns = 75;
constexpr int WorldRows = 50;
constexpr int MaxObjects = 64;
constexpr int MaxChunks = 512;
constexpr int MaxQuads = 32768;
// A rotated 32-unit square spans at most three cells per axis.
constexpr int LinksPerChunk = 9;

inline double absolute(double x) { return x < 0 ? -x : x; }
inline double minimum(double a, double b) { return a < b ? a : b; }
inline double maximum(double a, double b) { return a > b ? a : b; }
inline int ceiling(double x) { const int i = int(x); return i < x ? i + 1 : i; }
inline int cellIndex(double x) {
    const double v = x / ChunkSize;
    const int i = int(v);
    return i > v ? i - 1 : i;
}

struct WorldCoordinates { double x, y; };
struct Bounds { double left, top, right, bottom; };
struct CollisionQuad {
    double x, y, width, height; // ObjectChunk-local coordinates.
    unsigned color;
    bool alive;
};
struct CollisionShape { int first, count; };
struct Object {
    WorldCoordinates position;
    double rotation, cosine, sine;
    int firstChunk, chunkCount, tag;
    double rotationRadius;
};
struct CellRange { int left, top, right, bottom; };
struct ObjectChunk {
    int objectId;
    WorldCoordinates offset;
    double width, height;
    CollisionShape layer1, layer2;
    bool fineActive;
    CellRange registered;
    unsigned visitStamp;
};
struct WorldCell { int firstLink; };
struct CellLink { int next, previous, cell; };

struct OrientedQuad {
    WorldCoordinates center;
    double cosine, sine, halfWidth, halfHeight;
    Bounds bounds() const {
        const double x = absolute(cosine) * halfWidth + absolute(sine) * halfHeight;
        const double y = absolute(sine) * halfWidth + absolute(cosine) * halfHeight;
        return {center.x-x, center.y-y, center.x+x, center.y+y};
    }
    bool contains(WorldCoordinates p) const {
        const double dx = p.x-center.x, dy = p.y-center.y;
        const double x = dx*cosine + dy*sine, y = -dx*sine + dy*cosine;
        return x >= -halfWidth && x < halfWidth && y >= -halfHeight && y < halfHeight;
    }
};

inline bool intersects(Bounds a, Bounds b) {
    return a.left < b.right && a.right > b.left && a.top < b.bottom && a.bottom > b.top;
}
inline double projectedRadius(const OrientedQuad& q, double x, double y) {
    return q.halfWidth*absolute(x*q.cosine+y*q.sine)
         + q.halfHeight*absolute(-x*q.sine+y*q.cosine);
}
inline bool separates(const OrientedQuad& a, const OrientedQuad& b, double x, double y) {
    const double dx=b.center.x-a.center.x, dy=b.center.y-a.center.y;
    return absolute(dx*x+dy*y) >= projectedRadius(a,x,y)+projectedRadius(b,x,y);
}
// Touching edges alone are not overlap. Both rectangles may rotate.
inline bool overlaps(const OrientedQuad& a, const OrientedQuad& b) {
    if (!intersects(a.bounds(),b.bounds())) return false;
    if (a.sine == 0 && b.sine == 0) return true;
    return !separates(a,b,a.cosine,a.sine)
        && !separates(a,b,-a.sine,a.cosine)
        && !separates(a,b,b.cosine,b.sine)
        && !separates(a,b,-b.sine,b.cosine);
}
inline OrientedQuad axisAligned(double x,double y,double w,double h) {
    return {{x+w*.5,y+h*.5},1,0,w*.5,h*.5};
}

// Discrete Bresenham test positions with exact fractional start/end.
// Each axis is scaled back to its original continuous displacement.
class BresenhamPath {
    WorldCoordinates start, delta;
    int dx,dy,x=0,y=0,error;
public:
    BresenhamPath(WorldCoordinates a, WorldCoordinates b)
        : start(a),delta{b.x-a.x,b.y-a.y},
          dx(ceiling(absolute(delta.x))),dy(ceiling(absolute(delta.y))),error(dx-dy) {}
    bool next(WorldCoordinates& p) {
        if(x==dx && y==dy) return false;
        const int e=2*error;
        if(e > -dy && x<dx) { error-=dy; ++x; }
        if(e < dx && y<dy) { error+=dx; ++y; }
        p={start.x+(dx?delta.x*x/dx:0),start.y+(dy?delta.y*y/dy:0)};
        return true;
    }
};

inline int rotationSteps(double angleDelta,double radius,double maxPointTravel) {
    const int steps=ceiling(absolute(angleDelta)*radius/maxPointTravel);
    return steps>0?steps:1;
}

class CollisionWorld {
    WorldCell cells[WorldRows][WorldColumns];
    CellLink links[MaxChunks*LinksPerChunk];
    unsigned stamp;
    int quadCount;
    static CellRange range(Bounds b) {
        return {int(maximum(0,cellIndex(b.left))),int(maximum(0,cellIndex(b.top))),
                int(minimum(WorldColumns-1,cellIndex(b.right))),
                int(minimum(WorldRows-1,cellIndex(b.bottom)))};
    }
    static bool equal(CellRange a,CellRange b) {
        return a.left==b.left && a.top==b.top && a.right==b.right && a.bottom==b.bottom;
    }
    void unlink(int index) {
        auto& link=links[index];
        if(link.cell<0) return;
        if(link.previous>=0) links[link.previous].next=link.next;
        else cells[link.cell/WorldColumns][link.cell%WorldColumns].firstLink=link.next;
        if(link.next>=0) links[link.next].previous=link.previous;
        link.cell=-1;
    }
    void registerChunk(int id) {
        auto& chunk=chunks[id];
        const CellRange next=range(chunkBounds(id));
        if(equal(next,chunk.registered)) return;
        for(int i=0;i<LinksPerChunk;++i) unlink(id*LinksPerChunk+i);
        chunk.registered=next;
        int slot=0;
        for(int y=next.top;y<=next.bottom;++y) for(int x=next.left;x<=next.right;++x) {
            if(slot>=LinksPerChunk) { failed=true; return; }
            const int index=id*LinksPerChunk+slot++;
            auto& cell=cells[y][x];
            links[index]={cell.firstLink,-1,y*WorldColumns+x};
            if(cell.firstLink>=0) links[cell.firstLink].previous=index;
            cell.firstLink=index;
        }
    }
    int beginObject(WorldCoordinates position,int tag) {
        if(objectCount>=MaxObjects) { failed=true; return -1; }
        const int id=objectCount++;
        objects[id]={position,0,1,0,chunkCount,0,tag,0};
        return id;
    }
    int beginChunk(int objectId,double x,double y,double w,double h) {
        if(chunkCount>=MaxChunks) { failed=true; return -1; }
        const int id=chunkCount++;
        chunks[id]={objectId,{x,y},w,h,{0,0},{0,0},false,{0,0,-1,-1},0};
        ++objects[objectId].chunkCount;
        const double farX=maximum(absolute(x),absolute(x+w)),farY=maximum(absolute(y),absolute(y+h));
        objects[objectId].rotationRadius=maximum(objects[objectId].rotationRadius,__builtin_sqrt(farX*farX+farY*farY));
        return id;
    }
    void append(CollisionShape& shape,double x,double y,double w,double h,unsigned color) {
        if(quadCount>=MaxQuads) { failed=true; return; }
        if(!shape.count) shape.first=quadCount;
        quads[quadCount++]={x,y,w,h,color,true};
        ++shape.count;
    }
public:
    Object objects[MaxObjects];
    ObjectChunk chunks[MaxChunks];
    CollisionQuad quads[MaxQuads];
    int objectCount,chunkCount;
    bool failed;

    void clear() {
        objectCount=chunkCount=quadCount=0;stamp=0;failed=false;
        for(int y=0;y<WorldRows;++y) for(int x=0;x<WorldColumns;++x) cells[y][x].firstLink=-1;
        for(auto& link:links) link.cell=-1;
    }
    OrientedQuad transform(int id,double x,double y,double w,double h) const {
        const auto& c=chunks[id];const auto& o=objects[c.objectId];
        x+=c.offset.x+w*.5;y+=c.offset.y+h*.5;
        return {{o.position.x+o.cosine*x-o.sine*y,o.position.y+o.sine*x+o.cosine*y},
                o.cosine,o.sine,w*.5,h*.5};
    }
    OrientedQuad worldQuad(int id,const CollisionQuad& q) const {
        return transform(id,q.x,q.y,q.width,q.height);
    }
    Bounds chunkBounds(int id) const {
        const auto& c=chunks[id];
        return transform(id,0,0,c.width,c.height).bounds();
    }
    CollisionShape activeShape(int id) const {
        const auto& c=chunks[id];
        return c.fineActive?c.layer2:c.layer1;
    }
    void setPose(int id,WorldCoordinates position,double angle,double c,double s) {
        auto& o=objects[id];
        o.position=position;o.rotation=angle;o.cosine=c;o.sine=s;
        for(int i=o.firstChunk;i<o.firstChunk+o.chunkCount;++i) registerChunk(i);
    }
    // Rectangular non-destructible geometry (including moving collision tools).
    int addRectangle(WorldCoordinates position,int tag,double x,double y,double width,double height) {
        const int id=beginObject(position,tag);
        if(id<0) return id;
        for(double top=0;top<height;top+=ChunkSize) for(double left=0;left<width;left+=ChunkSize) {
            const double w=minimum(ChunkSize,width-left),h=minimum(ChunkSize,height-top);
            const int chunk=beginChunk(id,x+left,y+top,w,h);
            if(chunk<0) return id;
            append(chunks[chunk].layer1,0,0,w,h,0);
            registerChunk(chunk);
        }
        return id;
    }
    // Build both compatible layers once. The temporary authoring grid is not
    // retained as collision state. Greedy rectangles cover all occupied units.
    // sample(x,y) returns a nonzero color for occupied units, zero for holes.
    template<class Sample>
    int addGridObject(WorldCoordinates position,int tag,int width,int height,int unit,bool destructible,Sample sample) {
        if(unit<=0||ChunkSize%unit||width<=0||height<=0||width%unit||height%unit) { failed=true;return -1; }
        const int id=beginObject(position,tag);
        if(id<0) return id;
        for(int top=0;top<height;top+=ChunkSize) for(int left=0;left<width;left+=ChunkSize) {
            const int w=int(minimum(ChunkSize,width-left)),h=int(minimum(ChunkSize,height-top));
            const int columns=w/unit,rows=h/unit;
            unsigned occupied[ChunkSize][ChunkSize]{};
            bool any=false;
            for(int y=0;y<rows;++y) for(int x=0;x<columns;++x) {
                occupied[y][x]=sample(left+x*unit,top+y*unit);any|=occupied[y][x]!=0;
            }
            if(!any) continue;
            const int chunk=beginChunk(id,left,top,w,h);
            if(chunk<0) return id;
            auto& data=chunks[chunk];
            if(destructible) for(int y=0;y<rows;++y) for(int x=0;x<columns;++x)
                if(occupied[y][x]) append(data.layer2,x*unit,y*unit,unit,unit,occupied[y][x]);
            for(int y=0;y<rows;++y) for(int x=0;x<columns;++x) {
                if(!occupied[y][x]) continue;
                int rw=1,rh=1;
                while(x+rw<columns && occupied[y][x+rw]) ++rw;
                while(y+rh<rows) {
                    bool full=true;
                    for(int i=0;i<rw;++i) if(!occupied[y+rh][x+i]) { full=false;break; }
                    if(!full) break;
                    ++rh;
                }
                append(data.layer1,x*unit,y*unit,rw*unit,rh*unit,occupied[y][x]);
                for(int j=0;j<rh;++j) for(int i=0;i<rw;++i) occupied[y+j][x+i]=0;
            }
            registerChunk(chunk);
        }
        return id;
    }
    // Return true when the visitor requests early exit. A chunk is visited
    // once even when it overlaps several WorldCells.
    template<class Visitor>
    bool visit(Bounds bounds,int ignoreObject,Visitor visitor) {
        if(++stamp==0) { for(int i=0;i<chunkCount;++i) chunks[i].visitStamp=0;stamp=1; }
        const auto r=range(bounds);
        for(int y=r.top;y<=r.bottom;++y) for(int x=r.left;x<=r.right;++x)
            for(int link=cells[y][x].firstLink;link>=0;link=links[link].next) {
                const int id=link/LinksPerChunk;
                auto& chunk=chunks[id];
                if(chunk.objectId==ignoreObject || chunk.visitStamp==stamp) continue;
                chunk.visitStamp=stamp;
                if(visitor(id)) return true;
            }
        return false;
    }
    bool shapeOverlaps(int chunk,const OrientedQuad& target) const {
        if(!intersects(chunkBounds(chunk),target.bounds())) return false;
        const auto shape=activeShape(chunk);
        for(int i=shape.first;i<shape.first+shape.count;++i)
            if(quads[i].alive&&overlaps(worldQuad(chunk,quads[i]),target)) return true;
        return false;
    }
    bool objectOverlapsQuad(int object,const OrientedQuad& target) const {
        const auto& o=objects[object];
        for(int c=o.firstChunk;c<o.firstChunk+o.chunkCount;++c) if(shapeOverlaps(c,target)) return true;
        return false;
    }
    bool objectOverlapsChunk(int object,int chunk) const {
        const auto shape=activeShape(chunk);
        for(int i=shape.first;i<shape.first+shape.count;++i)
            if(quads[i].alive&&objectOverlapsQuad(object,worldQuad(chunk,quads[i]))) return true;
        return false;
    }
    Bounds objectBounds(int id) const {
        const auto& o=objects[id];
        if(!o.chunkCount) return {o.position.x,o.position.y,o.position.x,o.position.y};
        Bounds b=chunkBounds(o.firstChunk);
        for(int c=o.firstChunk+1;c<o.firstChunk+o.chunkCount;++c) {
            const auto v=chunkBounds(c);
            b={minimum(b.left,v.left),minimum(b.top,v.top),maximum(b.right,v.right),maximum(b.bottom,v.bottom)};
        }
        return b;
    }
    bool contains(int chunk,WorldCoordinates p) const {
        const auto shape=activeShape(chunk);
        for(int i=shape.first;i<shape.first+shape.count;++i)
            if(quads[i].alive&&worldQuad(chunk,quads[i]).contains(p)) return true;
        return false;
    }
    int fineChunkCount() const {
        int n=0;for(int i=0;i<chunkCount;++i) if(chunks[i].fineActive) ++n;
        return n;
    }
    // Test the intact shape first, then the prepared fine geometry. Only
    // actual removal activates the fine layer; the callback is gameplay-owned.
    template<class Overlap,class Removed>
    void remove(int chunk,Overlap hit,Removed removed) {
        auto& c=chunks[chunk];
        if(!c.layer2.count) return;
        const auto active=activeShape(chunk);
        bool contact=false;
        for(int i=active.first;i<active.first+active.count;++i)
            if(quads[i].alive&&hit(worldQuad(chunk,quads[i]))) {contact=true;break;}
        if(!contact) return;
        for(int i=c.layer2.first;i<c.layer2.first+c.layer2.count;++i) {
            auto& q=quads[i];if(!q.alive) continue;
            const auto transformed=worldQuad(chunk,q);
            if(!hit(transformed)) continue;
            c.fineActive=true;q.alive=false;
            removed(q,transformed);
        }
    }
};

} // namespace collision
