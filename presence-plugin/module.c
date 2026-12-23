/*
 * PS3 Toolkit Rich Presence VSH plugin.
 * Polls the XMB game PID and game_plugin title metadata, then broadcasts a
 * small JSON datagram for the Windows tray companion on UDP/47321.
 *
 * The VSH metadata interface is an internal Sony interface and can vary by
 * firmware. All reads are guarded by page-attribute checks; failures simply
 * leave presence idle rather than touching an unverified pointer.
 */
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/ppu_thread.h>
#include <sys/prx.h>
#include <sys/timer.h>
#include <sys/lv2_syscall.h>
#include <sys/memory.h>
#include <arpa/inet.h>

SYS_MODULE_INFO(ps3_toolkit_presence, 0, 1, 0);
SYS_MODULE_START(plugin_start);
SYS_MODULE_STOP(plugin_stop);

extern uint64_t vsh_game_pid(void);
extern uint64_t paf_view_find(const char *name);
extern uint64_t paf_view_get_interface(uint32_t view, int32_t id);

#define PRESENCE_PORT 47321
#define THREAD_STACK 0x4000
#define GAME_INFO_INDEX 8
#define BARE_POISON 0xBADADD00u
#define TLS_MIN 0x7000ull

static volatile uint32_t g_stop;
static sys_ppu_thread_t g_worker;
static int g_socket = -1;
static uint32_t g_last_pid;
static char g_last_title_id[10];

struct stop_option { uint64_t size, command, entry, result, entry2; };

static uint32_t entry_is_bare(uint64_t ret) {
    uint64_t tp;
    __asm__ volatile("mr %0,13" : "=r"(tp));
    return ret == 0 || (ret & 3) != 0 || (uint32_t)ret == BARE_POISON ||
           tp < TLS_MIN || tp > 0xffffffffull;
}
static void raw_exit(uint64_t value) {
    lv2syscall1(41, value);
    __builtin_unreachable();
}
static void finish_bare_stop(void) {
    struct stop_option opt = { sizeof(opt), 2, 0, 0, 0 };
    lv2syscall1(461, (uint64_t)(uintptr_t)&g_stop);
    int32_t id = (int32_t)p1;
    if (id >= 0) lv2syscall3(482, (uint64_t)(uint32_t)id, 0, (uint64_t)(uintptr_t)&opt);
}
static int page_readable(uint32_t address) {
    sys_page_attr_t attr;
    return address && sys_memory_get_page_attribute(address, &attr) == CELL_OK;
}
static int read_game_title(char id[10], char title[64]) {
    uint32_t view = (uint32_t)paf_view_find("game_plugin");
    if (!view) return 0;
    uint32_t iface = (uint32_t)paf_view_get_interface(view, 1);
    uint32_t slot_addr = iface + GAME_INFO_INDEX * 4;
    if (!page_readable(slot_addr)) return 0;
    uint32_t fn = ((const uint32_t *)(uintptr_t)iface)[GAME_INFO_INDEX];
    if (!page_readable(fn)) return 0;
    uint8_t info[0x120];
    memset(info, 0, sizeof(info));
    /* game_plugin's gameInfo function uses an LV2 function descriptor. */
    uint32_t opd[2];
    if (!page_readable(fn) || !page_readable(fn + 4)) return 0;
    opd[0] = ((const uint32_t *)(uintptr_t)fn)[0];
    opd[1] = ((const uint32_t *)(uintptr_t)fn)[1];
    if (!page_readable(opd[0])) return 0;
    register uint64_t r3 __asm__("r3") = (uintptr_t)info;
    register uint64_t r12 __asm__("r12") = opd[0];
    register uint64_t r2 __asm__("r2") = opd[1];
    __asm__ volatile("mtctr 12\n\tbctrl" : "+r"(r3) : "r"(r12), "r"(r2) : "lr","ctr","memory");
    memcpy(id, info + 0x04, 9); id[9] = 0;
    memcpy(title, info + 0x14, 63); title[63] = 0;
    return id[0] != 0;
}
static void send_packet(const char *id, const char *title, int stopped) {
    char packet[256];
    struct sockaddr_in to;
    int n;
    if (g_socket < 0) return;
    if (stopped)
        n = snprintf(packet, sizeof(packet), "{\"titleId\":\"%s\",\"state\":\"stopped\"}", id);
    else
        n = snprintf(packet, sizeof(packet), "{\"titleId\":\"%s\",\"title\":\"%.120s\",\"state\":\"playing\"}", id, title);
    if (n <= 0 || n >= (int)sizeof(packet)) return;
    memset(&to, 0, sizeof(to));
    to.sin_len = sizeof(to); to.sin_family = AF_INET;
    to.sin_port = htons(PRESENCE_PORT);
    to.sin_addr.s_addr = htonl(INADDR_BROADCAST);
    sendto(g_socket, packet, n, 0, (struct sockaddr *)&to, sizeof(to));
}
static void worker(uint64_t arg) {
    (void)arg;
    int one = 1;
    g_socket = socket(AF_INET, SOCK_DGRAM, 0);
    if (g_socket >= 0) setsockopt(g_socket, SOL_SOCKET, SO_BROADCAST, &one, sizeof(one));
    while (!__atomic_load_n(&g_stop, __ATOMIC_ACQUIRE)) {
        uint32_t pid = (uint32_t)vsh_game_pid();
        if (pid != g_last_pid) {
            if (g_last_pid && g_last_title_id[0]) send_packet(g_last_title_id, "", 1);
            g_last_pid = pid;
            g_last_title_id[0] = 0;
        }
        if (pid && !g_last_title_id[0]) {
            char id[10] = {0}, title[64] = {0};
            if (read_game_title(id, title)) {
                memcpy(g_last_title_id, id, sizeof(g_last_title_id));
                send_packet(id, title, 0);
            }
        }
        sys_timer_usleep(1000000);
    }
    if (g_last_title_id[0]) send_packet(g_last_title_id, "", 1);
    if (g_socket >= 0) { socketclose(g_socket); g_socket = -1; }
    sys_ppu_thread_exit(0);
}
int plugin_start(size_t args, void *argp) {
    (void)args; (void)argp;
    int bare = entry_is_bare((uint64_t)(uintptr_t)__builtin_return_address(0));
    __atomic_store_n(&g_stop, 0, __ATOMIC_RELEASE);
    int rc = sys_ppu_thread_create(&g_worker, worker, 0, 2000, THREAD_STACK,
                                   SYS_PPU_THREAD_CREATE_JOINABLE, "ps3tk_presence");
    if (bare) raw_exit(rc == 0 ? SYS_PRX_RESIDENT : SYS_PRX_NO_RESIDENT);
    return rc == 0 ? SYS_PRX_RESIDENT : SYS_PRX_NO_RESIDENT;
}
int plugin_stop(size_t args, void *argp) {
    (void)args; (void)argp;
    int bare = entry_is_bare((uint64_t)(uintptr_t)__builtin_return_address(0));
    __atomic_store_n(&g_stop, 1, __ATOMIC_RELEASE);
    uint64_t result = 0;
    sys_ppu_thread_join(g_worker, &result);
    if (bare) { finish_bare_stop(); raw_exit(SYS_PRX_STOP_OK); }
    return SYS_PRX_STOP_OK;
}
