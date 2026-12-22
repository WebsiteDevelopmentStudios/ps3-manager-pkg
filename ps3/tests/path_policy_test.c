#include <assert.h>
#include <stdio.h>
#include "../src/import_server/path_policy.h"
static void valid(const char *p) { assert(toolkit_validate_relative_path(p) == 1); }
static void invalid(const char *p) { assert(toolkit_validate_relative_path(p) == 0); }
int main(void) {
    valid("photo.png"); valid("folder/photo.png"); valid("folder/subfolder/save.dat");
    invalid(0); invalid(""); invalid("/absolute"); invalid("\\absolute");
    invalid("../escape"); invalid("folder/../escape"); invalid("./file");
    invalid("folder//file"); invalid("folder/"); invalid("C:/file");
    invalid("folder\\file"); invalid("bad\nname"); invalid("bad\tname");
    assert(toolkit_destination_is_allowed(TOOLKIT_DEST_INBOX));
    assert(toolkit_destination_is_allowed(TOOLKIT_DEST_GAME_MODS));
    assert(toolkit_destination_is_allowed(TOOLKIT_DEST_SAVEDATA_BACKUP));
    assert(!toolkit_destination_is_allowed((toolkit_destination_t)99));
    puts("path policy tests: PASS"); return 0;
}
