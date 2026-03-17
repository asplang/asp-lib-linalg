

#ifndef __ASP_LINALG_MALLOC_H__
#define __ASP_LINALG_MALLOC_H__

#include <stdlib.h>
#include <stdbool.h>

/* Type Definitions. */

/* Exported Functions */

void *mymalloc(size_t data_volume);
void myfree(void *data);

#endif
