#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sysutil/sysutil.h>
#include <io/pad.h>
#include "core/app_state.h"

static volatile int running = 1;
static void toolkit_exit_callback(u64 status, u64 param, void *userdata)
{
    (void)status; (void)param; (void)userdata;
    running = 0;
}

int main(int argc, char **argv)
{
    toolkit_app_state_t state;
    padInfo pad_info;
    padData pad_data;
    (void)argc; (void)argv;
    toolkit_state_init(&state);
    sysUtilRegisterCallback(SYSUTIL_EVENT_SLOT0, toolkit_exit_callback, NULL);
    ioPadInit(7);
    printf("\nPS3 Toolkit | HEN 4.93 target\n");
    printf("Cross-revision PS3 Slim support target.\n");
    printf("Use X to open Import, O to return.\n");
    printf("Memory and controller services are initialized on demand.\n");
    while (running) {
        sysUtilCheckCallback();
        if (ioPadGetInfo(&pad_info) == 0 && pad_info.status[0]) {
            if (ioPadGetData(0, &pad_data) == 0) {
                if (pad_data.BTN_CROSS) {
                    toolkit_state_open_import(&state);
                    printf("Import selected. Receiver startup is managed by Import service.\n");
                }
                if (pad_data.BTN_CIRCLE) {
                    toolkit_state_close_import(&state);
                    printf("Returned to Toolkit menu.\n");
                }
            }
        }
        usleep(50000);
    }
    ioPadEnd();
    return 0;
}
