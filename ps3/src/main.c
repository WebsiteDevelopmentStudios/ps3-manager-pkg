#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <malloc.h>
#include <sysutil/sysutil.h>
#include <sysutil/video.h>
#include <io/pad.h>
#include <io/kb.h>
#include <rsx/rsx.h>
#include "core/app_state.h"
#include "core/app_catalog.h"
#include <pngdec/pngdec.h>

#define RSX_HOST_SIZE (8 * 1024 * 1024)
#define RSX_CMD_SIZE  (64 * 1024)
#define FRAME_COUNT 2

static volatile int running = 1;
static gcmContextData *rsx_context;
static u32 *framebuffer[FRAME_COUNT];
static u32 screen_width = 1280;
static u32 screen_height = 720;
static u32 screen_pitch = 1280 * 4;
static int front_buffer = 0;
static int settings_selection = 0;
static int show_status_panel = 1;
static int frame_delay_us = 16000;
static toolkit_app_catalog_t app_catalog;
static int app_selection = 0;
static int app_page = 0;
static int keyboard_available = 0;
static int keyboard_has_key(const KbData *data, u16 key)
{
    int i;
    if (!data) return 0;
    for (i = 0; i < data->nb_keycode && i < MAX_KEYCODES; ++i)
        if (data->keycode[i] == key) return 1;
    return 0;
}

static void toolkit_exit_callback(u64 status, u64 param, void *userdata)
{
    (void)status; (void)param; (void)userdata;
    running = 0;
}

static u32 rgb(u8 r, u8 g, u8 b)
{
    return ((u32)r << 16) | ((u32)g << 8) | (u32)b;
}

static void fill_rect(u32 *fb, int x, int y, int w, int h, u32 color)
{
    int yy, xx;
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > (int)screen_width) w = (int)screen_width - x;
    if (y + h > (int)screen_height) h = (int)screen_height - y;
    if (w <= 0 || h <= 0) return;
    for (yy = y; yy < y + h; ++yy)
        for (xx = x; xx < x + w; ++xx)
            fb[yy * screen_width + xx] = color;
}


static u32 blend(u32 dst, u32 src, unsigned int a)
{
    unsigned int dr=(dst>>16)&255, dg=(dst>>8)&255, db=dst&255;
    unsigned int sr=(src>>16)&255, sg=(src>>8)&255, sb=src&255;
    return rgb((u8)((dr*(255-a)+sr*a)/255),
               (u8)((dg*(255-a)+sg*a)/255),
               (u8)((db*(255-a)+sb*a)/255));
}

static void rounded_rect(u32 *fb, int x, int y, int w, int h, int radius, u32 color)
{
    int px, py;
    if (radius < 1) { fill_rect(fb,x,y,w,h,color); return; }
    for (py=0; py<h; ++py) for (px=0; px<w; ++px) {
        int cx=px<radius?radius:(px>=w-radius?w-radius-1:px);
        int cy=py<radius?radius:(py>=h-radius?h-radius-1:py);
        int dx=px-cx, dy=py-cy;
        int d2=dx*dx+dy*dy, r2=radius*radius;
        if (d2<=r2) {
            int coverage=255;
            int edge=r2-d2;
            if (edge<radius*2) coverage=(edge*255)/(radius*2);
            if (coverage>0 && x+px>=0 && y+py>=0 &&
                x+px<(int)screen_width && y+py<(int)screen_height) {
                u32 *p=&fb[(y+py)*screen_width+x+px];
                *p=blend(*p,color,(unsigned int)coverage);
            }
        }
    }
}

static void draw_soft_backdrop(u32 *fb)
{
    int x,y;
    const int blobs[3][3]={{250,180,220},{1030,520,280},{760,90,180}};
    for(y=0;y<(int)screen_height;y++) for(x=0;x<(int)screen_width;x++) {
        float light=0.0f;
        int i;
        for(i=0;i<3;i++) {
            float dx=(float)(x-blobs[i][0]), dy=(float)(y-blobs[i][1]);
            float d=(dx*dx+dy*dy)/(float)(blobs[i][2]*blobs[i][2]);
            if(d<5.0f) {
                float v=(float)(blobs[i][2])/(float)(blobs[i][2]);
                light += 10.0f * (1.0f/(1.0f+d*d));
                (void)v;
            }
        }
        if(light>17.0f) light=17.0f;
        fb[y*screen_width+x]=rgb((u8)(15+light),(u8)(15+light),(u8)(17+light));
    }
}

