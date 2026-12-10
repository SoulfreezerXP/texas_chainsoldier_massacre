// Prototype 1: side-scrolling movement and destructible robot.
// All simulation coordinates are world units, independent of display resolution.
using U = unsigned;
extern "C" float sine(float);
extern "C" float cosine(float);

constexpr int W = 480, H = 280, S = 5, OX = 790, OY = 82, Max = 14000;
constexpr float WorldWidth = 1600, Floor = 232, WalkSpeed = 170;
constexpr float SawNear = 18, SawFar = 94;
struct Pixel { float x, y; U color; bool alive; };
struct Part { float x, y, vx, vy, life, s; U color; bool oil; };
struct Stain { float x, y, s; U color; };
struct Instance { float x, y, w, h, r, g, b, a, texture; };
static Pixel pixels[660];
static Part parts[Max];
static Stain stains[Max];
static Instance instances[Max * 2];
static unsigned char sprite[22 * 30 * 4];
static int n, np, ns, ni, removed, botRow, result, direction, facing;
static bool held, bot;
static float playerX, camera, aimY, clockTime, load, walkTime;
static U rng;

static float min(float a, float b) { return a < b ? a : b; }
static float max(float a, float b) { return a > b ? a : b; }
static float clamp(float a, float lo, float hi) { return min(max(a, lo), hi); }
static float rnd() {
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    return float(rng >> 8) / 16777216.f;
}
static float roundValue(float x) { return float(int(x + (x < 0 ? -.5f : .5f))); }
static void rect(float x, float y, float w, float h, U c, float a = 1, float texture = 0) {
    x -= camera;
    if (ni >= Max * 2 || x + w < 0 || x > W || y + h < 0 || y > H) return;
    instances[ni++] = {x, y, w, h, float(c >> 16 & 255) / 255,
                       float(c >> 8 & 255) / 255, float(c & 255) / 255, a, texture};
}

