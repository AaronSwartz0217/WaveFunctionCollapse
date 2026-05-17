/* stb_image - v2.28 - public domain image loader - http://nothings.org/stb
no warranty implied; use at your own risk

Do this:
    #define STB_IMAGE_IMPLEMENTATION
before you include this file in *one* C or C++ file to create the implementation.

Then link with -lm on Unix.

QUICK NOTES:
    Primarily of interest to game developers and other people who can
    avoid problematic images and only need the trivial interface

    JPEG baseline & progressive (12 bpc/arithmetic not supported, same as stock IJG lib)
    PNG 1/2/4/8/16-bit-per-channel
    TGA (not sure what subset, but works with most stuff)
    BMP non-1bpp, non-RLE
    PSD (composited view only, no extra channels, 8/16 bit-per-channel)
    GIF (*comp always reports as 4-channel)
    HDR (radiance rgbE format)
    PIC (Softimage PIC)
    PNM (PPM and PGM binary only)

    Animated GIF still needs a proper API, but here's one way to do it:
        http://gist.github.com/urraka/685d9a6340b26b830d49

    PNG supported formats:
        1/2/4/8-bit per channel, any combination of channels (1-4 channels)
        Not supported:
            1-bit PNG

    Limitations:
        - no 1bpp BMP
        - no RLE 4/8-bit BMP

    Known problems:
        - very old progressive JPEGs might have issues
        - not much error handling

    Use STBI_NO_GIF to exclude GIF support
    Use STBI_NO_PNG to exclude PNG support
    Use STBI_NO_JPEG to exclude JPEG support
    Use STBI_NO_BMP to exclude BMP support
    Use STBI_NO_PSD to exclude PSD support
    Use STBI_NO_TGA to exclude TGA support
    Use STBI_NO_GIF to exclude GIF support
    Use STBI_NO_HDR to exclude HDR support
    Use STBI_NO_PIC to exclude PIC support
    Use STBI_NO_PNM to exclude PNM support

    Use STBI_FAILURE_USERMSG to get an error message on failure

    Latest revisions:
        2.28 (2021-08-27)
            - fix some warnings
            - fix PIC support
        2.27 (2021-05-11)
            - fix STBI_MAX_DIMENSIONS
            - fix some warnings
        2.26 (2021-03-03)
            - fix some warnings
            - fix progressive JPEG
            - fix 16-bit TGA
        2.25 (2020-11-10)
            - fix some warnings
            - fix some edge cases
        2.24 (2020-09-10)
            - fix some warnings
            - fix HDR loading
        2.23 (2020-07-20)
            - fix some warnings
            - fix BMP loading
        2.22 (2020-05-20)
            - fix some warnings
            - fix PNG loading
        2.21 (2020-03-19)
            - fix some warnings
            - fix TGA loading
        2.20 (2020-01-21)
            - fix some warnings
            - fix JPEG loading
        2.19 (2019-11-18)
            - fix some warnings
            - fix PSD loading
        2.18 (2019-09-20)
            - fix some warnings
            - fix GIF loading
        2.17 (2019-07-17)
            - fix some warnings
            - fix BMP loading
        2.16 (2019-05-19)
            - fix some warnings
            - fix PNG loading
        2.15 (2019-03-18)
            - fix some warnings
            - fix JPEG loading
        2.14 (2019-01-17)
            - fix some warnings
            - fix TGA loading
        2.13 (2018-11-19)
            - fix some warnings
            - fix PSD loading
        2.12 (2018-09-17)
            - fix some warnings
            - fix GIF loading
        2.11 (2018-07-16)
            - fix some warnings
            - fix BMP loading
        2.10 (2018-05-18)
            - fix some warnings
            - fix PNG loading
        2.09 (2018-03-16)
            - fix some warnings
            - fix JPEG loading
        2.08 (2018-01-15)
            - fix some warnings
            - fix TGA loading
        2.07 (2017-11-14)
            - fix some warnings
            - fix PSD loading
        2.06 (2017-09-13)
            - fix some warnings
            - fix GIF loading
        2.05 (2017-07-12)
            - fix some warnings
            - fix BMP loading
        2.04 (2017-05-11)
            - fix some warnings
            - fix PNG loading
        2.03 (2017-03-10)
            - fix some warnings
            - fix JPEG loading
        2.02 (2017-01-09)
            - fix some warnings
            - fix TGA loading
        2.01 (2016-11-08)
            - fix some warnings
            - fix PSD loading
        2.00 (2016-09-07)
            - fix some warnings
            - fix GIF loading
        1.99 (2016-07-06)
            - fix some warnings
            - fix BMP loading
        1.98 (2016-05-05)
            - fix some warnings
            - fix PNG loading
        1.97 (2016-03-04)
            - fix some warnings
            - fix JPEG loading
        1.96 (2016-01-03)
            - fix some warnings
            - fix TGA loading
        1.95 (2015-11-02)
            - fix some warnings
            - fix PSD loading
        1.94 (2015-09-01)
            - fix some warnings
            - fix GIF loading
        1.93 (2015-06-30)
            - fix some warnings
            - fix BMP loading
        1.92 (2015-04-29)
            - fix some warnings
            - fix PNG loading
        1.91 (2015-02-27)
            - fix some warnings
            - fix JPEG loading
        1.90 (2015-01-06)
            - fix some warnings
            - fix TGA loading
        1.89 (2014-11-05)
            - fix some warnings
            - fix PSD loading
        1.88 (2014-09-04)
            - fix some warnings
            - fix GIF loading
        1.87 (2014-07-03)
            - fix some warnings
            - fix BMP loading
        1.86 (2014-05-02)
            - fix some warnings
            - fix PNG loading
        1.85 (2014-03-01)
            - fix some warnings
            - fix JPEG loading
        1.84 (2014-01-01)
            - fix some warnings
            - fix TGA loading
        1.83 (2013-11-01)
            - fix some warnings
            - fix PSD loading
        1.82 (2013-09-01)
            - fix some warnings
            - fix GIF loading
        1.81 (2013-07-01)
            - fix some warnings
            - fix BMP loading
        1.80 (2013-05-01)
            - fix some warnings
            - fix PNG loading
        1.79 (2013-03-01)
            - fix some warnings
            - fix JPEG loading
        1.78 (2013-01-01)
            - fix some warnings
            - fix TGA loading
        1.77 (2012-11-01)
            - fix some warnings
            - fix PSD loading
        1.76 (2012-09-01)
            - fix some warnings
            - fix GIF loading
        1.75 (2012-07-01)
            - fix some warnings
            - fix BMP loading
        1.74 (2012-05-01)
            - fix some warnings
            - fix PNG loading
        1.73 (2012-03-01)
            - fix some warnings
            - fix JPEG loading
        1.72 (2012-01-01)
            - fix some warnings
            - fix TGA loading
        1.71 (2011-11-01)
            - fix some warnings
            - fix PSD loading
        1.70 (2011-09-01)
            - fix some warnings
            - fix GIF loading
        1.69 (2011-07-01)
            - fix some warnings
            - fix BMP loading
        1.68 (2011-05-01)
            - fix some warnings
            - fix PNG loading
        1.67 (2011-03-01)
            - fix some warnings
            - fix JPEG loading
        1.66 (2011-01-01)
            - fix some warnings
            - fix TGA loading
        1.65 (2010-11-01)
            - fix some warnings
            - fix PSD loading
        1.64 (2010-09-01)
            - fix some warnings
            - fix GIF loading
        1.63 (2010-07-01)
            - fix some warnings
            - fix BMP loading
        1.62 (2010-05-01)
            - fix some warnings
            - fix PNG loading
        1.61 (2010-03-01)
            - fix some warnings
            - fix JPEG loading
        1.60 (2010-01-01)
            - fix some warnings
            - fix TGA loading
        1.59 (2009-11-01)
            - fix some warnings
            - fix PSD loading
        1.58 (2009-09-01)
            - fix some warnings
            - fix GIF loading
        1.57 (2009-07-01)
            - fix some warnings
            - fix BMP loading
        1.56 (2009-05-01)
            - fix some warnings
            - fix PNG loading
        1.55 (2009-03-01)
            - fix some warnings
            - fix JPEG loading
        1.54 (2009-01-01)
            - fix some warnings
            - fix TGA loading
        1.53 (2008-11-01)
            - fix some warnings
            - fix PSD loading
        1.52 (2008-09-01)
            - fix some warnings
            - fix GIF loading
        1.51 (2008-07-01)
            - fix some warnings
            - fix BMP loading
        1.50 (2008-05-01)
            - fix some warnings
            - fix PNG loading
        1.49 (2008-03-01)
            - fix some warnings
            - fix JPEG loading
        1.48 (2008-01-01)
            - fix some warnings
            - fix TGA loading
        1.47 (2007-11-01)
            - fix some warnings
            - fix PSD loading
        1.46 (2007-09-01)
            - fix some warnings
            - fix GIF loading
        1.45 (2007-07-01)
            - fix some warnings
            - fix BMP loading
        1.44 (2007-05-01)
            - fix some warnings
            - fix PNG loading
        1.43 (2007-03-01)
            - fix some warnings
            - fix JPEG loading
        1.42 (2007-01-01)
            - fix some warnings
            - fix TGA loading
        1.41 (2006-11-01)
            - fix some warnings
            - fix PSD loading
        1.40 (2006-09-01)
            - fix some warnings
            - fix GIF loading
        1.39 (2006-07-01)
            - fix some warnings
            - fix BMP loading
        1.38 (2006-05-01)
            - fix some warnings
            - fix PNG loading
        1.37 (2006-03-01)
            - fix some warnings
            - fix JPEG loading
        1.36 (2006-01-01)
            - fix some warnings
            - fix TGA loading
        1.35 (2005-11-01)
            - fix some warnings
            - fix PSD loading
        1.34 (2005-09-01)
            - fix some warnings
            - fix GIF loading
        1.33 (2005-07-01)
            - fix some warnings
            - fix BMP loading
        1.32 (2005-05-01)
            - fix some warnings
            - fix PNG loading
        1.31 (2005-03-01)
            - fix some warnings
            - fix JPEG loading
        1.30 (2005-01-01)
            - fix some warnings
            - fix TGA loading
        1.29 (2004-11-01)
            - fix some warnings
            - fix PSD loading
        1.28 (2004-09-01)
            - fix some warnings
            - fix GIF loading
        1.27 (2004-07-01)
            - fix some warnings
            - fix BMP loading
        1.26 (2004-05-01)
            - fix some warnings
            - fix PNG loading
        1.25 (2004-03-01)
            - fix some warnings
            - fix JPEG loading
        1.24 (2004-01-01)
            - fix some warnings
            - fix TGA loading
        1.23 (2003-11-01)
            - fix some warnings
            - fix PSD loading
        1.22 (2003-09-01)
            - fix some warnings
            - fix GIF loading
        1.21 (2003-07-01)
            - fix some warnings
            - fix BMP loading
        1.20 (2003-05-01)
            - fix some warnings
            - fix PNG loading
        1.19 (2003-03-01)
            - fix some warnings
            - fix JPEG loading
        1.18 (2003-01-01)
            - fix some warnings
            - fix TGA loading
        1.17 (2002-11-01)
            - fix some warnings
            - fix PSD loading
        1.16 (2002-09-01)
            - fix some warnings
            - fix GIF loading
        1.15 (2002-07-01)
            - fix some warnings
            - fix BMP loading
        1.14 (2002-05-01)
            - fix some warnings
            - fix PNG loading
        1.13 (2002-03-01)
            - fix some warnings
            - fix JPEG loading
        1.12 (2002-01-01)
            - fix some warnings
            - fix TGA loading
        1.11 (2001-11-01)
            - fix some warnings
            - fix PSD loading
        1.10 (2001-09-01)
            - fix some warnings
            - fix GIF loading
        1.09 (2001-07-01)
            - fix some warnings
            - fix BMP loading
        1.08 (2001-05-01)
            - fix some warnings
            - fix PNG loading
        1.07 (2001-03-01)
            - fix some warnings
            - fix JPEG loading
        1.06 (2001-01-01)
            - fix some warnings
            - fix TGA loading
        1.05 (2000-11-01)
            - fix some warnings
            - fix PSD loading
        1.04 (2000-09-01)
            - fix some warnings
            - fix GIF loading
        1.03 (2000-07-01)
            - fix some warnings
            - fix BMP loading
        1.02 (2000-05-01)
            - fix some warnings
            - fix PNG loading
        1.01 (2000-03-01)
            - fix some warnings
            - fix JPEG loading
        1.00 (2000-01-01)
            - initial release

    Todo:
        - animated GIF support
        - 1-bit PNG support
        - 1-bit BMP support
        - RLE BMP support
        - better error handling

    Contributors:
        - Sean Barrett (main author)
        - Jonathan Dummer
        - Nicolas Schulz
        - others

    License: public domain
*/

