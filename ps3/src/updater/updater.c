#include "updater.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

static int valid_version(const char *s)
{
    int parts = 0, digits = 0;
    if (!s || !*s) return 0;
    while (*s) {
        if (isdigit((unsigned char)*s)) { digits++; }
        else if (*s == '.' && digits) { parts++; digits = 0; }
        else return 0;
        s++;
    }
    return digits && parts >= 1 && parts <= 2;
}

int toolkit_version_compare(const char *local, const char *remote)
{
    unsigned long a[3] = {0,0,0}, b[3] = {0,0,0};
    const char *p[2] = {local, remote};
    unsigned long *v[2] = {a,b};
    int k, i;
    for (k=0;k<2;k++) {
        if (!valid_version(p[k])) return -2;
        for (i=0;i<3;i++) {
            char *end;
            v[k][i] = strtoul(p[k], &end, 10);
            if (end == p[k]) return -2;
            if (i == 2 || *end == '\0') break;
            p[k] = end + 1;
        }
    }
    for (i=0;i<3;i++) if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
    return 0;
}

static int valid_sha(const char *s)
{
    int i;
    if (strlen(s) != TOOLKIT_SHA256_HEX_LENGTH) return 0;
    for (i=0;i<TOOLKIT_SHA256_HEX_LENGTH;i++)
        if (!isxdigit((unsigned char)s[i])) return 0;
    return 1;
}

static int copy_value(char *dst, size_t cap, const char *src, size_t len)
{
    if (!len || len >= cap) return 0;
    memcpy(dst, src, len); dst[len] = '\0'; return 1;
}

int toolkit_update_manifest_parse(const char *data, toolkit_update_manifest_t *out)
{
    char line[TOOLKIT_URL_MAX + 64];
    int seen_v=0, seen_fw=0, seen_url=0, seen_sha=0, seen_size=0;
    const char *p;
    if (!data || !out) return 0;
    memset(out, 0, sizeof(*out));
    p = data;
    while (*p) {
        size_t n=0; char *eq; const char *value;
        while (*p && *p!='\n' && n<sizeof(line)-1) line[n++]=*p++;
        if (*p=='\n') p++;
        if (*p=='\0' && n==0) break;
        line[n]='\0';
        if (n && line[n-1]=='\r') line[--n]='\0';
        if (!n || line[0]=='#') continue;
        eq=strchr(line,'='); if (!eq) return 0;
        *eq='\0'; value=eq+1;
        if (!strcmp(line,"version")) { if(seen_v++ || !copy_value(out->version,sizeof(out->version),value,strlen(value))) return 0; }
        else if (!strcmp(line,"minimum_firmware")) { if(seen_fw++ || !copy_value(out->minimum_firmware,sizeof(out->minimum_firmware),value,strlen(value))) return 0; }
        else if (!strcmp(line,"pkg_url")) { if(seen_url++ || !copy_value(out->pkg_url,sizeof(out->pkg_url),value,strlen(value))) return 0; }
        else if (!strcmp(line,"sha256")) { if(seen_sha++ || !copy_value(out->sha256,sizeof(out->sha256),value,strlen(value))) return 0; }
        else if (!strcmp(line,"size_bytes")) {
            char *end; unsigned long long z;
            if (seen_size++) return 0;
            z=strtoull(value,&end,10); if(end==value || *end) return 0;
            out->size_bytes=z;
        }
    }
    return seen_v==1 && seen_fw==1 && seen_url==1 && seen_sha==1 && seen_size==1 &&
           valid_version(out->version) && valid_version(out->minimum_firmware) &&
           !strncmp(out->pkg_url,"https://",8) && valid_sha(out->sha256) && out->size_bytes>0;
}

int toolkit_update_firmware_compatible(const char *console_firmware,
                                       const toolkit_update_manifest_t *manifest)
{
    int c;
    if (!manifest) return -1;
    c=toolkit_version_compare(console_firmware, manifest->minimum_firmware);
    return c == -2 || c < 0 ? -1 : 0;
}