extern "C" {
void reset() {
    n = np = ns = removed = botRow = result = direction = 0;
    held = bot = false;
    facing = 1;
    playerX = 100;
    camera = 0;
    aimY = 151;
    clockTime = load = walkTime = 0;
    rng = 872341u;
for(int i=0;i<22*30*4;i++)sprite[i]=0;
for(int y=0;y<30;y++)for(int x=0;x<22;x++){
bool head=y>=1&&y<=7&&x>=6&&x<=15,neck=y==8&&x>=9&&x<=12,body=y>=9&&y<=20&&x>=5&&x<=16,arms=y>=10&&y<=21&&((x>=1&&x<=3)||(x>=18&&x<=20)),shoulder=y>=9&&y<=12&&x>=3&&x<=18,legs=y>=21&&y<=28&&((x>=5&&x<=9)||(x>=12&&x<=16)),feet=y==29&&((x>=4&&x<=9)||(x>=12&&x<=17));
if(!(head||neck||body||arms||shoulder||legs||feet))continue;
U c=(x+y)%5==0?0x687c8c:0xa9b8c2;if(x==5||x==16||y==9||y==20)c=0x546776;if(head&&y>=3&&y<=4&&((x>=7&&x<=8)||(x>=13&&x<=14)))c=0x7cddff;if(body&&y>=12&&y<=16&&x>=9&&x<=12)c=0x2d87bf;
pixels[n++]={float(OX+x*S),float(OY+y*S),c,true};int k=(y*22+x)*4;sprite[k]=c>>16;sprite[k+1]=c>>8;sprite[k+2]=c;sprite[k+3]=255;
}}
void move(int d) { if (!bot) direction = d < 0 ? -1 : d > 0 ? 1 : 0; }
void aim(float y) { if (!bot) aimY = clamp(y, OY + 4, Floor - 4); }
void press(int p) { if (!bot) held = p != 0; }
void start_bot() { reset(); bot = true; }
int active() { return held || bot; }
int running_bot() { return bot; }
int count() { return n; }
int cut_count() { return removed; }
int bot_result() { return result; }
float motor_load() { return load; }
float time_value() { return clockTime; }
int particle_count() { return np; }
float player_x() { return playerX; }
float camera_x() { return camera; }
float saw_y() { return aimY; }
int facing_direction() { return facing; }
const void* sprite_data() { return sprite; }
const void* instance_data() { return instances; }

void step(float dt) {
    dt = clamp(dt, 0, .035f);
    clockTime += dt;
    // The bot drives the same movement and saw controls as a player.
    // It sweeps alternate directions across the robot at successive heights.
    if (bot) {
        const float left = OX - SawFar - 8;
        const float right = OX + 22 * S + SawFar + 8;
        const float destination = botRow % 2 == 0 ? right : left;
        aimY = min(OY + 4 + botRow * 12, Floor - 4);
        direction = botRow % 2 == 0 ? 1 : -1;
        if ((direction > 0 && playerX >= destination) ||
            (direction < 0 && playerX <= destination)) {
            ++botRow;
            if (botRow >= 13) {
                bot = false;
                direction = 0;
                int dead = 0;
                for (int i = 0; i < n; ++i) if (!pixels[i].alive) ++dead;
                result = removed == n && dead == removed ? 1 : -1;
            } else {
                direction = -direction;
                aimY = min(OY + 4 + botRow * 12, Floor - 4);
            }
        }
    }
    if (direction) {
        facing = direction;
        playerX = clamp(playerX + direction * WalkSpeed * dt, 28, WorldWidth - 28);
        walkTime += dt;
    }
    camera = clamp(playerX - W * .38f, 0, WorldWidth - W);
    const float bladeStart = playerX + facing * SawNear;
    const float bladeEnd = playerX + facing * SawFar;
    const float cutLeft = min(bladeStart, bladeEnd);
    const float cutRight = max(bladeStart, bladeEnd);
    if (active()) for (int i = 0; i < n; ++i) {
        auto& p = pixels[i];
        if (!p.alive || p.x + S <= cutLeft || p.x >= cutRight ||
            p.y + S <= aimY - 7 || p.y >= aimY + 7) continue;
        p.alive = false;
        ++removed;
        load = 1;
        if (np < Max) parts[np++] = {p.x, p.y, facing * (50 + rnd() * 110),
            (rnd() - .5f) * 140 - 25, 1.5f, S, p.color, false};
        constexpr U colors[] = {0x641d17, 0x9e2f20, 0xd24928, 0xee7250};
        for (int j = 0; j < 18 && np < Max; ++j) {
            const float angle = -3.14159265f * .52f + (rnd() - .5f) * 2.5f;
            const float speed = 65 + rnd() * 240;
            parts[np++] = {p.x + 2, p.y + 2, facing * (cosine(angle) * speed + 65),
                sine(angle) * speed, 1.6f + rnd() * 1.1f, float(1 + int(rnd() * 4)),
                colors[j % 4], true};
        }
    }
    load = max(0, load - dt * 4);
    int next = 0;
    for (int i = 0; i < np; ++i) {
        auto p = parts[i];
        p.x += p.vx * dt; p.y += p.vy * dt; p.vy += 210 * dt; p.life -= dt;
        if (p.y >= Floor && p.life > 0) {
            if (p.oil) {
                if (ns < Max) stains[ns++] = {clamp(p.x, 0, WorldWidth - 3),
                    Floor + rnd() * 5, p.s * 2 + rnd() * 5, p.color};
                p.life = 0;
            } else {
                p.y = Floor; p.vy = 0; p.vx *= .94f;
            }
        }
        if (p.life > 0) parts[next++] = p;
    }
    np = next;
}
int render() {
    ni = 0;
    // Placeholder test area, not final scenery.
    rect(0, Floor, WorldWidth, H - Floor, 0x26323b);
    rect(0, Floor, WorldWidth, 3, 0x82919b);
    for (int x = 0; x < WorldWidth; x += 80) {
        rect(x, 0, 1, Floor, 0x293744);
        rect(x, Floor + 3, 2, H - Floor - 3, 0x18212b);
        rect(x + 4, Floor + 14, 28, 2, 0x354552);
    }
    for (int y = 40; y < Floor; y += 40) rect(0, y, WorldWidth, 1, 0x24313d);
    for (int i = 0; i < ns; ++i) {
        const auto p = stains[i];
        rect(roundValue(p.x), roundValue(p.y), p.s, 2, p.color);
    }
    if (!removed) rect(OX, OY, 22 * S, 30 * S, 0xffffff, 1, 1);
    else for (int i = 0; i < n; ++i) {
        const auto p = pixels[i];
        if (p.alive) rect(p.x, p.y, S, S, p.color);
    }
    // Simple placeholder player, with a two-leg walking animation.
    const float x = roundValue(playerX);
    const float stride = direction ? roundValue(sine(walkTime * 15) * 9) : 0;
    rect(x - 15, Floor - 39, 12, 36, 0x64747c);
    rect(x + 3 + stride, Floor - 39, 12, 36, 0x8e9ba0);
    rect(x - 17 - stride, Floor - 7, 17, 7, 0x303b42);
    rect(x + 2 + stride, Floor - 7, 18, 7, 0x303b42);
    rect(x - 21, Floor - 94, 42, 57, 0x52636c);
    rect(x - 16, Floor - 89, 32, 30, 0xa2adb0);
    rect(x - 16, Floor - 122, 32, 30, 0x7d8c93);
    rect(x - 12, Floor - 117, 24, 10, 0xc3cdd0);
    rect(x + (facing > 0 ? 2 : -12), Floor - 110, 10, 5, 0x27343e);
    const float sawY = roundValue(aimY);
    const float motorX = x + facing * SawNear;
    rect(min(x, motorX) - 5, min(Floor - 81, sawY), 10,
         max(10, (Floor - 81 > sawY ? Floor - 81 - sawY : sawY - Floor + 81)), 0x70818a);
    rect(motorX - 12, sawY - 12, 24, 24, 0xe2a04b);
    rect(motorX - 8, sawY - 8, 16, 5, 0x855b2f);
    const float bladeX = min(motorX, x + facing * SawFar);
    rect(bladeX, sawY - 7, SawFar - SawNear, 14, 0x6b7b87);
    rect(bladeX + 3, sawY - 4, SawFar - SawNear - 6, 8, 0xb8c6ce);
    for (int i = 0; i < 10; ++i) {
        const float tooth = bladeX + 2 + (i * 7 + (active() ? int(clockTime * 65) % 7 : 0)) % 71;
        rect(tooth, sawY - 9, 3, 3, 0x27313b);
        rect(tooth, sawY + 6, 3, 3, 0x27313b);
    }
    for (int i = 0; i < np; ++i) {
        const auto p = parts[i];
        rect(roundValue(p.x), roundValue(p.y), p.s, p.s, p.color, min(1, p.life * 2));
    }
    return ni;
}
}
