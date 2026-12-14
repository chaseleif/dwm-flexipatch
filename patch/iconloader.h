#include <limits.h>
#include <stdint.h>
#include <Imlib2.h>

static uint32_t prealpha(uint32_t p);
static void iconloader_free();
static Picture iconloader_loadfromfile(const char *path, unsigned int size, unsigned int *picw, unsigned int *pich);
static Picture drw_picture_create_resized(Drw *drw, char *src, unsigned int srcw, unsigned int srch, unsigned int dstw, unsigned int dsth);