static void draw_gradient(u32 *fb)
{
    int y, x;
    for (y = 0; y < (int)screen_height; ++y) {
        u8 shade = (u8)(13 + (y * 13) / (int)screen_height);
        u32 color = rgb((u8)(shade - 3), (u8)(shade + 3), (u8)(shade + 12));
        for (x = 0; x < (int)screen_width; ++x)
            fb[y * screen_width + x] = color;
    }
}

/* Compact 5x7 bitmap font. Rows use the low five bits. */
static void glyph(char c, u8 rows[7])
{
    static const u8 blank[7] = {0,0,0,0,0,0,0};
    const u8 *g = blank;
#define G(ch,a,b,c1,d,e,f,g1) case ch: { static const u8 v[7]={a,b,c1,d,e,f,g1}; g=v; break; }
    switch (c) {
    G('A',14,17,17,31,17,17,17) G('B',30,17,17,30,17,17,30)
    G('C',14,17,16,16,16,17,14) G('D',30,17,17,17,17,17,30)
    G('E',31,16,16,30,16,16,31) G('F',31,16,16,30,16,16,16)
    G('G',14,17,16,23,17,17,15) G('H',17,17,17,31,17,17,17)
    G('I',14,4,4,4,4,4,14) G('J',7,2,2,2,18,18,12)
    G('K',17,18,20,24,20,18,17) G('L',16,16,16,16,16,16,31)
    G('M',17,27,21,21,17,17,17) G('N',17,25,21,19,17,17,17)
    G('O',14,17,17,17,17,17,14) G('P',30,17,17,30,16,16,16)
    G('Q',14,17,17,17,21,18,13) G('R',30,17,17,30,20,18,17)
    G('S',15,16,16,14,1,1,30) G('T',31,4,4,4,4,4,4)
    G('U',17,17,17,17,17,17,14) G('V',17,17,17,17,17,10,4)
    G('W',17,17,17,21,21,21,10) G('X',17,17,10,4,10,17,17)
    G('Y',17,17,10,4,4,4,4) G('Z',31,1,2,4,8,16,31)
    G('0',14,17,19,21,25,17,14) G('1',4,12,4,4,4,4,14)
    G('2',14,17,1,2,4,8,31) G('3',30,1,1,14,1,1,30)
    G('4',2,6,10,18,31,2,2) G('5',31,16,16,30,1,1,30)
    G('6',14,16,16,30,17,17,14) G('7',31,1,2,4,8,8,8)
    G('8',14,17,17,14,17,17,14) G('9',14,17,17,15,1,1,14)
    G('-',0,0,0,31,0,0,0) G(':',0,4,4,0,4,4,0)
    G('.',0,0,0,0,0,6,6) G('/',1,2,2,4,8,8,16)
    G('>',16,8,4,2,4,8,16) G('<',1,2,4,8,4,2,1)
    G('!',4,4,4,4,4,0,4) G('?',14,17,1,2,4,0,4)
    G('(',2,4,8,8,8,4,2) G(')',8,4,2,2,2,4,8)
    G('"',4,4,0,0,0,0,0) G('_',0,0,0,0,0,0,31)
    G('+',0,4,4,31,4,4,0) G('=',0,31,0,31,0,0,0)
    G(' ',0,0,0,0,0,0,0)
    default: g = blank; break;
    }
#undef G
    memcpy(rows, g, 7);
}

static void draw_text(u32 *fb, int x, int y, const char *text, u32 color, int scale)
{
    int i, row, col;
    for (i = 0; text[i]; ++i) {
        char c = text[i];
        u8 rows[7];
        if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
        glyph(c, rows);
        for (row = 0; row < 7; ++row)
            for (col = 0; col < 5; ++col)
                if (rows[row] & (1 << (4 - col)))
                    fill_rect(fb, x + i * 6 * scale + col * scale,
                              y + row * scale, scale, scale, color);
    }
}

