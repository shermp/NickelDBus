#include <cstddef>
#include <cstdlib>
#include <sys/stat.h>

#include <NickelHook.h>

#include "NDBDbus.h"
#include "util.h"

static const char ndb_version_file[] = "/mnt/onboard/.adds/nickeldbus";
static const char ndb_uninstall_flag[] = "/mnt/onboard/.adds/nickeldbus_uninstall";
static const char ndb_qndb_bin[] = "/usr/bin/qndb";
static const char ndb_version_str[] = NH_VERSION;

NDB::NDBDbus *ndb;

static int ndb_init() {
    NDB::initEmbeddedResources();

    ndb = new NDB::NDBDbus(nullptr);
    if (!ndb->initSucceeded) {
        delete ndb;
        ndb = nullptr;
        return -1;
    }

    // Ensure that the user visible version file has the correct
    // version number.
    mkdir("/mnt/onboard/.adds", 0755);
    if (FILE *f = fopen(ndb_version_file, "w")) {
        nh_log("(init) Writing version to %s", ndb_version_file);
        fwrite(ndb_version_str, sizeof(ndb_version_str) - 1, 1, f);
        fwrite("\n", sizeof(char), 1, f);
        fclose(f);
    } else {
        nh_log("(init) Failed to open %s with error %m", ndb_version_file);
    }

    NDB::installEmbeddedResource(":/ndb/qndb", ndb_qndb_bin, 0755);

    ndb->connectSignals();
    return 0;
}

static bool ndb_uninstall() {
    nh_delete_file(ndb_qndb_bin);
    nh_delete_file("/etc/dbus-1/system.d/com-github-shermp-nickeldbus.conf");
    nh_delete_file(ndb_version_file);
    nh_delete_file("/usr/local/nickeldbus/ndb_stylesheet.qss");
    nh_delete_dir("/usr/local/nickeldbus");
    return true;
}

static struct nh_info NickelDBusInfo = {
    .name            = "NickelDBus",
    .desc            = "Observe and control Nickel over D-Bus",
    .uninstall_flag  = ndb_uninstall_flag,
    .uninstall_xflag = NULL,
    .failsafe_delay  = 3,
};

static struct nh_hook NickelDBusHook[] = {
    {0},
};

static struct nh_dlsym NickelDBusDlsym[] = {
    {0},
};

NickelHook(
    .init  = ndb_init,
    .info  = &NickelDBusInfo,
    .hook  = NickelDBusHook,
    .dlsym = NickelDBusDlsym,
    .uninstall = ndb_uninstall,
)
