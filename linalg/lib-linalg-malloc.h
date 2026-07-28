

#ifndef __ASP_LINALG_MALLOC_H__
#define __ASP_LINALG_MALLOC_H__

#include <stdlib.h>
#include <stdbool.h>
#include <asp.h>

/* Type Definitions. */
typedef enum
{
    TYPE_ARRAY = 0, //Type value for array data types
} asp_linalg_data_types;

/* Exported Functions */

void *mymalloc(size_t data_volume);
void myfree(void *data);
void linalg_destructor(AspEngine *engine, int16_t appType, void * value);

#endif