static void draw_category(u32 *fb, int y, const char *name, int selected)
{
    u32 color = selected ? rgb(238,231,243) : rgb(164,159,169);
    if (selected) {
        rounded_rect(fb, 38, y - 8, 84, 48, 12, rgb(53,49,58));
        rounded_rect(fb, 52, y + 40, 56, 3, 2, rgb(181,153,196));
    }
    draw_text(fb, 58, y + 8, name, color, 2);
}

static const char *screen_name(toolkit_screen_t screen)
{
    switch (screen) {
    case TOOLKIT_SCREEN_GAME: return "HOMEBREW";
    case TOOLKIT_SCREEN_IMPORT: return "IMPORT";
    case TOOLKIT_SCREEN_MEMORY: return "MEMORY";
    case TOOLKIT_SCREEN_CONTROLLER: return "CONTROLLER";
    case TOOLKIT_SCREEN_SETTINGS: return "SETTINGS";
    default: return "HOME";
    }
}

static void draw_app_icon(u32 *fb, int x, int y, const toolkit_app_entry_t *app)
{
    int dx, dy;
    if (!app->icon_pixels || app->icon_width <= 0 || app->icon_height <= 0)
        return;

    for (dy = 0; dy < 92; ++dy) {
        int sy = dy * app->icon_height / 92;
        for (dx = 0; dx < 164; ++dx) {
            int sx = dx * app->icon_width / 164;
            u32 pixel = ((u32 *)app->icon_pixels)[sy * app->icon_width + sx];
            if ((pixel >> 24) != 0)
                fb[(y + dy) * screen_width + (x + dx)] = pixel & 0x00ffffff;
        }
    }
}

static void draw_card(u32 *fb, int x, int y, const char *name,
                      const char *detail, int selected, int accent)
{
    u32 base = accent ? rgb(54,48,59) : rgb(39,37,42);
    rounded_rect(fb, x, y, 184, 184, 15, base);
    rounded_rect(fb, x+12, y, 160, 3, 2, accent ? rgb(181,153,196) : rgb(70,66,74));
    rounded_rect(fb, x + 12, y + 12, 66, 22, 8, rgb(65,57,69));
    draw_text(fb, x + 18, y + 19, "TOOL", rgb(226,239,250), 1);
    /* Artwork is loaded from each installed title's real ICON0.PNG. */
    rounded_rect(fb, x + 10, y + 42, 164, 92, 10, rgb(22,21,24));
    draw_text(fb, x + 12, y + 145, name, rgb(222,232,242), 1);
    draw_text(fb, x + 12, y + 164, detail, rgb(145,164,183), 1);
    if (selected) {
        fill_rect(fb, x - 3, y - 3, 190, 3, rgb(181,153,196));
        fill_rect(fb, x - 3, y + 184, 190, 3, rgb(80,158,224));
        fill_rect(fb, x - 3, y, 3, 184, rgb(80,158,224));
        fill_rect(fb, x + 184, y, 3, 184, rgb(80,158,224));
        fill_rect(fb, x - 8, y - 8, 200, 2, rgb(80,158,224));
    }
}

