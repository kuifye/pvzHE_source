#ifndef ANIMATION_DATA_PATH_H
#define ANIMATION_DATA_PATH_H
#include <stddef.h>
/* Prefer the separately installed data pack, with embedded assets as fallback. */
int animation_data_path(char *out, size_t capacity, const char *relative);
#endif
