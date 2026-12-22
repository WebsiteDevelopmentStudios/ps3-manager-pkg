#include "app_state.h"
void toolkit_state_init(toolkit_app_state_t *state)
{
    if (state == 0) return;
    state->screen = TOOLKIT_SCREEN_HOME;
    state->import_receiver_requested = 0;
    state->receiver_running = 0;
    state->paired_session_active = 0;
}
int toolkit_state_open_import(toolkit_app_state_t *state)
{
    if (state == 0) return 0;
    state->screen = TOOLKIT_SCREEN_IMPORT;
    state->import_receiver_requested = 1;
    return 1;
}
void toolkit_state_close_import(toolkit_app_state_t *state)
{
    if (state == 0) return;
    state->import_receiver_requested = 0;
    state->receiver_running = 0;
    state->paired_session_active = 0;
    state->screen = TOOLKIT_SCREEN_GAME;
}
