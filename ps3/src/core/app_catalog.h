#ifndef TOOLKIT_APP_CATALOG_H
#define TOOLKIT_APP_CATALOG_H
#define TOOLKIT_APP_LIMIT 96
#define TOOLKIT_APP_TITLE_MAX 64
#define TOOLKIT_APP_ID_MAX 16
#define TOOLKIT_APP_PATH_MAX 160
typedef struct {
    char title[TOOLKIT_APP_TITLE_MAX];
    char title_id[TOOLKIT_APP_ID_MAX];
    char directory[TOOLKIT_APP_PATH_MAX];
    char eboot[TOOLKIT_APP_PATH_MAX];
    char icon[TOOLKIT_APP_PATH_MAX];
    void *icon_pixels;
    int icon_width;
    int icon_height;
} toolkit_app_entry_t;
typedef struct {
    toolkit_app_entry_t entries[TOOLKIT_APP_LIMIT];
    int count;
} toolkit_app_catalog_t;
void toolkit_catalog_scan(toolkit_app_catalog_t *catalog);
int toolkit_catalog_launch(const toolkit_app_entry_t *app);
#endif
