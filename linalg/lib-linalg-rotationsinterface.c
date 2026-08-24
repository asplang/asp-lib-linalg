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
    double t1;
    double t2;
    double t3;
    uint8_t seq[3];
    bool extrinsic;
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
    ROTATION_TYPE_NONE = -1,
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

static AspRunResult Parse_EulerSequence(AspEngine *engine, AspDataEntry *seq, uint8_t *seq_out, bool *extrinsic);
static AspRunResult Parse_Rotation(AspEngine *engine, AspDataEntry *rot, AspDataEntry *seq, Rotation_t *c_rot);
static AspRunResult Return_Rotation(AspEngine *engine, AspDataEntry **return_value, Rotation_t rot);

/***********************************************/
/*      Static Function Definitions            */
/***********************************************/
static AspRunResult Parse_EulerSequence(AspEngine *engine, AspDataEntry *seq, uint8_t *seq_out, bool *extrinsic)
{
    if (seq_out == NULL || extrinsic == NULL)
    {
        return AspRunResult_Application;
    }

    /* The sequence is a 3 character string, which if all values are caps it's an intrinsic rotation and if they're lower case it's extrinsic. */
    if (AspIsString(seq))
    {
        int32_t num_characters = 0;
        AspRunResult count_result = AspCount(engine, seq, &num_characters);
        if (count_result != AspRunResult_OK)
        {
            return count_result;
        }
        if (num_characters != 3)
        {
            return AspRunResult_UnexpectedType;
        }

        size_t num_chars = 0;
        char sequence_string[8] = {0};
        if (!AspStringValue(engine, seq, &num_chars, sequence_string, 0, sizeof(sequence_string)))
        {
            return AspRunResult_Application;
        }

        /* Start assuming the extrinsic value is false (all lower case values).
           If an upper case value is present, then we set this to true.*/
        *extrinsic = false;
        /* The characters can be x,y,z,X,Y,Z, they must either all be caps or none of them caps, and they must be different from the previous one */
        for (int chrnum = 0; chrnum < num_chars; chrnum++)
        {
            switch(sequence_string[chrnum])
            {
                case 'X':
                    if (*extrinsic == true)
                    {
                        return AspRunResult_Application;
                    }
                    seq_out[chrnum] = 1;
                    break;
                case 'Y':
                    if (*extrinsic == true)
                    {
                        return AspRunResult_Application;
                    }
                    seq_out[chrnum] = 2;
                    break;
                case 'Z':
                    if (*extrinsic == true)
                    {
                        return AspRunResult_Application;
                    }
                    seq_out[chrnum] = 3;
                    break;
                case 'x':
                    if (*extrinsic == false && chrnum > 0)
                    {
                        return AspRunResult_Application;
                    }
                    *extrinsic = true;
                    seq_out[chrnum] = 1;
                    break;
                case 'y':
                    if (*extrinsic == false && chrnum > 0)
                    {
                        return AspRunResult_Application;
                    }
                    *extrinsic = true;
                    seq_out[chrnum] = 2;
                    break;
                case 'z':
                    if (*extrinsic == false && chrnum > 0)
                    {
                        return AspRunResult_Application;
                    }
                    *extrinsic = true;
                    seq_out[chrnum] = 3;
                    break;
                default:
                    return AspRunResult_Application;
            }
            /* If the sequence has two of the same axis in a row flag an error. */
            if (chrnum > 0)
            {
                if (seq_out[chrnum - 1] == seq_out[chrnum])
                {
                    return AspRunResult_Application;
                }
            }
        }
    }
    else
    {
        return AspRunResult_UnexpectedType;
    }

    return AspRunResult_OK;
}