static void draw_ui(u32 *fb, toolkit_app_state_t *state, int controller_connected)
{
    u32 white = rgb(239,240,241);
    u32 muted = rgb(158,160,161);
    int selected = state->screen == TOOLKIT_SCREEN_HOME ? 0 :
                   state->screen == TOOLKIT_SCREEN_GAME ? 1 :
                   state->screen == TOOLKIT_SCREEN_IMPORT ? 2 :
                   state->screen == TOOLKIT_SCREEN_MEMORY ? 3 :
                   state->screen == TOOLKIT_SCREEN_CONTROLLER ? 4 : 5;
    int x0 = 155;
    draw_soft_backdrop(fb);
    /* Neutral graphite surfaces, softly rounded and layered. */
    rounded_rect(fb, 18, 18, (int)screen_width-36, (int)screen_height-36, 22, rgb(24,24,27));
    rounded_rect(fb, 30, 92, 112, (int)screen_height-150, 18, rgb(31,30,34));
    rounded_rect(fb, 154, 92, (int)screen_width-184, (int)screen_height-150, 20, rgb(29,28,32));
    rounded_rect(fb, 30, 24, (int)screen_width-60, 54, 16, rgb(35,34,39));
    draw_text(fb, 64, 35, "PS3", rgb(207,204,211), 2);
    draw_text(fb, 155, 34, "PS3 TOOLKIT", rgb(245,242,247), 3);
    draw_text(fb, (int)screen_width - 145, 39, "HEN 4.93", white, 1);
    draw_category(fb, 105, "HOME", state->screen == TOOLKIT_SCREEN_HOME);
    draw_category(fb, 165, "GAMES", state->screen == TOOLKIT_SCREEN_GAME);
    draw_category(fb, 225, "IMPORT", state->screen == TOOLKIT_SCREEN_IMPORT);
    draw_category(fb, 285, "MEMORY", state->screen == TOOLKIT_SCREEN_MEMORY);
    draw_category(fb, 345, "PAD", state->screen == TOOLKIT_SCREEN_CONTROLLER);
    draw_category(fb, 405, "SET", state->screen == TOOLKIT_SCREEN_SETTINGS);
    draw_category(fb, 465, "EXIT", 0);
    draw_text(fb, x0, 110, screen_name(state->screen), white, 3);
    draw_text(fb, x0 + 170, 119, "HOME BREW COLLECTION", rgb(133,159,184), 1);

    if (state->screen == TOOLKIT_SCREEN_HOME || state->screen == TOOLKIT_SCREEN_GAME) {
        int i;
        draw_text(fb, x0, 139, "INSTALLED APPLICATIONS", muted, 1);
        for (i = 0; i < 10; ++i) {
            int index = app_page * 10 + i;
            int x = 155 + (i % 5) * 218;
            int y = 165 + (i / 5) * 210;
            if (index < app_catalog.count) {
                toolkit_app_entry_t *app = &app_catalog.entries[index];
                draw_card(fb, x, y, app->title, app->title_id,
                          index == app_selection, 0);
                draw_app_icon(fb, x + 10, y + 42, app);
            }
        }
        if (app_catalog.count == 0)
            draw_text(fb, x0, 245, "NO INSTALLED TITLES FOUND IN /DEV_HDD0/GAME", white, 1);
        draw_text(fb, x0, 600, "D-PAD SELECT   X OPEN   L1/R1 CATEGORIES   TRIANGLE REFRESH", muted, 1);
    } else if (state->screen == TOOLKIT_SCREEN_IMPORT) {
        draw_text(fb, x0, 180, "WIRELESS FILE IMPORT", white, 2);
        draw_text(fb, x0, 230, state->receiver_running ? "RECEIVER RUNNING" : "RECEIVER NOT STARTED", muted, 2);
        draw_text(fb, x0, 285, "OPEN THE IMPORT PORTAL ON YOUR PHONE OR PC.", white, 1);
        draw_text(fb, x0, 325, "RECEIVER SERVICE INTEGRATION IS STILL IN PROGRESS.", muted, 1);
    } else if (state->screen == TOOLKIT_SCREEN_MEMORY) {
        draw_text(fb, x0, 180, "MEMORY MONITOR", white, 2);
        draw_text(fb, x0, 230, "LIVE MEMORY METRICS ARE NOT YET CONNECTED.", muted, 1);
    } else if (state->screen == TOOLKIT_SCREEN_CONTROLLER) {
        draw_text(fb, x0, 180, "CONTROLLER STATUS", white, 2);
        draw_text(fb, x0, 230, controller_connected ? "PORT 1 CONNECTED" : "PORT 1 NOT CONNECTED", muted, 2);
    } else if (state->screen == TOOLKIT_SCREEN_SETTINGS) {
        draw_text(fb, x0, 165, "SYSTEM SETTINGS", white, 2);
        draw_text(fb, x0, 205, "UP / DOWN SELECT   X CHANGE", muted, 1);
        rounded_rect(fb, x0 - 8, 240 + settings_selection * 58, 560, 43, 12, rgb(55,51,59));
        draw_text(fb, x0 + 12, 255, "STATUS PANEL", settings_selection == 0 ? white : muted, 1);
        draw_text(fb, x0 + 400, 255, show_status_panel ? "ON" : "OFF", white, 1);
        draw_text(fb, x0 + 12, 313, "FRAME PACING", settings_selection == 1 ? white : muted, 1);
        draw_text(fb, x0 + 400, 313, frame_delay_us == 16000 ? "60 FPS" : "30 FPS", white, 1);
        draw_text(fb, x0 + 12, 371, "EXIT TOOLKIT", settings_selection == 2 ? white : muted, 1);
    }

    rounded_rect(fb, 30, (int)screen_height - 58, (int)screen_width-60, 40, 12, rgb(35,34,39));
    draw_text(fb, 155, (int)screen_height - 32, "X OPEN", white, 1);
    draw_text(fb, 263, (int)screen_height - 32, "O BACK", muted, 1);
    draw_text(fb, 880, (int)screen_height - 32, "L1/R1 CATEGORIES", muted, 1);
    draw_text(fb, 1080, (int)screen_height - 32, "L1 EXIT", muted, 1);
}
static int init_video(void)
{
    videoState video_state;
    videoResolution resolution;
    videoConfiguration config;
    void *host = memalign(1024 * 1024, RSX_HOST_SIZE);
    u32 i;
    if (!host) return -1;
    if (rsxInit(&rsx_context, RSX_CMD_SIZE, RSX_HOST_SIZE, host) != 0) return -1;
    memset(&video_state, 0, sizeof(video_state));
    if (videoGetState(0, 0, &video_state) != 0) return -1;
    if (videoGetResolution(video_state.displayMode.resolution, &resolution) != 0) return -1;
    screen_width = resolution.width;
    screen_height = resolution.height;
    screen_pitch = screen_width * 4;
    memset(&config, 0, sizeof(config));
    config.resolution = video_state.displayMode.resolution;
    config.format = VIDEO_BUFFER_FORMAT_XRGB;
    config.aspect = video_state.displayMode.aspect;
    config.pitch = screen_pitch;
    if (videoConfigure(0, &config, NULL, 0) != 0) return -1;
    for (i = 0; i < FRAME_COUNT; ++i) {
        u32 offset;
        framebuffer[i] = (u32 *)rsxMemalign(64, screen_width * screen_height * 4);
        if (!framebuffer[i] || rsxAddressToOffset(framebuffer[i], &offset) != 0) return -1;
        memset(framebuffer[i], 0, screen_width * screen_height * 4);
        if (gcmSetDisplayBuffer((u8)i, offset, screen_pitch, screen_width, screen_height) != 0) return -1;
    }
    gcmSetFlipMode(GCM_FLIP_VSYNC);
    gcmResetFlipStatus();
    return 0;
}

