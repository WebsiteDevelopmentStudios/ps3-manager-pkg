#include "path_policy.h"

#define TOOLKIT_MAX_RELATIVE_PATH 240u

static int is_forbidden(unsigned char c)
{
    return c < 0x20 || c == 0x7f || c == ':' || c == '\\';
}

int toolkit_validate_relative_path(const char *path)
{
    size_t total = 0, segment_length = 0;
    const char *segment;
    const unsigned char *cursor;
    if (path == 0 || path[0] == '\0' || path[0] == '/' || path[0] == '\\') return 0;
    segment = path;
    cursor = (const unsigned char *)path;
    for (;;) {
        unsigned char c = *cursor;
        if (c == '\0' || c == '/') {
            if (segment_length == 0) return 0;
            if ((segment_length == 1 && segment[0] == '.') ||
                (segment_length == 2 && segment[0] == '.' && segment[1] == '.')) return 0;
            if (c == '\0') break;
            segment = (const char *)(cursor + 1);
            segment_length = 0;
        } else {
            if (is_forbidden(c)) return 0;
            ++segment_length;
            if (++total > TOOLKIT_MAX_RELATIVE_PATH) return 0;
        }
        ++cursor;
    }
    return total > 0;
}

int toolkit_destination_is_allowed(toolkit_destination_t destination)
{
    return destination == TOOLKIT_DEST_INBOX || destination == TOOLKIT_DEST_GAME_MODS || destination == TOOLKIT_DEST_SAVEDATA_BACKUP;
}
