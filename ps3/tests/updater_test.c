#include <assert.h>
#include <string.h>
#include "../src/updater/updater.h"
int main(void) {
    toolkit_update_manifest_t m;
    const char *ok =
      "version=1.2.0\nminimum_firmware=4.90\npkg_url=https://example.invalid/toolkit.pkg\n"
      "sha256=0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef\nsize_bytes=12345\n";
    assert(toolkit_version_compare("1.2.0","1.2.1")==-1);
    assert(toolkit_version_compare("1.10.0","1.9.9")==1);
    assert(toolkit_version_compare("1.2","1.2.0")==0);
    assert(toolkit_version_compare("x","1.0")==-2);
    assert(toolkit_update_manifest_parse(ok,&m));
    assert(toolkit_update_firmware_compatible("4.93",&m)==0);
    assert(toolkit_update_firmware_compatible("4.80",&m)==-1);
    assert(!toolkit_update_manifest_parse("version=1.0\npkg_url=http://bad\n",&m));
    return 0;
}