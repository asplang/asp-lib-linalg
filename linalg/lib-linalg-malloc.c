#include <stdlib.h>
#include <asp.h>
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

/*
 *
 */
void linalg_destructor(AspEngine *engine, int16_t appType, void * value)
{
    switch (appType)
    {
        case TYPE_ARRAY:
            myfree(value);
            break;
        default:
            /* Unknown type, don't attempt to free it. */
            break;
    }
}
