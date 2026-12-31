#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <stdlib.h>

PSP_MODULE_INFO("IslandTreasure", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define W 64
#define H 40
#define T 16
#define RGB(r,g,b) (0xFF000000u|((b)<<16)|((g)<<8)|(r))
enum { WATER, SAND, GRASS, TREE, BUSH, ROCK, SPOT };

static unsigned char map[H][W];
static unsigned int *draw;
static int buf, running = 1;
static int px, py, fx, fy, hp, food, wood, stone, berry, shovel, boat, won, ticks;
static int ex, ey, ehp;

static int exit_cb(int a, int b, void *c) { running = 0; return 0; }
static int cb_thread(SceSize s, void *p) {
    sceKernelRegisterExitCallback(sceKernelCreateCallback("exit", exit_cb, NULL));
    sceKernelSleepThreadCB();
    return 0;
}

static void rect(int x, int y, int w, int h, unsigned c) {
    for (int j = y < 0 ? 0 : y; j < y + h && j < 272; j++)
        for (int i = x < 0 ? 0 : x; i < x + w && i < 480; i++)
            draw[j * 512 + i] = c;
}

/* цифри 3x5 */
static void num(int x, int y, int n) {
    static const unsigned short d[10] = {075557,022222,071747,071717,055711,074717,074757,071111,075757,075717};
    char s[8]; int len = 0;
    do { s[len++] = n % 10; n /= 10; } while (n && len < 8);
    while (len--) {
        for (int i = 0; i < 15; i++)
            if (d[(int)s[len]] & (1 << (14 - i)))
                rect(x + (i % 3) * 2, y + (i / 3) * 2, 2, 2, RGB(40,20,10));
        x += 8;
    }
}

static void island(int cx, int cy, int r) {
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            int d = (x-cx)*(x-cx) + (y-cy)*(y-cy);
            if (d > r*r) continue;
            if (d > (r-2)*(r-2)) { if (map[y][x] == WATER) map[y][x] = SAND; continue; }
            int k = rand() % 20;
            map[y][x] = k < 3 ? TREE : k == 3 ? BUSH : k == 4 ? ROCK : GRASS;
        }
}

static void reset(void) {
    srand(7);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) map[y][x] = WATER;
    island(16, 20, 12);
    island(48, 18, 10);
    px = 16; py = 20; map[py][px] = GRASS; map[py][px+1] = GRASS;
    map[18][49] = SPOT;
    fx = 1; fy = 0; hp = 6; food = 100; ex = 21; ey = 16; ehp = 3;
    wood = stone = berry = shovel = boat = won = ticks = 0;
}

static int walkable(int x, int y) {
    if (x < 0 || y < 0 || x >= W || y >= H) return 0;
    int t = map[y][x];
    if (t == WATER) return boat;
    return t == SAND || t == GRASS || t == SPOT;
}

static void action(void) {
    int x = px + fx, y = py + fy;
    if (ehp > 0 && x == ex && y == ey) { ehp--; return; }
    if (x < 0 || y < 0 || x >= W || y >= H) return;
    if (map[y][x] == TREE) { wood += 2; map[y][x] = GRASS; }
    else if (map[y][x] == ROCK) { stone++; map[y][x] = GRASS; }
    else if (map[y][x] == BUSH) { berry += 2; map[y][x] = GRASS; }
}

static void craft(void) {
    if (!shovel && wood >= 4 && stone >= 2) { wood -= 4; stone -= 2; shovel = 1; }
    else if (!boat && wood >= 10) { wood -= 10; boat = 1; }
}

static void tile(int t, int x, int y) {
    unsigned base = t == WATER ? RGB(30,170,240) : t == SAND ? RGB(250,220,130) : RGB(50,160,40);
    rect(x, y, T, T, base);
    if (t == WATER) rect(x+3, y+6, 6, 1, RGB(160,230,255));
    if (t == TREE) { rect(x+6,y+9,4,7,RGB(100,60,30)); rect(x+2,y,12,11,RGB(20,100,30)); }
    if (t == BUSH) { rect(x+2,y+5,12,9,RGB(30,110,30)); rect(x+4,y+7,3,3,RGB(220,30,70)); rect(x+9,y+9,3,3,RGB(220,30,70)); }
    if (t == ROCK) rect(x+2,y+6,12,8,RGB(130,130,120));
    if (t == SPOT) for (int i = 3; i < 13; i++) { rect(x+i,y+i,2,2,RGB(200,20,20)); rect(x+15-i,y+i,2,2,RGB(200,20,20)); }
}

