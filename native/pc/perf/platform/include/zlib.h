#ifndef ZLIB_H_STUB
#define ZLIB_H_STUB
/* Minimal zlib stub for the PC port: the only zlib symbol the unmodified
 * game source uses is crc32() (zombie_sprite.c computes a data CRC). The
 * implementation in zlib_stub.c uses zlib's standard CRC-32 polynomial, so
 * the result is bit-identical to the real zlib crc32(). */
typedef unsigned char  Byte;
typedef Byte          *Bytef;
typedef unsigned int   uInt;
typedef unsigned long  uLong;
#define Z_NULL 0
unsigned long crc32(unsigned long crc, const unsigned char *buf, unsigned int len);
#endif /* ZLIB_H_STUB */