static AspRunResult Parse_Rotation(AspEngine *engine, AspDataEntry *rot, AspDataEntry *seq, Rotation_t *c_rot)
{
    if (rot == NULL || c_rot == NULL)
    {
        /* Check if the data entry or the output location is NULL. */
        return AspRunResult_Application;
    }

    /* Check if the dataentry holds:
       - A tuple with 4 numbers -> this is a quaternion
       - A 2-tuple holding 1 number and another 3-tuple -> this is axis_angle (angle, (axis_x, axis_y, axis_z))
       - A 3-tuple holding 3 euler angles with the order specified by the *seq variable. If seq is not populated or doesn't contain a valid sequence of 3 angles, then error out.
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
                if (!AspFloatValue(AspElement(engine,rot,0), &c_rot->data.euler.t1))
                {
                    return AspRunResult_UnexpectedType;
                }
                if (!AspFloatValue(AspElement(engine,rot,1), &c_rot->data.euler.t2))
                {
                    return AspRunResult_UnexpectedType;
                }
                if (!AspFloatValue(AspElement(engine,rot,2), &c_rot->data.euler.t3))
                {
                    return AspRunResult_UnexpectedType;
                }
            }
            else
            {
                /* This is not a valid rotation representation. */
                return AspRunResult_UnexpectedType;
            }

            /* Parse the sequence for the euler angles. */
            AspRunResult parse_seq_result = Parse_EulerSequence(engine, seq, c_rot->data.euler.seq, &c_rot->data.euler.extrinsic);
            if (parse_seq_result != AspRunResult_OK)
            {
                return parse_seq_result;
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

static AspRunResult Return_Rotation(AspEngine *engine, AspDataEntry **return_value, Rotation_t rot)
{
    if (engine == NULL || return_value == NULL)
    {
        return AspRunResult_Application;
    }

    switch (rot.type)
    {
        case ROTATION_TYPE_QUATERNION:
        {
            //Create a 4-tuple with r,i,j,k
            AspDataEntry *q_r = AspNewFloat(engine, rot.data.quat.r);
            AspDataEntry *q_i = AspNewFloat(engine, rot.data.quat.i);
            AspDataEntry *q_j = AspNewFloat(engine, rot.data.quat.j);
            AspDataEntry *q_k = AspNewFloat(engine, rot.data.quat.k);
            *return_value = AspNewTuple(engine);
            if (q_r == NULL || q_i == NULL || q_j == NULL || q_k == NULL ||
                *return_value == NULL ||
                !AspTupleAppend(engine, *return_value, q_r, true) ||
                !AspTupleAppend(engine, *return_value, q_i, true) ||
                !AspTupleAppend(engine, *return_value, q_j, true) ||
                !AspTupleAppend(engine, *return_value, q_k, true))
            {
                return AspRunResult_OutOfDataMemory;
            }
            break;
        }
        case ROTATION_TYPE_EULER_ANGLES:
        {
            //Create a 3-typle with euler parameters
            AspDataEntry *e_t1 = AspNewFloat(engine, rot.data.euler.t1);
            AspDataEntry *e_t2 = AspNewFloat(engine, rot.data.euler.t2);
            AspDataEntry *e_t3 = AspNewFloat(engine, rot.data.euler.t3);
            *return_value = AspNewTuple(engine);

            if (e_t1 == NULL || e_t2 == NULL || e_t3 == NULL ||
                *return_value == NULL ||
                !AspTupleAppend(engine, *return_value, e_t1, true) ||
                !AspTupleAppend(engine, *return_value, e_t2, true) ||
                !AspTupleAppend(engine, *return_value, e_t3, true))
            {
                return AspRunResult_OutOfDataMemory;
            }
            break;
        }
        case ROTATION_TYPE_AXIS_ANGLE:
        {
            //Create a 2-tuple with angle, and a 3-tuple with axis
            AspDataEntry *angle = AspNewFloat(engine, rot.data.axis_angle.angle);
            AspDataEntry *a_x = AspNewFloat(engine, rot.data.axis_angle.x);
            AspDataEntry *a_y = AspNewFloat(engine, rot.data.axis_angle.y);
            AspDataEntry *a_z = AspNewFloat(engine, rot.data.axis_angle.z);
            AspDataEntry *axis = AspNewTuple(engine);
            *return_value = AspNewTuple(engine);
            if (a_x == NULL || a_y == NULL || a_z == NULL || axis == NULL ||
                *return_value == NULL ||
                !AspTupleAppend(engine, axis, a_x, true) ||
                !AspTupleAppend(engine, axis, a_y, true) ||
                !AspTupleAppend(engine, axis, a_z, true) ||
                !AspTupleAppend(engine, *return_value, angle, true) ||
                !AspTupleAppend(engine, *return_value, axis, true))
            {
                return AspRunResult_OutOfDataMemory;
            }
            break;
        }
        case ROTATION_TYPE_MATRIX:
        {
            //Return an asp_array holding the rotation matrix
            *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, rot.data.matrix, linalg_destructor);
            if (*return_value == NULL)
            {
                myfree(rot.data.matrix);
                return AspRunResult_OutOfDataMemory;
            }
            break;
        }
        default:
            return AspRunResult_Application;
    }

    return AspRunResult_OK;
}

