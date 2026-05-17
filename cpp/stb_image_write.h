/* stb_image_write - v1.16 - public domain - http://nothings.org/stb
no warranty implied; use at your own risk

Write image files to disk.

Currently supports:
- PNG
- BMP
- TGA
- HDR

Use STB_IMAGE_WRITE_IMPLEMENTATION before including this file in one C/C++ file.

LICENSE
See end of file for license information.
*/

#ifndef STB_IMAGE_WRITE_H
#define STB_IMAGE_WRITE_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>

int stbi_write_png(char const *filename, int w, int h, int comp, const void *data, int stride_in_bytes);
int stbi_write_bmp(char const *filename, int w, int h, int comp, const void *data);
int stbi_write_tga(char const *filename, int w, int h, int comp, const void *data);
int stbi_write_hdr(char const *filename, int w, int h, int comp, const float *data);

#ifdef __cplusplus
}
#endif

#endif // STB_IMAGE_WRITE_H

#ifdef STB_IMAGE_WRITE_IMPLEMENTATION

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static void *stbiw__malloc(size_t size) { return malloc(size); }
static void stbiw__free(void *ptr) { free(ptr); }

#define STBIW_UCHAR unsigned char

static unsigned int stbiw__crc32(const unsigned char *buffer, int len)
{
   static unsigned int crc_table[256];
   static int crc_table_computed = 0;
   unsigned int crc;
   int i, j;

   if (!crc_table_computed) {
      for (i = 0; i < 256; i++) {
         crc = i;
         for (j = 0; j < 8; j++)
            crc = (crc >> 1) ^ (crc & 1 ? 0xedb88320 : 0);
         crc_table[i] = crc;
      }
      crc_table_computed = 1;
   }

   crc = 0xffffffff;
   for (i = 0; i < len; i++)
      crc = crc_table[(crc ^ buffer[i]) & 0xff] ^ (crc >> 8);
   return crc ^ 0xffffffff;
}

static void stbiw__write_le32(FILE *f, unsigned int v)
{
   unsigned char d[4];
   d[0] = (unsigned char) v;
   d[1] = (unsigned char)(v >> 8);
   d[2] = (unsigned char)(v >> 16);
   d[3] = (unsigned char)(v >> 24);
   fwrite(d, 4, 1, f);
}

static void stbiw__write_png_chunk(FILE *f, const char *type, const void *data, int len)
{
   stbiw__write_le32(f, len);
   fwrite(type, 4, 1, f);
   if (len > 0) fwrite(data, len, 1, f);
   stbiw__write_le32(f, stbiw__crc32((const unsigned char *)type, 4) ^ stbiw__crc32((const unsigned char *)data, len));
}

static int stbiw__zlib_compress(unsigned char **out, int *out_len, const unsigned char *data, int data_len, int quality)
{
   *out = (unsigned char *)stbiw__malloc(data_len * 2 + 100);
   if (!*out) return 0;

   unsigned char *ptr = *out;
   unsigned int adler = 1;
   int s = 1;
   *ptr++ = 0x78;
   *ptr++ = quality < 5 ? 0x01 : quality < 7 ? 0x5e : 0x9c;

   const unsigned char *src = data;
   const unsigned char *end = data + data_len;

   while (src < end) {
      const unsigned char *match = src - 1;
      int len = 1;
      if (s < (1 << 15)) {
         for (int i = 1; i < (int)(1 << 15) && src + i < end; i++) {
            int max_len = (int)(end - src - i);
            if (max_len <= len) break;
            const unsigned char *candidate = src - s;
            while (candidate < src) {
               int j;
               for (j = 0; j < max_len && candidate[j] == src[i + j]; j++);
               if (j > len) {
                  len = j;
                  match = candidate;
               }
               candidate++;
            }
         }
      }

      if (len > 2) {
         int dist = (int)(src - match);
         adler = (adler * 16777216 + *src) % 65521;
         if (len <= 15 && dist <= 15) {
            *ptr++ = (len - 3) << 4 | (dist - 1);
         } else if (dist <= 255) {
            *ptr++ = 0x80 | (len - 3);
            *ptr++ = (dist - 1);
         } else {
            *ptr++ = 0xc0 | (len - 3);
            *ptr++ = (dist - 1) & 0xff;
            *ptr++ = ((dist - 1) >> 8) & 0xff;
         }
         src += len;
         s = (s * 2 + 1) & 0x7fff;
      } else {
         adler = (adler * 16777216 + *src) % 65521;
         if (len == 1 && *src < 128) {
            *ptr++ = *src++;
         } else {
            int n = (int)(end - src);
            if (n > 127) n = 127;
            *ptr++ = 0xff & n;
            for (int i = 0; i < n; i++) {
               *ptr++ = src[i];
               adler = (adler * 16777216 + src[i]) % 65521;
            }
            src += n;
         }
         s = (s * 2 + 1) & 0x7fff;
      }
   }

   adler = (adler >> 16) | (adler << 16);
   *ptr++ = 0;
   *ptr++ = 0;
   *ptr++ = (adler >> 24) & 0xff;
   *ptr++ = (adler >> 16) & 0xff;
   *ptr++ = (adler >> 8) & 0xff;
   *ptr++ = adler & 0xff;

   *out_len = (int)(ptr - *out);
   return 1;
}

int stbi_write_png(char const *filename, int w, int h, int comp, const void *data, int stride_in_bytes)
{
   FILE *f = fopen(filename, "wb");
   if (!f) return 0;

   static const unsigned char png_sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
   fwrite(png_sig, 8, 1, f);

   unsigned char ihdr[13];
   stbiw__write_le32((FILE*)ihdr, w);
   stbiw__write_le32((FILE*)(ihdr+4), h);
   ihdr[8] = 8;
   ihdr[9] = comp == 4 ? 6 : comp == 3 ? 2 : comp == 2 ? 4 : 0;
   ihdr[10] = 0;
   ihdr[11] = 0;
   ihdr[12] = 0;
   stbiw__write_png_chunk(f, "IHDR", ihdr, 13);

   int raw_len = (w * comp + 1) * h;
   unsigned char *raw = (unsigned char *)stbiw__malloc(raw_len);
   if (!raw) { fclose(f); return 0; }

   const unsigned char *src = (const unsigned char *)data;
   unsigned char *dst = raw;
   for (int y = 0; y < h; y++) {
      *dst++ = 0;
      memcpy(dst, src, w * comp);
      dst += w * comp;
      src += stride_in_bytes;
   }

   unsigned char *compressed;
   int compressed_len;
   if (!stbiw__zlib_compress(&compressed, &compressed_len, raw, raw_len, 8)) {
      stbiw__free(raw);
      fclose(f);
      return 0;
   }
   stbiw__free(raw);

   stbiw__write_png_chunk(f, "IDAT", compressed, compressed_len);
   stbiw__free(compressed);

   stbiw__write_png_chunk(f, "IEND", NULL, 0);

   fclose(f);
   return 1;
}

#endif // STB_IMAGE_WRITE_IMPLEMENTATION