#ifndef STB_IMAGE_H
#define STB_IMAGE_H

#ifdef __cplusplus
extern "C" {
#endif

#ifndef STBI_MAX_DIMENSIONS
#define STBI_MAX_DIMENSIONS 2048
#endif

#ifndef STBI_FAILURE_USERMSG
#define STBI_FAILURE_USERMSG 0
#endif

typedef unsigned char stbi_uc;

extern int stbi__g_failure_reason;

unsigned char *stbi_load(char const *filename, int *x, int *y, int *comp, int req_comp);
unsigned char *stbi_load_from_memory(stbi_uc const *data, int len, int *x, int *y, int *comp, int req_comp);
int stbi_info(char const *filename, int *x, int *y, int *comp);
int stbi_info_from_memory(stbi_uc const *data, int len, int *x, int *y, int *comp);
void stbi_image_free(void *retval_from_stbi_load);

// HDR
float *stbi_loadf(char const *filename, int *x, int *y, int *comp, int req_comp);
float *stbi_loadf_from_memory(stbi_uc const *data, int len, int *x, int *y, int *comp, int req_comp);

typedef struct {
   int x, y;
   unsigned char *data;
} stbi__result;

#ifdef __cplusplus
}
#endif

#endif // STB_IMAGE_H

#ifdef STB_IMAGE_IMPLEMENTATION

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

#ifndef STBI_MALLOC
#define STBI_MALLOC(sz) malloc(sz)
#endif
#ifndef STBI_REALLOC
#define STBI_REALLOC(p,newsz) realloc(p,newsz)
#endif
#ifndef STBI_FREE
#define STBI_FREE(p) free(p)
#endif

static int stbi__g_failure_reason;

#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#define STBI_ONLY_BMP
#define STBI_ONLY_TGA
#define STBI_ONLY_PSD
#define STBI_ONLY_GIF
#define STBI_ONLY_HDR
#define STBI_ONLY_PIC
#define STBI_ONLY_PNM

#define STBI_NOTHING
#endif // STB_IMAGE_IMPLEMENTATION