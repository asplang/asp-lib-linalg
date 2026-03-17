#include <stdlib.h>
#include "lib-linalg-malloc.h"

/*
 *
 */
void *mymalloc(size_t data_volume)
{
    return malloc(data_volume);
}

/*
 *
 */
void myfree(void *data)
{
    free(data);
}
