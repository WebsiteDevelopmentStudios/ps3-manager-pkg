#ifndef PS3_TOOLKIT_PATH_POLICY_H
#define PS3_TOOLKIT_PATH_POLICY_H
#include <stddef.h>
typedef enum { TOOLKIT_DEST_INBOX = 0, TOOLKIT_DEST_GAME_MODS, TOOLKIT_DEST_SAVEDATA_BACKUP } toolkit_destination_t;
int toolkit_validate_relative_path(const char *path);
int toolkit_destination_is_allowed(toolkit_destination_t destination);
#endif
