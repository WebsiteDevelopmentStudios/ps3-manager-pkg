#ifndef PS3_TOOLKIT_APP_STATE_H
#define PS3_TOOLKIT_APP_STATE_H
typedef enum { TOOLKIT_SCREEN_HOME = 0, TOOLKIT_SCREEN_GAME, TOOLKIT_SCREEN_IMPORT, TOOLKIT_SCREEN_MEMORY, TOOLKIT_SCREEN_CONTROLLER, TOOLKIT_SCREEN_SETTINGS } toolkit_screen_t;
typedef struct { toolkit_screen_t screen; int import_receiver_requested; int receiver_running; int paired_session_active; } toolkit_app_state_t;
void toolkit_state_init(toolkit_app_state_t *state);
int toolkit_state_open_import(toolkit_app_state_t *state);
void toolkit_state_close_import(toolkit_app_state_t *state);
#endif
