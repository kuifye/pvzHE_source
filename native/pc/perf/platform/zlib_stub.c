/* zlib_stub.c -- crc32 implementation compatible with zlib's crc32().
 * Only crc32() is provided; the game (zombie_sprite.c) uses it to checksum
 * sprite data. Polynomial 0xEDB88320 (reflected), same as zlib/PNG. */
#include <string.h>

static unsigned long crc_table[256];
static int crc_table_done = 0;

static void make_crc_table(void) {
    for (unsigned int n = 0; n < 256; n++) {
        unsigned long c = n;
        for (int k = 0; k < 8; k++)
            c = (c & 1) ? (0xEDB88320UL ^ (c >> 1)) : (c >> 1);
        crc_table[n] = c;
    }
    crc_table_done = 1;
}

unsigned long crc32(unsigned long crc, const unsigned char *buf, unsigned int len) {
    if (!crc_table_done) make_crc_table();
    unsigned long c = crc ^ 0xFFFFFFFFUL;
    if (buf)
        for (unsigned int i = 0; i < len; i++)
            c = crc_table[(c ^ buf[i]) & 0xff] ^ (c >> 8);
    return c ^ 0xFFFFFFFFUL;
}
