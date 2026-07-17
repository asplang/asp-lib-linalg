#include <asp.h>
#include <math.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#include "lib-linalg-math.h"
#include "lib-linalg-malloc.h"
#include "lib-linalg-rotations.h"

ASP_LIB_API AspRunResult AspLib_rotate_vector
    (AspEngine *engine,
     AspDataEntry *v,
     AspDataEntry *rot,
     AspDataEntry **return_value)
{
    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_as_euler
    (AspEngine *engine,
     AspDataEntry *rot,
     AspDataEntry **return_value)
{
    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_as_matrix
    (AspEngine *engine,
     AspDataEntry *rot,
     AspDataEntry **return_value)
{
    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_as_quat
    (AspEngine *engine,
     AspDataEntry *rot,
     AspDataEntry **return_value)
{
    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_as_axisangle
    (AspEngine *engine,
     AspDataEntry *rot,
     AspDataEntry **return_value)
{
    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_compose_rotations
    (AspEngine *engine,
     AspDataEntry *rot1,
     AspDataEntry *rot2,
     AspDataEntry **return_value)
{
    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_quat_add
    (AspEngine *engine,
     AspDataEntry *quat1,
     AspDataEntry *quat2,
     AspDataEntry **return_value)
{
    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_quat_subtract
    (AspEngine *engine,
     AspDataEntry *quat1,
     AspDataEntry *quat2,
     AspDataEntry **return_value)
{
    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_quat_norm
    (AspEngine *engine,
     AspDataEntry *quat,
     AspDataEntry **return_value)
{
    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_quat_normalize
    (AspEngine *engine,
     AspDataEntry *quat,
     AspDataEntry **return_value)
{
    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_quat_conj
    (AspEngine *engine,
     AspDataEntry *quat,
     AspDataEntry **return_value)
{
    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_quat_compose
    (AspEngine *engine,
     AspDataEntry *quat1,
     AspDataEntry *quat2,
     AspDataEntry **return_value)
{
    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_quat_inv
    (AspEngine *engine,
     AspDataEntry *quat,
     AspDataEntry **return_value)
{
    return AspRunResult_OK;
}
