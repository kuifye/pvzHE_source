#include "pc_path.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <limits.h>
#endif

static char g_datadir[1024];

static void strip_trailing_slash(char *s) {
    size_t n = strlen(s);
    while (n > 1 && (s[n - 1] == '/' || s[n - 1] == '\\')) { s[n - 1] = 0; n--; }
}

/* Default data dir = <directory of executable>/data. */
static const char *default_datadir(void) {
#ifdef _WIN32
    char buf[1024];
    DWORD n = GetModuleFileNameA(NULL, buf, sizeof(buf));
    if (n) {
        char *slash = strrchr(buf, '\\');
        if (!slash) slash = strrchr(buf, '/');
        if (slash) *slash = 0;
        _snprintf(g_datadir, sizeof(g_datadir), "%s/data", buf);
        strip_trailing_slash(g_datadir);
        return g_datadir;
    }
#else
    char buf[PATH_MAX];
    ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    if (n > 0) {
        buf[n] = 0;
        char *slash = strrchr(buf, '/');
        if (slash) *slash = 0;
        snprintf(g_datadir, sizeof(g_datadir), "%s/data", buf);
        strip_trailing_slash(g_datadir);
        return g_datadir;
    }
#endif
    strcpy(g_datadir, "data");
    return g_datadir;
}

const char *pc_datadir(void) {
    const char *e = getenv("PVZ_DATA");
    if (e && *e) {
        strncpy(g_datadir, e, sizeof(g_datadir) - 1);
        g_datadir[sizeof(g_datadir) - 1] = 0;
        strip_trailing_slash(g_datadir);
        return g_datadir;
    }
    return default_datadir();
}

const char *pc_resolve_path(const char *in, char *out, size_t n) {
    const char *base = pc_datadir();
    if (!in || !*in) { if (n) out[0] = 0; return out; }
    if (strncmp(in, "app0:", 5) == 0) {
        snprintf(out, n, "%s/%s", base, in + 5);
        return out;
    }
    /* Vita data pack: ux0:data/PVZH/<x>  ->  <datadir>/<x> */
    if (strncmp(in, "ux0:data/PVZH/", 14) == 0) {
        snprintf(out, n, "%s/%s", base, in + 14);
        return out;
    }
    /* Unknown prefix: pass through unchanged. */
    strncpy(out, in, n);
    if (n) out[n - 1] = 0;
    return out;
}