/***********************************************/
/*             Function Definitions            */
/***********************************************/

ASP_LIB_API AspRunResult AspLib_rotate_vector
    (AspEngine *engine,
     AspDataEntry *v,
     AspDataEntry *rot,
     AspDataEntry *seq,
     AspDataEntry **return_value)
{
    /* Parse the rotation */
    Rotation_t rotation_parsed = {0};
    AspRunResult parse_result = Parse_Rotation(engine, rot, seq, &rotation_parsed);
    if (parse_result != AspRunResult_OK)
    {
        return parse_result;
    }

    asp_array_t *vector;
    /* Parse the vector */
    if (AspIsAppPointerObject(v))
    {
        /* Check if this is a valid rotation matrix. */
        int16_t appType = 0;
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
    asp_array_t *rotated_vector = NULL;
    if (rotation_parsed.type == ROTATION_TYPE_QUATERNION)
    {
        if (!quaternion_rotate_vector(rotation_parsed.data.quat, vector, &rotated_vector))
        {
            /* Failed to rotate the vector. */
            return AspRunResult_Application;
        }
    }
    else if (rotation_parsed.type == ROTATION_TYPE_EULER_ANGLES)
    {
        if (!euler_rotate_vector(rotation_parsed.data.euler.t1, rotation_parsed.data.euler.t2, rotation_parsed.data.euler.t3, vector, rotation_parsed.data.euler.seq, rotation_parsed.data.euler.extrinsic, &rotated_vector))
        {
            /* Failed to rotate the vector. */
            return AspRunResult_Application;
        }
    }
    else if (rotation_parsed.type == ROTATION_TYPE_AXIS_ANGLE)
    {
        if (!axis_angle_rotate_vector(rotation_parsed.data.axis_angle.angle, rotation_parsed.data.axis_angle.x, rotation_parsed.data.axis_angle.y, rotation_parsed.data.axis_angle.z, vector, &rotated_vector))
        {
            /* Failed to rotate the vector. */
            return AspRunResult_Application;
        }
    }
    else if (rotation_parsed.type == ROTATION_TYPE_MATRIX)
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
        if (rotated_vector != NULL)
        {
            myfree(rotated_vector);
        }
        return AspRunResult_OutOfDataMemory;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_as_euler
    (AspEngine *engine,
     AspDataEntry *rot,
     AspDataEntry *seq_out,
     AspDataEntry *seq_in,
     AspDataEntry **return_value)
{
    //Identify the current type of rotation and return an euler_angle representation
    Rotation_t rotation_parsed = {0};
    AspRunResult parse_result = Parse_Rotation(engine, rot, seq_in, &rotation_parsed);
    if (parse_result != AspRunResult_OK)
    {
        return parse_result;
    }

    Rotation_t outputRotation = {0};
    outputRotation.type = ROTATION_TYPE_EULER_ANGLES;

    parse_result = Parse_EulerSequence(engine, seq_out, outputRotation.data.euler.seq, &outputRotation.data.euler.extrinsic);
    if (parse_result != AspRunResult_OK)
    {
        return parse_result;
    }

    bool conversion_result = false;
    quaternion_t temp_quat;
    switch (rotation_parsed.type)
    {
        case ROTATION_TYPE_QUATERNION:
            conversion_result = euler_from_quaternion(rotation_parsed.data.quat, &outputRotation.data.euler.t1, &outputRotation.data.euler.t2, &outputRotation.data.euler.t3, outputRotation.data.euler.seq, outputRotation.data.euler.extrinsic);
            break;
        case ROTATION_TYPE_EULER_ANGLES:
            conversion_result = quaternion_from_euler(rotation_parsed.data.euler.t1, rotation_parsed.data.euler.t2, rotation_parsed.data.euler.t3, &temp_quat, rotation_parsed.data.euler.seq, rotation_parsed.data.euler.extrinsic);
            conversion_result = conversion_result && euler_from_quaternion(temp_quat, &outputRotation.data.euler.t1, &outputRotation.data.euler.t2, &outputRotation.data.euler.t1, outputRotation.data.euler.seq, outputRotation.data.euler.extrinsic);
            break;
        case ROTATION_TYPE_AXIS_ANGLE:
            conversion_result = euler_from_axis_angle(rotation_parsed.data.axis_angle.angle, rotation_parsed.data.axis_angle.x, rotation_parsed.data.axis_angle.y, rotation_parsed.data.axis_angle.z, outputRotation.data.euler.seq, outputRotation.data.euler.extrinsic, &outputRotation.data.euler.t1, &outputRotation.data.euler.t2, &outputRotation.data.euler.t3);
            break;
        case ROTATION_TYPE_MATRIX:
            conversion_result = euler_from_rotation_matrix(rotation_parsed.data.matrix, &outputRotation.data.euler.t1, &outputRotation.data.euler.t2, &outputRotation.data.euler.t3, outputRotation.data.euler.seq, outputRotation.data.euler.extrinsic);
            break;
        default:
            return AspRunResult_Application;
    }
    if (!conversion_result)
    {
        return AspRunResult_Application;
    }

    parse_result = Return_Rotation(engine, return_value, outputRotation);
    if (parse_result != AspRunResult_OK)
    {
        return parse_result;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_as_matrix
    (AspEngine *engine,
     AspDataEntry *rot,
     AspDataEntry *seq,
     AspDataEntry **return_value)
{
    //Identify the current type of rotation and return a matrix representation
    Rotation_t rotation_parsed = {0};
    AspRunResult parse_result = Parse_Rotation(engine, rot, seq, &rotation_parsed);
    if (parse_result != AspRunResult_OK)
    {
        return parse_result;
    }

    Rotation_t outputRotation = {0};
    outputRotation.type = ROTATION_TYPE_MATRIX;

    bool conversion_result = false;
    switch (rotation_parsed.type)
    {
        case ROTATION_TYPE_QUATERNION:
            conversion_result = rotation_matrix_from_quaternion(rotation_parsed.data.quat, &outputRotation.data.matrix);
            break;
        case ROTATION_TYPE_EULER_ANGLES:
            conversion_result = rotation_matrix_from_euler(rotation_parsed.data.euler.t1, rotation_parsed.data.euler.t2, rotation_parsed.data.euler.t3, &outputRotation.data.matrix, rotation_parsed.data.euler.seq, rotation_parsed.data.euler.extrinsic);
            break;
        case ROTATION_TYPE_AXIS_ANGLE:
            conversion_result = rotation_matrix_from_axis_angle(rotation_parsed.data.axis_angle.angle, rotation_parsed.data.axis_angle.x, rotation_parsed.data.axis_angle.y, rotation_parsed.data.axis_angle.z, &outputRotation.data.matrix);
            break;
        case ROTATION_TYPE_MATRIX:
            conversion_result = true;
            outputRotation.data.matrix = rotation_parsed.data.matrix;
            break;
        default:
            return AspRunResult_Application;
    }
    if (!conversion_result)
    {
        if (outputRotation.data.matrix != NULL)
        {
            myfree(outputRotation.data.matrix);
        }
        return AspRunResult_Application;
    }

    parse_result = Return_Rotation(engine, return_value, outputRotation);
    if (parse_result != AspRunResult_OK)
    {
        if (outputRotation.data.matrix != NULL)
        {
            myfree(outputRotation.data.matrix);
        }
        return parse_result;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_as_quat
    (AspEngine *engine,
     AspDataEntry *rot,
     AspDataEntry *seq,
     AspDataEntry **return_value)
{
    //Identify the current type of rotation and return a quaternion representation
    Rotation_t rotation_parsed = {0};
    AspRunResult parse_result = Parse_Rotation(engine, rot, seq, &rotation_parsed);
    if (parse_result != AspRunResult_OK)
    {
        return parse_result;
    }

    Rotation_t outputRotation = {0};
    outputRotation.type = ROTATION_TYPE_QUATERNION;

    bool conversion_result = false;
    switch (rotation_parsed.type)
    {
        case ROTATION_TYPE_QUATERNION:
            conversion_result = true;
            outputRotation.data.quat.r = rotation_parsed.data.quat.r;
            outputRotation.data.quat.i = rotation_parsed.data.quat.i;
            outputRotation.data.quat.j = rotation_parsed.data.quat.j;
            outputRotation.data.quat.k = rotation_parsed.data.quat.k;
            break;
        case ROTATION_TYPE_EULER_ANGLES:
            conversion_result = quaternion_from_euler(rotation_parsed.data.euler.t1, rotation_parsed.data.euler.t2, rotation_parsed.data.euler.t3, &outputRotation.data.quat, rotation_parsed.data.euler.seq, rotation_parsed.data.euler.extrinsic);
            break;
        case ROTATION_TYPE_AXIS_ANGLE:
            conversion_result = quaternion_from_axis_angle(rotation_parsed.data.axis_angle.angle, rotation_parsed.data.axis_angle.x, rotation_parsed.data.axis_angle.y, rotation_parsed.data.axis_angle.z, &outputRotation.data.quat);
            break;
        case ROTATION_TYPE_MATRIX:
            conversion_result = quaternion_from_rotation_matrix(rotation_parsed.data.matrix, &outputRotation.data.quat);
            break;
        default:
            return AspRunResult_Application;
    }
    if (!conversion_result)
    {
        return AspRunResult_Application;
    }

    parse_result = Return_Rotation(engine, return_value, outputRotation);
    if (parse_result != AspRunResult_OK)
    {
        return parse_result;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_as_axisangle
    (AspEngine *engine,
     AspDataEntry *rot,
     AspDataEntry *seq,
     AspDataEntry **return_value)
{
    //Identify the current type of rotation and return an axis_angle representation
    Rotation_t rotation_parsed = {0};
    AspRunResult parse_result = Parse_Rotation(engine, rot, seq, &rotation_parsed);
    if (parse_result != AspRunResult_OK)
    {
        return parse_result;
    }

    Rotation_t outputRotation = {0};
    outputRotation.type = ROTATION_TYPE_AXIS_ANGLE;

    bool conversion_result = false;
    switch (rotation_parsed.type)
    {
        case ROTATION_TYPE_QUATERNION:
            conversion_result = axis_angle_from_quaternion(rotation_parsed.data.quat, &outputRotation.data.axis_angle.angle, &outputRotation.data.axis_angle.x, &outputRotation.data.axis_angle.y, &outputRotation.data.axis_angle.z);
            break;
        case ROTATION_TYPE_EULER_ANGLES:
            conversion_result = axis_angle_from_euler(rotation_parsed.data.euler.t1, rotation_parsed.data.euler.t2, rotation_parsed.data.euler.t3, rotation_parsed.data.euler.seq, rotation_parsed.data.euler.extrinsic, &outputRotation.data.axis_angle.angle, &outputRotation.data.axis_angle.x, &outputRotation.data.axis_angle.y, &outputRotation.data.axis_angle.z);
            break;
        case ROTATION_TYPE_AXIS_ANGLE:
            conversion_result = true;
            outputRotation.data.axis_angle.angle = rotation_parsed.data.axis_angle.angle;
            outputRotation.data.axis_angle.x = rotation_parsed.data.axis_angle.x;
            outputRotation.data.axis_angle.y = rotation_parsed.data.axis_angle.y;
            outputRotation.data.axis_angle.z = rotation_parsed.data.axis_angle.z;
            break;
        case ROTATION_TYPE_MATRIX:
            conversion_result = axis_angle_from_rotation_matrix(rotation_parsed.data.matrix, &outputRotation.data.axis_angle.angle, &outputRotation.data.axis_angle.x, &outputRotation.data.axis_angle.y, &outputRotation.data.axis_angle.z);
            break;
        default:
            return AspRunResult_Application;
    }
    if (!conversion_result)
    {
        return AspRunResult_Application;
    }

    parse_result = Return_Rotation(engine, return_value, outputRotation);
    if (parse_result != AspRunResult_OK)
    {
        return parse_result;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_compose_rotations
    (AspEngine *engine,
     AspDataEntry *rot1,
     AspDataEntry *rot2,
     AspDataEntry *seq1,
     AspDataEntry *seq2,
     AspDataEntry **return_value)
{
    //Parse the input rotations and compose them in the order rotation 1 then rotation 2
    Rotation_t rotation1_parsed = {0};
    AspRunResult parse_result = Parse_Rotation(engine, rot1, seq1, &rotation1_parsed);
    if (parse_result != AspRunResult_OK)
    {
        return parse_result;
    }
    Rotation_t rotation2_parsed = {0};
    parse_result = Parse_Rotation(engine, rot2, seq2, &rotation2_parsed);
    if (parse_result != AspRunResult_OK)
    {
        return parse_result;
    }

    Rotation_t outputRotation ={0};
    //If both are quaternions, compose
    //If both are matrices, compose
    //Else, convert both to quaternions and compose
    if (rotation1_parsed.type == ROTATION_TYPE_QUATERNION && rotation2_parsed.type == ROTATION_TYPE_QUATERNION)
    {
        outputRotation.type = ROTATION_TYPE_QUATERNION;
        outputRotation.data.quat = quaternion_product(rotation2_parsed.data.quat, rotation1_parsed.data.quat);
        outputRotation.data.quat = quaternion_normalize(outputRotation.data.quat);
    }
    else if (rotation1_parsed.type == ROTATION_TYPE_MATRIX && rotation2_parsed.type == ROTATION_TYPE_MATRIX)
    {
        outputRotation.type = ROTATION_TYPE_MATRIX;

        if (!asp_array_multiply(rotation2_parsed.data.matrix, rotation1_parsed.data.matrix, &outputRotation.data.matrix))
        {
            if (outputRotation.data.matrix != NULL)
            {
                myfree(outputRotation.data.matrix);
            }
            return AspRunResult_Application;
        }
    }
    else
    {
        bool conversion_result = false;
        Rotation_t first_rotation = {0};
        Rotation_t second_rotation = {0};
        first_rotation.type = ROTATION_TYPE_QUATERNION;
        second_rotation.type = ROTATION_TYPE_QUATERNION;
        switch(rotation1_parsed.type)
        {
            case ROTATION_TYPE_QUATERNION:
                conversion_result = true;
                first_rotation.data.quat = rotation1_parsed.data.quat;
                break;
            case ROTATION_TYPE_EULER_ANGLES:
                conversion_result = quaternion_from_euler(rotation1_parsed.data.euler.t1, rotation1_parsed.data.euler.t2, rotation1_parsed.data.euler.t3, &first_rotation.data.quat, rotation1_parsed.data.euler.seq, rotation1_parsed.data.euler.extrinsic);
                break;
            case ROTATION_TYPE_AXIS_ANGLE:
                conversion_result = quaternion_from_axis_angle(rotation1_parsed.data.axis_angle.angle, rotation1_parsed.data.axis_angle.x, rotation1_parsed.data.axis_angle.y, rotation1_parsed.data.axis_angle.z, &first_rotation.data.quat);
                break;
            case ROTATION_TYPE_MATRIX:
                conversion_result = quaternion_from_rotation_matrix(rotation1_parsed.data.matrix, &first_rotation.data.quat);
                break;
            default:
                return AspRunResult_Application;
        }
        if (!conversion_result)
        {
            return AspRunResult_Application;
        }

        switch(rotation2_parsed.type)
        {
            case ROTATION_TYPE_QUATERNION:
                conversion_result = true;
                second_rotation.data.quat = rotation2_parsed.data.quat;
                break;
            case ROTATION_TYPE_EULER_ANGLES:
                conversion_result = quaternion_from_euler(rotation2_parsed.data.euler.t1, rotation2_parsed.data.euler.t2, rotation2_parsed.data.euler.t3, &second_rotation.data.quat, rotation2_parsed.data.euler.seq, rotation2_parsed.data.euler.extrinsic);
                break;
            case ROTATION_TYPE_AXIS_ANGLE:
                conversion_result = quaternion_from_axis_angle(rotation2_parsed.data.axis_angle.angle, rotation2_parsed.data.axis_angle.x, rotation2_parsed.data.axis_angle.y, rotation2_parsed.data.axis_angle.z, &second_rotation.data.quat);
                break;
            case ROTATION_TYPE_MATRIX:
                conversion_result = quaternion_from_rotation_matrix(rotation2_parsed.data.matrix, &second_rotation.data.quat);
                break;
            default:
                return AspRunResult_Application;
        }
        if (!conversion_result)
        {
            return AspRunResult_Application;
        }

        outputRotation.type = ROTATION_TYPE_QUATERNION;
        outputRotation.data.quat = quaternion_product(second_rotation.data.quat, first_rotation.data.quat);
        outputRotation.data.quat = quaternion_normalize(outputRotation.data.quat);
    }

    parse_result = Return_Rotation(engine, return_value, outputRotation);
    if (parse_result != AspRunResult_OK)
    {
        if (outputRotation.data.matrix != NULL)
        {
            myfree(outputRotation.data.matrix);
        }
        return parse_result;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_quat_add
    (AspEngine *engine,
     AspDataEntry *quat1,
     AspDataEntry *quat2,
     AspDataEntry **return_value)
{
    //Ensure the two quaternions are 4 element tuples and then add them
    Rotation_t quaternion_1 = {0};
    AspRunResult parse_result = Parse_Rotation(engine, quat1, NULL, &quaternion_1);
    if (parse_result != AspRunResult_OK)
    {
        return parse_result;
    }
    Rotation_t quaternion_2 = {0};
    parse_result = Parse_Rotation(engine, quat2, NULL, &quaternion_2);
    if (parse_result != AspRunResult_OK)
    {
        return parse_result;
    }

    if (quaternion_1.type != ROTATION_TYPE_QUATERNION || quaternion_2.type != ROTATION_TYPE_QUATERNION)
    {
        return AspRunResult_Application;
    }

    Rotation_t outputRotation ={0};
    outputRotation.type = ROTATION_TYPE_QUATERNION;
    outputRotation.data.quat = quaternion_add(quaternion_1.data.quat, quaternion_2.data.quat);

    parse_result = Return_Rotation(engine, return_value, outputRotation);
    if (parse_result != AspRunResult_OK)
    {
        if (outputRotation.data.matrix != NULL)
        {
            myfree(outputRotation.data.matrix);
        }
        return parse_result;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_quat_subtract
    (AspEngine *engine,
     AspDataEntry *quat1,
     AspDataEntry *quat2,
     AspDataEntry **return_value)
{
    //Ensure the two quaternions are 4 element tuples and then subtract them
    Rotation_t quaternion_1 = {0};
    AspRunResult parse_result = Parse_Rotation(engine, quat1, NULL, &quaternion_1);
    if (parse_result != AspRunResult_OK)
    {
        return parse_result;
    }
    Rotation_t quaternion_2 = {0};
    parse_result = Parse_Rotation(engine, quat2, NULL, &quaternion_2);
    if (parse_result != AspRunResult_OK)
    {
        return parse_result;
    }

    if (quaternion_1.type != ROTATION_TYPE_QUATERNION || quaternion_2.type != ROTATION_TYPE_QUATERNION)
    {
        return AspRunResult_Application;
    }

    Rotation_t outputRotation = {0};
    outputRotation.type = ROTATION_TYPE_QUATERNION;
    outputRotation.data.quat = quaternion_subtract(quaternion_1.data.quat, quaternion_2.data.quat);

    parse_result = Return_Rotation(engine, return_value, outputRotation);
    if (parse_result != AspRunResult_OK)
    {
        if (outputRotation.data.matrix != NULL)
        {
            myfree(outputRotation.data.matrix);
        }
        return parse_result;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_quat_norm
    (AspEngine *engine,
     AspDataEntry *quat,
     AspDataEntry **return_value)
{
    //Ensure the quaternion is a 4 element tuple and then compute the norm
    Rotation_t quaternion = {0};
    AspRunResult parse_result = Parse_Rotation(engine, quat, NULL, &quaternion);
    if (parse_result != AspRunResult_OK)
    {
        return parse_result;
    }

    if (quaternion.type != ROTATION_TYPE_QUATERNION)
    {
        return AspRunResult_Application;
    }

    double outputNorm = quaternion_norm(quaternion.data.quat);

    *return_value = AspNewFloat(engine, outputNorm);
    if (*return_value == NULL)
    {
        return AspRunResult_OutOfDataMemory;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_quat_normalize
    (AspEngine *engine,
     AspDataEntry *quat,
     AspDataEntry **return_value)
{
    //Ensure the quaternion is a 4 element tuple and then normalize it
    Rotation_t quaternion = {0};
    AspRunResult parse_result = Parse_Rotation(engine, quat, NULL, &quaternion);
    if (parse_result != AspRunResult_OK)
    {
        return parse_result;
    }

    if (quaternion.type != ROTATION_TYPE_QUATERNION)
    {
        return AspRunResult_Application;
    }

    Rotation_t outputRotation = {0};
    outputRotation.type = ROTATION_TYPE_QUATERNION;
    outputRotation.data.quat = quaternion_normalize(quaternion.data.quat);

    parse_result = Return_Rotation(engine, return_value, outputRotation);
    if (parse_result != AspRunResult_OK)
    {
        if (outputRotation.data.matrix != NULL)
        {
            myfree(outputRotation.data.matrix);
        }
        return parse_result;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_quat_conj
    (AspEngine *engine,
     AspDataEntry *quat,
     AspDataEntry **return_value)
{
    //Ensure the quaternion is a 4 element tuple and then return the conjugate
    Rotation_t quaternion = {0};
    AspRunResult parse_result = Parse_Rotation(engine, quat, NULL, &quaternion);
    if (parse_result != AspRunResult_OK)
    {
        return parse_result;
    }

    if (quaternion.type != ROTATION_TYPE_QUATERNION)
    {
        return AspRunResult_Application;
    }

    Rotation_t outputRotation = {0};
    outputRotation.type = ROTATION_TYPE_QUATERNION;
    outputRotation.data.quat = quaternion_conjugate(quaternion.data.quat);

    parse_result = Return_Rotation(engine, return_value, outputRotation);
    if (parse_result != AspRunResult_OK)
    {
        if (outputRotation.data.matrix != NULL)
        {
            myfree(outputRotation.data.matrix);
        }
        return parse_result;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_quat_compose
    (AspEngine *engine,
     AspDataEntry *quat1,
     AspDataEntry *quat2,
     AspDataEntry **return_value)
{
    //Ensure the 2 quaternions are 4 element tuples and then compose them
    Rotation_t quaternion_1 = {0};
    AspRunResult parse_result = Parse_Rotation(engine, quat1, NULL, &quaternion_1);
    if (parse_result != AspRunResult_OK)
    {
        return parse_result;
    }
    Rotation_t quaternion_2 = {0};
    parse_result = Parse_Rotation(engine, quat2, NULL, &quaternion_2);
    if (parse_result != AspRunResult_OK)
    {
        return parse_result;
    }

    if (quaternion_1.type != ROTATION_TYPE_QUATERNION || quaternion_2.type != ROTATION_TYPE_QUATERNION)
    {
        return AspRunResult_Application;
    }

    Rotation_t outputRotation = {0};
    outputRotation.type = ROTATION_TYPE_QUATERNION;
    outputRotation.data.quat = quaternion_product(quaternion_2.data.quat, quaternion_1.data.quat);

    parse_result = Return_Rotation(engine, return_value, outputRotation);
    if (parse_result != AspRunResult_OK)
    {
        if (outputRotation.data.matrix != NULL)
        {
            myfree(outputRotation.data.matrix);
        }
        return parse_result;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_quat_inv
    (AspEngine *engine,
     AspDataEntry *quat,
     AspDataEntry **return_value)
{
    //Ensure the quaternion is a 4 element tuple and then compute its inverse
    Rotation_t quaternion = {0};
    AspRunResult parse_result = Parse_Rotation(engine, quat, NULL, &quaternion);
    if (parse_result != AspRunResult_OK)
    {
        return parse_result;
    }

    if (quaternion.type != ROTATION_TYPE_QUATERNION)
    {
        return AspRunResult_Application;
    }

    Rotation_t outputRotation = {0};
    outputRotation.type = ROTATION_TYPE_QUATERNION;
    outputRotation.data.quat = quaternion_inverse(quaternion.data.quat);

    parse_result = Return_Rotation(engine, return_value, outputRotation);
    if (parse_result != AspRunResult_OK)
    {
        if (outputRotation.data.matrix != NULL)
        {
            myfree(outputRotation.data.matrix);
        }
        return parse_result;
    }

    return AspRunResult_OK;
}
