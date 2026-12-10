#ifndef PVZ_PC_PATH_H
#define PVZ_PC_PATH_H
#include <stddef.h>

/* Data directory (ends without a trailing slash). Honors PVZ_DATA env var,
 * otherwise <exe_dir>/data. */
const char *pc_datadir(void);

/* Map a Vita-style path (app0:... / ux0:data/PVZH/...) onto the host data
 * directory. Writes the result into out (size n). Returns out, or NULL on
 * overflow. Paths without a known prefix are copied through unchanged. */
const char *pc_resolve_path(const char *in, char *out, size_t n);

/* Current SDL window size in device pixels (for mouse->game coord mapping). */
void pc_window_size(int *w, int *h);

#endif /* PVZ_PC_PATH_H */
