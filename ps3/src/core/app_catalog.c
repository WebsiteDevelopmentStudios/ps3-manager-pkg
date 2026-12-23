#include "app_catalog.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/process.h>
#include <pngdec/pngdec.h>

static uint16_t read16(const unsigned char *p) { return (uint16_t)(p[0] | ((uint16_t)p[1] << 8)); }
static uint32_t read32(const unsigned char *p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24); }
static int file_exists(const char *path) { struct stat st; return stat(path, &st) == 0 && !S_ISDIR(st.st_mode); }

static int parse_sfo(const char *path, toolkit_app_entry_t *entry)
{
    unsigned char data[65536];
    FILE *fp = fopen(path, "rb");
    size_t size;
    uint32_t key_off, data_off, count, i;
    if (!fp) return -1;
    size = fread(data, 1, sizeof(data), fp);
    fclose(fp);
    if (size < 20 || read32(data) != 0x46535000) return -1;
    key_off = read32(data + 8); data_off = read32(data + 12); count = read32(data + 16);
    if (count > 256 || key_off >= size || data_off >= size) return -1;
    for (i = 0; i < count; ++i) {
        size_t pos = 20 + (size_t)i * 16;
        uint16_t key_index;
        uint32_t length, value_offset;
        const char *key;
        const unsigned char *value;
        if (pos + 16 > size) break;
        key_index = read16(data + pos); length = read32(data + pos + 4); value_offset = read32(data + pos + 12);
        if ((size_t)key_off + key_index >= size || (size_t)data_off + value_offset >= size) continue;
        key = (const char *)(data + key_off + key_index); value = data + data_off + value_offset;
        if (!strcmp(key, "TITLE") && length) {
            size_t n = length < sizeof(entry->title) - 1 ? length : sizeof(entry->title) - 1;
            if ((size_t)(value - data) + n <= size) { memcpy(entry->title, value, n); entry->title[n] = 0; }
        } else if (!strcmp(key, "TITLE_ID") && length) {
            size_t n = length < sizeof(entry->title_id) - 1 ? length : sizeof(entry->title_id) - 1;
            if ((size_t)(value - data) + n <= size) { memcpy(entry->title_id, value, n); entry->title_id[n] = 0; }
        }
    }
    return entry->title_id[0] ? 0 : -1;
}

void toolkit_catalog_scan(toolkit_app_catalog_t *catalog)
{
    DIR *dir;
    struct dirent *item;
    memset(catalog, 0, sizeof(*catalog));
    dir = opendir("/dev_hdd0/game");
    if (!dir) return;
    while ((item = readdir(dir)) != NULL && catalog->count < TOOLKIT_APP_LIMIT) {
        toolkit_app_entry_t app;
        char sfo[TOOLKIT_APP_PATH_MAX];
        if (item->d_name[0] == '.') continue;
        memset(&app, 0, sizeof(app));
        snprintf(app.directory, sizeof(app.directory), "/dev_hdd0/game/%s", item->d_name);
        snprintf(sfo, sizeof(sfo), "%s/PARAM.SFO", app.directory);
        /* Ignore folders that are not installed titles before opening files. */
        if (!file_exists(sfo)) continue;
        if (parse_sfo(sfo, &app) != 0) continue;
        snprintf(app.eboot, sizeof(app.eboot), "%s/USRDIR/EBOOT.BIN", app.directory);
        snprintf(app.icon, sizeof(app.icon), "%s/ICON0.PNG", app.directory);
        if (!file_exists(app.eboot)) continue;
        if (!app.title[0]) snprintf(app.title, sizeof(app.title), "%s", app.title_id);
        if (catalog->count < 20) {
            pngData image;
            memset(&image, 0, sizeof(image));
            if (pngLoadFromFile(app.icon, &image) == 0) {
                app.icon_pixels = image.bmp_out;
                app.icon_width = (int)image.width;
                app.icon_height = (int)image.height;
            }
        }
        catalog->entries[catalog->count++] = app;
    }
    closedir(dir);
}

int toolkit_catalog_launch(const toolkit_app_entry_t *app)
{
    const char *argv[2];
    if (!app || !file_exists(app->eboot)) return -1;
    argv[0] = app->eboot; argv[1] = NULL;
    sysProcessExitSpawn2(app->eboot, argv, NULL, NULL, 0, 1001, SYS_PROCESS_SPAWN_STACK_SIZE_1M);
    return -1;
}
