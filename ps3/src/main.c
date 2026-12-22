#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <malloc.h>
#include <sysutil/sysutil.h>
#include <sysutil/video.h>
#include <io/pad.h>
#include <rsx/rsx.h>
#include "core/app_state.h"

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

static void draw_category(u32 *fb, int x, const char *name, int selected)
{
    u32 text_color = selected ? rgb(255,255,255) : rgb(155,169,184);
    if (selected) {
        fill_rect(fb, x - 12, 88, 150, 42, rgb(54,91,125));
        fill_rect(fb, x - 12, 128, 150, 2, rgb(164,190,211));
    }
    draw_text(fb, x, 104, name, text_color, 2);
}

static const char *screen_name(toolkit_screen_t screen)
{
    switch (screen) {
    case TOOLKIT_SCREEN_GAME: return "GAMES";
    case TOOLKIT_SCREEN_IMPORT: return "IMPORT";
    case TOOLKIT_SCREEN_MEMORY: return "MEMORY";
    case TOOLKIT_SCREEN_CONTROLLER: return "CONTROLLER";
    case TOOLKIT_SCREEN_SETTINGS: return "SETTINGS";
    default: return "HOME";
    }
}

static void draw_ui(u32 *fb, toolkit_app_state_t *state, int controller_connected)
{
    u32 white = rgb(242,246,250);
    u32 muted = rgb(166,181,197);
    u32 blue = rgb(104,160,205);
    const char *heading = screen_name(state->screen);
    draw_gradient(fb);

    /* Restrained PS3-inspired chrome: cool blue glass strip and fine separators. */
    fill_rect(fb, 0, 0, screen_width, 5, rgb(67,112,151));
    draw_text(fb, 56, 38, "PS3 TOOLKIT", white, 3);
    draw_text(fb, 58, 65, "SYSTEM UTILITY", muted, 1);
    draw_category(fb, 56, "HOME", state->screen == TOOLKIT_SCREEN_HOME);
    draw_category(fb, 218, "GAMES", state->screen == TOOLKIT_SCREEN_GAME);
    draw_category(fb, 380, "IMPORT", state->screen == TOOLKIT_SCREEN_IMPORT);
    draw_category(fb, 542, "MEMORY", state->screen == TOOLKIT_SCREEN_MEMORY);
    draw_category(fb, 704, "PAD", state->screen == TOOLKIT_SCREEN_CONTROLLER);
    draw_category(fb, 866, "SETTINGS", state->screen == TOOLKIT_SCREEN_SETTINGS);
    fill_rect(fb, 56, 153, screen_width - 112, 1, rgb(76,94,111));

    draw_text(fb, 62, 190, heading, white, 3);
    fill_rect(fb, 62, 222, 5, 36, blue);

    if (state->screen == TOOLKIT_SCREEN_HOME) {
        draw_text(fb, 88, 235, "WELCOME TO PS3 TOOLKIT", white, 2);
        draw_text(fb, 88, 285, "A COLLECTION OF CONSOLE UTILITIES", muted, 1);
        fill_rect(fb, 62, 355, 500, 1, rgb(72,91,108));
        draw_text(fb, 62, 390, "X  OPEN IMPORT", white, 2);
        draw_text(fb, 62, 430, "LEFT / RIGHT  CHANGE CATEGORY", muted, 1);
        draw_text(fb, 62, 458, "O  RETURN TO HOME", muted, 1);
    } else if (state->screen == TOOLKIT_SCREEN_IMPORT) {
        draw_text(fb, 88, 235, "WIRELESS FILE IMPORT", white, 2);
        draw_text(fb, 88, 285, "RECEIVER SERVICE STATUS", muted, 1);
        fill_rect(fb, 88, 315, 520, 68, rgb(30,43,57));
        draw_text(fb, 110, 340, state->receiver_running ? "RECEIVER RUNNING" : "RECEIVER NOT STARTED", white, 2);
        draw_text(fb, 88, 420, "THE IMPORT UI IS READY.", muted, 1);
        draw_text(fb, 88, 448, "NETWORK RECEIVER INTEGRATION IS NEXT.", muted, 1);
        draw_text(fb, 88, 500, "O  BACK", white, 1);
    } else if (state->screen == TOOLKIT_SCREEN_MEMORY) {
        draw_text(fb, 88, 235, "MEMORY MONITOR", white, 2);
        draw_text(fb, 88, 285, "MEMORY SERVICE IS INITIALIZED ON DEMAND.", muted, 1);
        draw_text(fb, 88, 325, "LIVE MEMORY METRICS ARE NOT YET CONNECTED.", muted, 1);
    } else if (state->screen == TOOLKIT_SCREEN_CONTROLLER) {
        draw_text(fb, 88, 235, "CONTROLLER STATUS", white, 2);
        draw_text(fb, 88, 285, controller_connected ? "PORT 1  CONNECTED" : "PORT 1  NOT CONNECTED", white, 2);
        draw_text(fb, 88, 335, "D-PAD  NAVIGATE", muted, 1);
        draw_text(fb, 88, 365, "X  SELECT     O  BACK", muted, 1);
    } else if (state->screen == TOOLKIT_SCREEN_SETTINGS) {
        draw_text(fb, 88, 235, "SYSTEM SETTINGS", white, 2);
        draw_text(fb, 88, 275, "UP / DOWN  SELECT OPTION", muted, 1);
        fill_rect(fb, 82, 310 + settings_selection * 58, 590, 43, rgb(54,91,125));
        draw_text(fb, 102, 325, "STATUS PANEL", settings_selection == 0 ? white : muted, 1);
        draw_text(fb, 420, 325, show_status_panel ? "ON" : "OFF", white, 1);
        draw_text(fb, 102, 383, "FRAME PACING", settings_selection == 1 ? white : muted, 1);
        draw_text(fb, 420, 383, frame_delay_us == 16000 ? "60 FPS" : "30 FPS", white, 1);
        draw_text(fb, 102, 441, "EXIT TOOLKIT", settings_selection == 2 ? white : muted, 1);
        draw_text(fb, 88, 510, "X  CHANGE / EXIT", white, 1);
    } else {
        draw_text(fb, 88, 235, "GAME UTILITIES", white, 2);
        draw_text(fb, 88, 285, "GAME-SPECIFIC TOOLS WILL APPEAR HERE.", muted, 1);
    }

    /* Optional right-side console information panel. */
    if (show_status_panel) {
        fill_rect(fb, (int)screen_width - 420, 190, 350, 310, rgb(27,39,52));
        fill_rect(fb, (int)screen_width - 420, 190, 3, 310, rgb(89,126,157));
        draw_text(fb, (int)screen_width - 390, 220, "CONSOLE", muted, 1);
        draw_text(fb, (int)screen_width - 390, 255, "PLAYSTATION 3", white, 2);
        draw_text(fb, (int)screen_width - 390, 305, "FIRMWARE", muted, 1);
        draw_text(fb, (int)screen_width - 390, 338, "HEN 4.93 TARGET", white, 1);
        draw_text(fb, (int)screen_width - 390, 385, "CONTROLLER", muted, 1);
        draw_text(fb, (int)screen_width - 390, 418, controller_connected ? "CONNECTED" : "DISCONNECTED", white, 1);
    }

    fill_rect(fb, 0, (int)screen_height - 48, screen_width, 1, rgb(76,94,111));
    draw_text(fb, 56, (int)screen_height - 29, "X  SELECT", white, 1);
    draw_text(fb, 190, (int)screen_height - 29, "O  BACK", muted, 1);
    draw_text(fb, (int)screen_width - 250, (int)screen_height - 29, "PS3 TOOLKIT", muted, 1);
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
    int prev_up = 0, prev_down = 0;
    (void)argc; (void)argv;

    toolkit_state_init(&state);
    sysUtilRegisterCallback(SYSUTIL_EVENT_SLOT0, toolkit_exit_callback, NULL);
    ioPadInit(7);
    if (init_video() != 0) {
        printf("PS3 Toolkit: video initialization failed.\n");
        while (running) { sysUtilCheckCallback(); usleep(100000); }
        ioPadEnd();
        return 1;
    }

    while (running) {
        int connected = 0;
        int current_buffer = 1 - front_buffer;
        sysUtilCheckCallback();
        memset(&pad_info, 0, sizeof(pad_info));
        if (ioPadGetInfo(&pad_info) == 0 && pad_info.status[0]) {
            if (ioPadGetData(0, &pad_data) == 0) {
                int cross = pad_data.BTN_CROSS;
                int circle = pad_data.BTN_CIRCLE;
                int left = pad_data.BTN_LEFT;
                int right = pad_data.BTN_RIGHT;
                int up = pad_data.BTN_UP;
                int down = pad_data.BTN_DOWN;
                connected = 1;
                if (left && !prev_left) {
                    if (state.screen > TOOLKIT_SCREEN_HOME) state.screen = (toolkit_screen_t)(state.screen - 1);
                    else state.screen = TOOLKIT_SCREEN_SETTINGS;
                }
                if (right && !prev_right) {
                    if (state.screen < TOOLKIT_SCREEN_SETTINGS) state.screen = (toolkit_screen_t)(state.screen + 1);
                    else state.screen = TOOLKIT_SCREEN_HOME;
                }
                if (cross && !prev_cross) {
                    if (state.screen == TOOLKIT_SCREEN_HOME) toolkit_state_open_import(&state);
                }
                if (circle && !prev_circle) {
                    toolkit_state_close_import(&state);
                    state.screen = TOOLKIT_SCREEN_HOME;
                }
                if (state.screen == TOOLKIT_SCREEN_SETTINGS) {
                    if (up && !prev_up && settings_selection > 0) settings_selection--;
                    if (down && !prev_down && settings_selection < 2) settings_selection++;
                    if (cross && !prev_cross) {
                        if (settings_selection == 0) show_status_panel = !show_status_panel;
                        else if (settings_selection == 1) frame_delay_us = (frame_delay_us == 16000) ? 33000 : 16000;
                        else running = 0;
                    }
                }
                prev_cross = cross; prev_circle = circle;
                prev_left = left; prev_right = right;
                prev_up = up; prev_down = down;
            }
        } else {
            prev_cross = prev_circle = prev_left = prev_right = prev_up = prev_down = 0;
        }

        draw_ui(framebuffer[current_buffer], &state, connected);
        present_frame(current_buffer);
        front_buffer = current_buffer;
        usleep(frame_delay_us);
    }
    ioPadEnd();
    return 0;
}
