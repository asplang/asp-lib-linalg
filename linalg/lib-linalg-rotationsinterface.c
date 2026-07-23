#include <asp.h>
#include <math.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#include "lib-linalg-math.h"
#include "lib-linalg-malloc.h"
#include "lib-linalg-rotations.h"

/***********************************************/
/* Local structures and function declarations. */
/***********************************************/
typedef struct
{
    double x;
    double y;
    double z;
} euler_angles_t;

typedef struct
{
    double angle;
    double x;
    double y;
    double z;
} axis_angle_t;

typedef union Rotation_Data_tt
{
    quaternion_t quat;
    euler_angles_t euler;
    axis_angle_t axis_angle;
    asp_array_t *matrix;
} Rotation_Data_t;

typedef enum
{
    ROTATION_TYPE_NONE = -1
    ROTATION_TYPE_QUATERNION = 0,
    ROTATION_TYPE_EULER_ANGLES = 1,
    ROTATION_TYPE_AXIS_ANGLE = 2,
    ROTATION_TYPE_MATRIX = 3,
    ROTATION_TYPE_NUM_TYPES
} Rotation_Types;

typedef struct
{
    Rotation_Types type;
    Rotation_Data_t data;
} Rotation_t;

static AspRunResult Parse_Rotation(AspEngine *engine, AspDataEntry *rot, Rotation_t *c_rot);


/***********************************************/
/*            Function Definitions             */
/***********************************************/

