#ifndef PS3_TOOLKIT_HTTP_SERVER_H
#define PS3_TOOLKIT_HTTP_SERVER_H
int toolkit_http_server_start(unsigned short port, const char *inbox_path);
void toolkit_http_server_stop(void);
int toolkit_http_server_is_running(void);
#endif
