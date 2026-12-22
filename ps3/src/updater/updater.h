#ifndef PS3_TOOLKIT_UPDATER_H
#define PS3_TOOLKIT_UPDATER_H

#define TOOLKIT_VERSION_TEXT_MAX 24
#define TOOLKIT_URL_MAX 512
#define TOOLKIT_SHA256_HEX_LENGTH 64

typedef struct {
    char version[TOOLKIT_VERSION_TEXT_MAX];
    char minimum_firmware[TOOLKIT_VERSION_TEXT_MAX];
    char pkg_url[TOOLKIT_URL_MAX];
    char sha256[TOOLKIT_SHA256_HEX_LENGTH + 1];
    unsigned long long size_bytes;
} toolkit_update_manifest_t;

/* Parse a bounded key=value manifest. Unknown keys are ignored. */
int toolkit_update_manifest_parse(const char *data, toolkit_update_manifest_t *out);
/* Returns -1 if local is older, 0 if equal, 1 if newer, -2 on invalid input. */
int toolkit_version_compare(const char *local, const char *remote);
/* Firmware compatibility: 0 compatible, -1 incompatible or invalid. */
int toolkit_update_firmware_compatible(const char *console_firmware,
                                       const toolkit_update_manifest_t *manifest);

#endif