static void render(void) {
    draw = (unsigned int *)(0x44000000 + buf * 512 * 272 * 4);
    if (won) {
        rect(0,0,480,272,RGB(40,30,60));
        rect(180,110,120,80,RGB(140,80,30));
        rect(180,135,120,8,RGB(250,200,40));
        rect(230,135,20,24,RGB(250,200,40));
    } else {
        int cx = px*T - 232, cy = py*T - 128;
        cx = cx < 0 ? 0 : cx > W*T-480 ? W*T-480 : cx;
        cy = cy < 0 ? 0 : cy > H*T-272 ? H*T-272 : cy;
        for (int y = cy/T; y <= (cy+271)/T && y < H; y++)
            for (int x = cx/T; x <= (cx+479)/T && x < W; x++)
                tile(map[y][x], x*T-cx, y*T-cy);
        int sx = px*T-cx, sy = py*T-cy;
        if (map[py][px] == WATER) rect(sx-3,sy+10,22,6,RGB(120,70,30));
        rect(sx+4,sy+7,8,7,RGB(240,240,220));
        rect(sx+4,sy,8,7,RGB(240,190,150));
        rect(sx+3,sy-2,10,4,RGB(30,90,40));
        rect(sx+6+fx*5,sy+6+fy*5,3,3,RGB(0,0,0));
        if (ehp > 0) rect(ex*T-cx+2,ey*T-cy+6,12,9,RGB(90,220,120));
        rect(0,0,480,22,RGB(240,205,150));
        for (int i = 0; i < 6; i++) rect(6+i*14,6,10,10, i < hp ? RGB(220,20,30) : RGB(150,130,110));
        rect(96,8,100,6,RGB(150,130,110)); rect(96,8,food,6,RGB(240,130,20));
        rect(206,6,10,10,RGB(100,60,30));  num(220,6,wood);
        rect(256,6,10,10,RGB(130,130,120)); num(270,6,stone);
        rect(306,6,10,10,RGB(220,30,70));  num(320,6,berry);
        if (shovel) rect(356,6,10,10,RGB(80,80,90));
        if (boat) rect(372,9,16,6,RGB(120,70,30));
        int m = (ticks / 6 + 360) % 1440; /* 1 хв гри за 0.1 с */
        num(420,6,m/60); rect(437,9,2,2,RGB(0,0,0)); rect(437,13,2,2,RGB(0,0,0));
        num(442,6,m%60/10); num(450,6,m%10);
    }
    sceDisplaySetFrameBuf(draw, 512, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
    buf ^= 1;
}

int main(void) {
    int th = sceKernelCreateThread("cb", cb_thread, 0x11, 0xFA0, 0, 0);
    if (th >= 0) sceKernelStartThread(th, 0, 0);
    sceDisplaySetMode(0, 480, 272);
    SceCtrlData pad; unsigned old = 0; int wait = 0;
    reset();
    while (running) {
        sceCtrlReadBufferPositive(&pad, 1);
        unsigned hit = pad.Buttons & ~old; old = pad.Buttons;
        if (hit & PSP_CTRL_START) reset();
        if (!won) {
            int dx = 0, dy = 0;
            if (pad.Buttons & PSP_CTRL_LEFT) dx = -1;
            else if (pad.Buttons & PSP_CTRL_RIGHT) dx = 1;
            else if (pad.Buttons & PSP_CTRL_UP) dy = -1;
            else if (pad.Buttons & PSP_CTRL_DOWN) dy = 1;
            if (wait) wait--;
            if ((dx || dy) && !wait) {
                fx = dx; fy = dy; wait = 8;
                if (walkable(px+dx, py+dy) && !(ehp > 0 && px+dx == ex && py+dy == ey)) { px += dx; py += dy; }
            }
            if (hit & PSP_CTRL_CROSS) action();
            if (hit & PSP_CTRL_SQUARE) craft();
            if ((hit & PSP_CTRL_TRIANGLE) && berry) { berry--; food = food > 80 ? 100 : food+20; if (hp < 6) hp++; }
            if ((hit & PSP_CTRL_CIRCLE) && shovel && map[py][px] == SPOT) won = 1;
            ticks++;
            if (ticks % 90 == 0) { if (food) food -= 2; else hp--; }
            if (ehp > 0 && ticks % 40 == 0 && abs(px-ex) + abs(py-ey) < 7) {
                int nx = ex + (px > ex) - (px < ex), ny = ey;
                if (nx == ex) ny += (py > ey) - (py < ey);
                if (nx == px && ny == py) hp--;
                else if (map[ny][nx] == GRASS || map[ny][nx] == SAND) { ex = nx; ey = ny; }
            }
            if (hp <= 0) reset();
        }
        render();
        sceDisplayWaitVblankStart();
    }
    sceKernelExitGame();
    return 0;
}