static AspRunResult Parse_Rotation(AspEngine *engine, AspDataEntry *rot, Rotation_t *c_rot)
{
    if (rot == NULL || c_rot == NULL)
    {
        /* Check if the data entry or the output location is NULL. */
        return AspRunResult_Application;
    }

    /* Check if the dataentry holds:
       - A tuple with 4 numbers -> this is a quaternion
       - A 2-tuple holding 1 number and another 3-tuple -> this is axis_angle (angle, (axis_x, axis_y, axis_z))
       - A 3-tuple holding 3 euler angles in ZYX order
       - An AppPointerObject with an AspArray of shape 3x3 -> this is a rotation matrix
    */
    if (AspIsTuple(rot))
    {
        /* This may be a quaternion, an axis angle, or a set of euler angles. */
        int num_tuple_elements = 0;
        AspCount(engine, rot, &num_tuple_elements);
        if (num_tuple_elements == 4)
        {
            /* If all entries are numeric, this is a quaternion. */
            if (AspIsNumeric(AspElement(engine,rot,0)) && AspIsNumeric(AspElement(engine,rot,1)) && AspIsNumeric(AspElement(engine,rot,2)) && AspIsNumeric(AspElement(engine,rot,3)))
            {
                c_rot->type = ROTATION_TYPE_QUATERNION;
                if (!AspFloatValue(AspElement(engine,rot,0), &c_rot->data.quat.r))
                {
                    return AspRunResult_UnexpectedType;
                }
                if (!AspFloatValue(AspElement(engine,rot,1), &c_rot->data.quat.i))
                {
                    return AspRunResult_UnexpectedType;
                }
                if (!AspFloatValue(AspElement(engine,rot,2), &c_rot->data.quat.j))
                {
                    return AspRunResult_UnexpectedType;
                }
                if (!AspFloatValue(AspElement(engine,rot,3), &c_rot->data.quat.k))
                {
                    return AspRunResult_UnexpectedType;
                }
            }
            else
            {
                /* This is not a valid rotation representation. */
                return AspRunResult_UnexpectedType;
            }
        }
        else if (num_tuple_elements == 3)
        {
            /* If all entries are numeric, this is a set of euler angles. */
            if (AspIsNumeric(AspElement(engine,rot,0)) && AspIsNumeric(AspElement(engine,rot,1)) && AspIsNumeric(AspElement(engine,rot,2)))
            {
                c_rot->type = ROTATION_TYPE_EULER_ANGLES;
                if (!AspFloatValue(AspElement(engine,rot,0), &c_rot->data.euler.x))
                {
                    return AspRunResult_UnexpectedType;
                }
                if (!AspFloatValue(AspElement(engine,rot,1), &c_rot->data.euler.y))
                {
                    return AspRunResult_UnexpectedType;
                }
                if (!AspFloatValue(AspElement(engine,rot,2), &c_rot->data.euler.z))
                {
                    return AspRunResult_UnexpectedType;
                }
            }
            else
            {
                /* This is not a valid rotation representation. */
                return AspRunResult_UnexpectedType;
            }
        }
        else if (num_tuple_elements == 2)
        {
            /* If the first element is numeric, and the second element is a 3-tuple of numerics, this is an axis_angle. */
            if (AspElement(engine,rot,0) && AspIsTuple(AspElement(engine,rot,1)))
            {
                int num_axis_elems = 0;
                AspCount(engine, AspElement(engine,rot,1), &num_axis_elems);
                if (num_axis_elems == 3)
                {
                    if (AspIsNumeric(AspElement(engine,AspElement(engine,rot,1),0)) && AspIsNumeric(AspElement(engine,AspElement(engine,rot,1),1)) && AspIsNumeric(AspElement(engine,AspElement(engine,rot,1),2)))
                    {
                        c_rot->type = ROTATION_TYPE_AXIS_ANGLE;
                        if (!AspFloatValue(AspElement(engine,rot,0), &c_rot->data.axis_angle.angle))
                        {
                            return AspRunResult_UnexpectedType;
                        }
                        if (!AspFloatValue(AspElement(engine,AspElement(engine,rot,1),0), &c_rot->data.axis_angle.x))
                        {
                            return AspRunResult_UnexpectedType;
                        }
                        if (!AspFloatValue(AspElement(engine,AspElement(engine,rot,1),1), &c_rot->data.axis_angle.y))
                        {
                            return AspRunResult_UnexpectedType;
                        }
                        if (!AspFloatValue(AspElement(engine,AspElement(engine,rot,1),2), &c_rot->data.axis_angle.z))
                        {
                            return AspRunResult_UnexpectedType;
                        }
                    }
                    else
                    {
                        /* This is not a valid rotation representation. */
                        return AspRunResult_UnexpectedType;
                    }
                }
                else
                {
                    /* This is not a valid rotation representation. */
                    return AspRunResult_UnexpectedType;
                }
            }
            else
            {
                /* This is not a valid rotation representation. */
                return AspRunResult_UnexpectedType;
            }
        }
        else
        {
            /* This is not a valid rotation representation. */
            return AspRunResult_UnexpectedType;
        }
    }
    else if (AspIsAppPointerObject(rot))
    {
        /* Check if this is a valid rotation matrix. */
        int16_t appType = 0;
        if (!AspAppPointerObjectValues(engine, rot, &appType, (void **)&c_rot->data.matrix))
        {
            return AspRunResult_UnexpectedType;
        }

        if (appType != TYPE_ARRAY ||
            c_rot->data.matrix->row_count != 3 ||
            c_rot->data.matrix->column_count != 3)
        {
            /* Check that it is a 3x3 matrix, but currently not checking that the matrix is a valid orthonormal matrix. */
            return AspRunResult_Application;
        }

        c_rot->type = ROTATION_TYPE_MATRIX;

    }
    else
    {
        /* This is not a valid rotation representation. */
        return AspRunResult_UnexpectedType;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_rotate_vector
    (AspEngine *engine,
     AspDataEntry *v,
     AspDataEntry *rot,
     AspDataEntry **return_value)
{
    /* Parse the rotation */
    Rotation_t rotation_parsed;
    AspRunResult parse_result = Parse_Rotation(engine, rot, &rotation_parsed);
    if (parse_result != AspRunResult_OK)
    {
        return parse_result;
    }

    /* Parse the vector */
    if (AspIsAppPointerObject(v))
    {
        /* Check if this is a valid rotation matrix. */
        int16_t appType = 0;
        asp_array_t *vector;
        if (!AspAppPointerObjectValues(engine, v, &appType, (void **)&vector))
        {
            return AspRunResult_UnexpectedType;
        }

        if (appType != TYPE_ARRAY ||
            vector->row_count != 3 ||
            (vector->column_count != 1 && vector->column_count != 0))
        {
            /* Check that it is a 3x3 matrix, but currently not checking that the matrix is a valid orthonormal matrix. */
            return AspRunResult_Application;
        }
    }
    else
    {
        /* This is not a valid rotation representation. */
        return AspRunResult_UnexpectedType;
    }

    /* Based on the rotation type, compute the rotated vector and return the result. */
    asp_array_t *rotated_vector;
    if (rotation_parsed.type = ROTATION_TYPE_QUATERNION)
    {
        if (!quaternion_rotate_vector(rotation_parsed.data.quat, vector, &rotated_vector))
        {
            /* Failed to rotate the vector. */
            return AspRunResult_Application;
        }
    }
    else if (rotation_parsed.type = ROTATION_TYPE_EULER_ANGLES)
    {
        if (!euler_rotate_vector(rotation_parsed.data.euler.x,rotation_parsed.data.euler.y,rotation_parsed.data.euler.z, vector, &rotated_vector))
        {
            /* Failed to rotate the vector. */
            return AspRunResult_Application;
        }
    }
    else if (rotation_parsed.type = ROTATION_TYPE_AXIS_ANGLE)
    {
        if (!axis_angle_rotate_vector(rotation_parsed.data.axis_angle.angle, rotation_parsed.data.axis_angle.x, rotation_parsed.data.axis_angle.y, rotation_parsed.data.axis_angle.z, vector, &rotated_vector))
        {
            /* Failed to rotate the vector. */
            return AspRunResult_Application;
        }
    }
    else if (rotation_parsed.type = ROTATION_TYPE_MATRIX)
    {
        if (!matrix_rotate_vector(rotation_parsed.data.matrix, vector, &rotated_vector))
        {
            /* Failed to rotate the vector. */
            return AspRunResult_Application;
        }
    }
    else
    {
        return AspRunResult_Application;
    }

    /* Return the rotated vector. */
    *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, rotated_vector, linalg_destructor);
    if (*return_value == NULL)
    {
        myfree(rotated_vector);
        return AspRunResult_OutOfDataMemory;
    }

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
