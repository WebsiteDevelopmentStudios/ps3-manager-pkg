#include "../src/import_server/path_policy.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    assert(toolkit_validate_relative_path("upload/photo.png"));
    assert(toolkit_validate_relative_path("folder/file.mcpack"));
    assert(!toolkit_validate_relative_path(""));
    assert(!toolkit_validate_relative_path("../outside.bin"));
    assert(!toolkit_validate_relative_path("folder/../outside.bin"));
    assert(!toolkit_validate_relative_path("/dev_hdd0/file"));
    assert(!toolkit_validate_relative_path("C:/file.bin"));
    assert(!toolkit_validate_relative_path("folder\\\\file.bin"));
    assert(!toolkit_validate_relative_path("folder//file.bin"));
    assert(!toolkit_validate_relative_path("folder/"));
    assert(toolkit_destination_is_allowed(TOOLKIT_DEST_INBOX));
    assert(toolkit_destination_is_allowed(TOOLKIT_DEST_GAME_MODS));
    assert(toolkit_destination_is_allowed(TOOLKIT_DEST_SAVEDATA_BACKUP));
    assert(!toolkit_destination_is_allowed((toolkit_destination_t)99));
    puts("Import policy tests passed.");
    return 0;
}