static void present_frame(int buffer)
{
    gcmSetFlip(rsx_context, (u8)buffer);
    rsxFlushBuffer(rsx_context);
    gcmSetWaitFlip(rsx_context);
    gcmResetFlipStatus();
}

int main(int argc, char **argv)
{
    toolkit_app_state_t state;
    padInfo pad_info;
    padData pad_data;
    int prev_cross = 0, prev_circle = 0, prev_left = 0, prev_right = 0;
    int prev_up = 0, prev_down = 0, prev_l1 = 0, prev_r1 = 0, prev_triangle = 0;
    int prev_enter = 0, prev_escape = 0, prev_tab = 0, prev_backspace = 0;
    KbInfo kb_info; KbData kb_data;
    (void)argc; (void)argv;

    toolkit_state_init(&state);
    toolkit_catalog_scan(&app_catalog);
    sysUtilRegisterCallback(SYSUTIL_EVENT_SLOT0, toolkit_exit_callback, NULL);
    ioPadInit(7);
    memset(&kb_info, 0, sizeof(kb_info));
    if (ioKbInit(1) == 0) {
        ioKbSetReadMode(0, KB_RMODE_PACKET);
        ioKbSetCodeType(0, KB_CODETYPE_RAW);
        keyboard_available = 1;
    }
    if (init_video() != 0) {
        printf("PS3 Toolkit: video initialization failed.\n");
        while (running) { sysUtilCheckCallback(); usleep(100000); }
        ioKbEnd();
    ioPadEnd();
        return 1;
    }

    while (running) {
        int connected = 0;
        int key_left = 0, key_right = 0, key_up = 0, key_down = 0;
        int key_enter = 0, key_escape = 0, key_tab = 0, key_backspace = 0;
        int current_buffer = 1 - front_buffer;
        sysUtilCheckCallback();
        memset(&pad_info, 0, sizeof(pad_info));
        if (keyboard_available && ioKbGetInfo(&kb_info) == 0 && kb_info.status[0]) {
            memset(&kb_data, 0, sizeof(kb_data));
            if (ioKbRead(0, &kb_data) == 0) {
                key_left = keyboard_has_key(&kb_data, KB_RAWKEY_LEFT_ARROW) || keyboard_has_key(&kb_data, KB_RAWKEY_A);
                key_right = keyboard_has_key(&kb_data, KB_RAWKEY_RIGHT_ARROW) || keyboard_has_key(&kb_data, KB_RAWKEY_D);
                key_up = keyboard_has_key(&kb_data, KB_RAWKEY_UP_ARROW) || keyboard_has_key(&kb_data, KB_RAWKEY_W);
                key_down = keyboard_has_key(&kb_data, KB_RAWKEY_DOWN_ARROW) || keyboard_has_key(&kb_data, KB_RAWKEY_S);
                key_enter = keyboard_has_key(&kb_data, KB_RAWKEY_ENTER) || keyboard_has_key(&kb_data, KB_RAWKEY_SPACE);
                key_escape = keyboard_has_key(&kb_data, KB_RAWKEY_ESC);
                key_tab = keyboard_has_key(&kb_data, KB_RAWKEY_TAB);
                key_backspace = keyboard_has_key(&kb_data, KB_RAWKEY_BS);
            }
        } else {
            prev_enter = prev_escape = prev_tab = prev_backspace = 0;
        }
        if (ioPadGetInfo(&pad_info) == 0 && pad_info.status[0]) {
            if (ioPadGetData(0, &pad_data) == 0) {
                int cross = pad_data.BTN_CROSS;
                int circle = pad_data.BTN_CIRCLE;
                int left = pad_data.BTN_LEFT;
                int right = pad_data.BTN_RIGHT;
                int up = pad_data.BTN_UP;
                int down = pad_data.BTN_DOWN;
                int l1 = pad_data.BTN_L1;
                int r1 = pad_data.BTN_R1;
                int triangle = pad_data.BTN_TRIANGLE;
                connected = 1;
                /* L1/R1 move through the category rail. */
                if (l1 && !prev_l1) {
                    if (state.screen == TOOLKIT_SCREEN_HOME) state.screen = TOOLKIT_SCREEN_SETTINGS;
                    else if (state.screen == TOOLKIT_SCREEN_SETTINGS) running = 0;
                    else state.screen = (toolkit_screen_t)(state.screen - 1);
                }
                if (r1 && !prev_r1) {
                    if (state.screen == TOOLKIT_SCREEN_SETTINGS) state.screen = TOOLKIT_SCREEN_HOME;
                    else if (state.screen < TOOLKIT_SCREEN_SETTINGS) state.screen = (toolkit_screen_t)(state.screen + 1);
                }
                if (state.screen == TOOLKIT_SCREEN_HOME || state.screen == TOOLKIT_SCREEN_GAME) {
                    if ((left && !prev_left || key_left && !prev_left) && app_selection > 0) app_selection--;
                    if ((right && !prev_right || key_right && !prev_right) && app_selection + 1 < app_catalog.count) app_selection++;
                    if ((up && !prev_up || key_up && !prev_up) && app_selection >= 5) app_selection -= 5;
                    if ((down && !prev_down || key_down && !prev_down) && app_selection + 5 < app_catalog.count) app_selection += 5;
                    app_page = app_selection / 10;
                }
                if (triangle && !prev_triangle) {
                    toolkit_catalog_scan(&app_catalog);
                    if (app_selection >= app_catalog.count)
                        app_selection = app_catalog.count > 0 ? app_catalog.count - 1 : 0;
                    app_page = app_selection / 10;
                }
                if ((cross && !prev_cross) || (key_enter && !prev_enter)) {
                    if (state.screen == TOOLKIT_SCREEN_HOME || state.screen == TOOLKIT_SCREEN_GAME) {
                        if (app_catalog.count > 0 && app_selection < app_catalog.count)
                            toolkit_catalog_launch(&app_catalog.entries[app_selection]);
                    } else if (state.screen == TOOLKIT_SCREEN_IMPORT) {
                        toolkit_state_open_import(&state);
                    } else if (state.screen == TOOLKIT_SCREEN_SETTINGS) {
                        if (settings_selection == 0) show_status_panel = !show_status_panel;
                        else if (settings_selection == 1) frame_delay_us = (frame_delay_us == 16000) ? 33000 : 16000;
                        else running = 0;
                    }
                }
                if ((circle && !prev_circle) || (key_escape && !prev_escape)) {
                    toolkit_state_close_import(&state);
                    state.screen = TOOLKIT_SCREEN_HOME;
                }
                if (state.screen == TOOLKIT_SCREEN_SETTINGS) {
                    if ((up && !prev_up || key_up && !prev_up) && settings_selection > 0) settings_selection--;
                    if ((down && !prev_down || key_down && !prev_down) && settings_selection < 2) settings_selection++;
                }
                prev_cross = cross; prev_circle = circle;
                prev_left = left; prev_right = right;
                prev_up = up; prev_down = down;
                prev_l1 = l1; prev_r1 = r1; prev_triangle = triangle;
            }
        } else {
            /* Keyboard-only fallback: navigation must not depend on a gamepad. */
            if (keyboard_available && kb_info.status[0]) {
                if (state.screen == TOOLKIT_SCREEN_HOME || state.screen == TOOLKIT_SCREEN_GAME) {
                    if (key_left && !prev_left && app_selection > 0) app_selection--;
                    if (key_right && !prev_right && app_selection + 1 < app_catalog.count) app_selection++;
                    if (key_up && !prev_up && app_selection >= 5) app_selection -= 5;
                    if (key_down && !prev_down && app_selection + 5 < app_catalog.count) app_selection += 5;
                    app_page = app_selection / 10;
                } else if (state.screen == TOOLKIT_SCREEN_SETTINGS) {
                    if (key_up && !prev_up && settings_selection > 0) settings_selection--;
                    if (key_down && !prev_down && settings_selection < 2) settings_selection++;
                }
                if (key_enter && !prev_enter) {
                    if ((state.screen == TOOLKIT_SCREEN_HOME || state.screen == TOOLKIT_SCREEN_GAME) && app_catalog.count > 0 && app_selection < app_catalog.count)
                        toolkit_catalog_launch(&app_catalog.entries[app_selection]);
                    else if (state.screen == TOOLKIT_SCREEN_IMPORT)
                        toolkit_state_open_import(&state);
                    else if (state.screen == TOOLKIT_SCREEN_SETTINGS) {
                        if (settings_selection == 0) show_status_panel = !show_status_panel;
                        else if (settings_selection == 1) frame_delay_us = (frame_delay_us == 16000) ? 33000 : 16000;
                        else running = 0;
                    }
                }
                if (key_escape && !prev_escape) {
                    toolkit_state_close_import(&state);
                    state.screen = TOOLKIT_SCREEN_HOME;
                }
            }
            prev_cross = prev_circle = prev_l1 = prev_r1 = prev_triangle = 0;
            prev_left = key_left; prev_right = key_right;
            prev_up = key_up; prev_down = key_down;
        }

        if (key_tab && !prev_tab)
            state.screen = state.screen == TOOLKIT_SCREEN_SETTINGS ? TOOLKIT_SCREEN_HOME : (toolkit_screen_t)(state.screen + 1);
        if (key_backspace && !prev_backspace)
            state.screen = state.screen == TOOLKIT_SCREEN_HOME ? TOOLKIT_SCREEN_SETTINGS : (toolkit_screen_t)(state.screen - 1);
        prev_enter = key_enter; prev_escape = key_escape;
        prev_tab = key_tab; prev_backspace = key_backspace;
        draw_ui(framebuffer[current_buffer], &state, connected);
        present_frame(current_buffer);
        front_buffer = current_buffer;
        usleep(frame_delay_us);
    }
    ioPadEnd();
    return 0;
}
