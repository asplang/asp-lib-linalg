#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include "lib-linalg-math.h"
#include "lib-linalg-malloc.h"
#include "lib-linalg-rotations.h"

quaternion_t quaternion_add(quaternion_t q1, quaternion_t q2)
{
    quaternion_t q3;
    q3.r = q1.r + q2.r;
    q3.i = q1.i + q2.i;
    q3.j = q1.j + q2.j;
    q3.k = q1.k + q2.k;
    return q3;
}

quaternion_t quaternion_subtract(quaternion_t q1, quaternion_t q2)
{
    quaternion_t q3;
    q3.r = q1.r - q2.r;
    q3.i = q1.i - q2.i;
    q3.j = q1.j - q2.j;
    q3.k = q1.k - q2.k;
    return q3;
}

double quaternion_norm(quaternion_t q1)
{
    return sqrt(q1.r*q1.r + q1.i*q1.i + q1.j*q1.j + q1.k*q1.k);
}

quaternion_t quaternion_normalize(quaternion_t q1)
{
    quaternion_t q2;
    double norm_value = quaternion_norm(q1);
    if (norm_value < FLOAT_ZERO_THRESHOLD)
    {
        q2.r = INFINITY;
        q2.i = INFINITY;
        q2.j = INFINITY;
        q2.k = INFINITY;
        return q2;
    }
    q2.r = q1.r/norm_value;
    q2.i = q1.i/norm_value;
    q2.j = q1.j/norm_value;
    q2.k = q1.k/norm_value;
    return q2;
}

quaternion_t quaternion_scale(quaternion_t q, double scalar)
{
    quaternion_t q2;
    q2.r = scalar*q.r;
    q2.i = scalar*q.i;
    q2.j = scalar*q.j;
    q2.k = scalar*q.k;
    return q2;
}

quaternion_t quaternion_conjugate(quaternion_t q)
{
    quaternion_t q_conj;
    q_conj.r = q.r;
    q_conj.i = -1.0f*q.i;
    q_conj.j = -1.0f*q.j;
    q_conj.k = -1.0f*q.k;
    return q_conj;
}

quaternion_t quaternion_product(quaternion_t q1, quaternion_t q2)
{
    quaternion_t q_prod;
    q_prod.r = q1.r*q2.r - q1.i*q2.i - q1.j*q2.j - q1.k*q2.k;
    q_prod.i = q1.r*q2.i + q1.i*q2.r + q1.j*q2.k - q1.k*q2.j;
    q_prod.j = q1.r*q2.j - q1.i*q2.k + q1.j*q2.r + q1.k*q2.i;
    q_prod.k = q1.r*q2.k + q1.i*q2.j - q1.j*q2.i + q1.k*q2.r;
    return q_prod;
}

quaternion_t quaternion_inverse(quaternion_t q1)
{
    quaternion_t q_inv;
    double norm_value = quaternion_norm(q1);
    if (norm_value < FLOAT_ZERO_THRESHOLD)
    {
        q_inv.r = INFINITY;
        q_inv.i = INFINITY;
        q_inv.j = INFINITY;
        q_inv.k = INFINITY;
        return q_inv;
    }
    q_inv = quaternion_conjugate(q1);
    q_inv.r = q_inv.r/(norm_value*norm_value);
    q_inv.i = q_inv.i/(norm_value*norm_value);
    q_inv.j = q_inv.j/(norm_value*norm_value);
    q_inv.k = q_inv.k/(norm_value*norm_value);
    return q_inv;
}

bool quaternion_rotate_vector(quaternion_t q, const asp_array_t *v, asp_array_t **v_rotated)
{
    /* v must be a 1D 3-element array, or a 2D array which is either 3x1 or 1x3.
       v_rotated must match the dimensions of v.*/
    if (v == NULL || (v_rotated == NULL))
    {
        return false;
    }
    if ( (v->row_count !=3 && v->row_count != 1) ||
         (v->row_count == 3 && (v->column_count !=0 && v->column_count != 1)) ||
         (v->row_count == 1 && v->column_count != 3) )
    {
        return false;
    }

    /* Check that the quaternion is valid */
    if (quaternion_norm(q) < FLOAT_ZERO_THRESHOLD)
    {
        return false;
    }

    /* Create output vector. */
    if ((*v_rotated) == NULL)
    {
        (*v_rotated) = (asp_array_t *)mymalloc(sizeof(asp_array_t) + v->row_count*MAX_INT(v->column_count,1)*sizeof(complex_t));
        if ((*v_rotated) == NULL)
        {
            return false;
        }
        (*v_rotated)->row_count = v->row_count;
        (*v_rotated)->column_count = v->column_count;
    }
    else if ((*v_rotated)->row_count != v->row_count || (*v_rotated)->column_count != v->column_count)
    {
        return false;
    }

    quaternion_t q_vec;
    quaternion_t q_inv = quaternion_inverse(q);
    q_vec.r = 0.0f;
    q_vec.i = v->data[0].real;
    q_vec.j = v->data[1].real;
    q_vec.k = v->data[2].real;

    q_vec = quaternion_product(q,q_vec);
    q_vec = quaternion_product(q_vec,q_inv);

    (*v_rotated)->data[0].real = q_vec.i;
    (*v_rotated)->data[1].real = q_vec.j;
    (*v_rotated)->data[2].real = q_vec.k;
    return true;
}

bool matrix_rotate_vector(const asp_array_t *rotation_matrix, const asp_array_t *v, asp_array_t **v_rotated)
{
    /* rotation matrix must be a 3x3 matrix, and v must be either a 1D 3 element vector or a 2d 3x1.
       v_rotated must have the same dimensions as v. */
    if (rotation_matrix == NULL || v == NULL || (v_rotated == NULL) ||
         rotation_matrix->row_count != 3 || rotation_matrix->column_count != 3 ||
         (v->row_count != 3) || (v->column_count !=0 && v->column_count != 1))
    {
        return false;
    }

    /* Create output vector. */
    if (!asp_array_multiply(rotation_matrix, v, v_rotated))
    {
        if ((*v_rotated) != NULL)
        {
            myfree((*v_rotated));
        }
        return false;
    }

    return true;
}

bool axis_angle_rotate_vector(double angle, double axis_x, double axis_y, double axis_z, const asp_array_t *v, asp_array_t **v_rotated)
{
    /* v_rotated = v*cos(theta) + (u-cross-v)*sin(theta) + u*(u_dot_v)*(1-cos(theta)) */
    if ( v == NULL || (v_rotated == NULL) || (v->row_count != 3) || (v->column_count !=0 && v->column_count != 1))
    {
        return false;
    }

    // Make sure that the rotation axis is unit magnitude and not zero
    double axis_mag = sqrt(axis_x*axis_x + axis_y*axis_y + axis_z*axis_z);
    if (axis_mag < FLOAT_ZERO_THRESHOLD)
    {
        /* Rotation axis is zero! */
        return false;
    }
    else
    {
        axis_x = axis_x/axis_mag;
        axis_y = axis_y/axis_mag;
        axis_z = axis_z/axis_mag;
    }

    /* Create output array. */
    if ((*v_rotated) == NULL)
    {
        (*v_rotated) = (asp_array_t *)mymalloc(sizeof(asp_array_t) + 3*sizeof(complex_t));
        if ((*v_rotated) == NULL)
        {
            return false;
        }
        (*v_rotated)->column_count = v->column_count;
        (*v_rotated)->row_count = v->row_count;
    }
    else if ((*v_rotated)->column_count != v->column_count || (*v_rotated)->row_count != v->row_count)
    {
        return false;
    }


    // Routines for dot and cross product exist in the mathematics header, but I will do it manually here to prevent extra arrays being allocated for the intermediate computation
    double u_cross_v[3];
    u_cross_v[0] = axis_y*v->data[2].real - axis_z*v->data[1].real; //x component
    u_cross_v[1] = axis_z*v->data[0].real - axis_x*v->data[2].real;
    u_cross_v[2] = axis_x*v->data[1].real - axis_y*v->data[0].real;
    double u_dot_v = axis_x*v->data[0].real + axis_y*v->data[1].real + axis_z*v->data[2].real;

    /* Add the different terms up in the output. */
    (*v_rotated)->data[0].real = v->data[0].real*cos(angle) + u_cross_v[0]*sin(angle) + axis_x*u_dot_v*(1.0f - cos(angle));
    (*v_rotated)->data[1].real = v->data[1].real*cos(angle) + u_cross_v[1]*sin(angle) + axis_y*u_dot_v*(1.0f - cos(angle));
    (*v_rotated)->data[2].real = v->data[2].real*cos(angle) + u_cross_v[2]*sin(angle) + axis_z*u_dot_v*(1.0f - cos(angle));

    return true;
}

bool euler_rotate_vector(double theta_1, double theta_2, double theta_3, const asp_array_t *v, uint8_t *seq, bool extrinsic, asp_array_t **v_rotated)
{
    /* Check for valid input vector. */
    if ( seq == NULL || v == NULL || (v_rotated == NULL) || (v->row_count != 3) || (v->column_count !=0 && v->column_count != 1))
    {
        return false;
    }

    /* Create rotation matrix. */
    asp_array_t *rotation_matrix = NULL;
    if (!rotation_matrix_from_euler(theta_1, theta_2, theta_3, &rotation_matrix, seq, extrinsic))
    {
        if (rotation_matrix != NULL)
        {
            myfree(rotation_matrix);
        }
        return false;
    }

    /* Rotate the vector by the generated matrix. */
    if (!matrix_rotate_vector(rotation_matrix, v, v_rotated))
    {
        if (rotation_matrix != NULL)
        {
            myfree(rotation_matrix);
        }
        return false;
    }

    if (rotation_matrix != NULL)
    {
        myfree(rotation_matrix);
    }
    return true;
}

bool quaternion_from_euler(double theta_1, double theta_2, double theta_3, quaternion_t *q, uint8_t *seq, bool extrinsic)
{
    if (q == NULL || seq == NULL)
    {
        return false;
    }

    /* Swap the order if extrinsic */
    if (!extrinsic)
    {
        uint8_t temp = seq[0];
        seq[0] = seq[2];
        seq[2] = temp;
    }

    double half_t1 = theta_1/2.0f;
    double half_t2 = theta_2/2.0f;
    double half_t3 = theta_3/2.0f;

    if (seq[0] == 1 && seq[1] == 2 && seq[2] == 3)
    {
        q->r = sin(half_t1)*sin(half_t2)*sin(half_t3) + cos(half_t1)*cos(half_t2)*cos(half_t3);
        q->i = -sin(half_t1)*sin(half_t2)*cos(half_t3) + sin(half_t3)*cos(half_t1)*cos(half_t2);
        q->j = sin(half_t1)*sin(half_t3)*cos(half_t2) + sin(half_t2)*cos(half_t1)*cos(half_t3);
        q->k = sin(half_t1)*cos(half_t2)*cos(half_t3) - sin(half_t2)*sin(half_t3)*cos(half_t1);
    }
    else if (seq[0] == 1 && seq[1] == 3 && seq[2] == 2)
    {
        q->r = -sin(half_t1)*sin(half_t2)*sin(half_t3) + cos(half_t1)*cos(half_t2)*cos(half_t3);
        q->i = sin(half_t1)*sin(half_t2)*cos(half_t3) + sin(half_t3)*cos(half_t1)*cos(half_t2);
        q->j = sin(half_t1)*cos(half_t2)*cos(half_t3) + sin(half_t2)*sin(half_t3)*cos(half_t1);
        q->k = -sin(half_t1)*sin(half_t3)*cos(half_t2) + sin(half_t2)*cos(half_t1)*cos(half_t3);
    }
    else if (seq[0] == 2 && seq[1] == 1 && seq[2] == 3)
    {
        q->r = -sin(half_t1)*sin(half_t2)*sin(half_t3) + cos(half_t1)*cos(half_t2)*cos(half_t3);
        q->i = -sin(half_t1)*sin(half_t3)*cos(half_t2) + sin(half_t2)*cos(half_t1)*cos(half_t3);
        q->j = sin(half_t1)*sin(half_t2)*cos(half_t3) + sin(half_t3)*cos(half_t1)*cos(half_t2);
        q->k = sin(half_t1)*cos(half_t2)*cos(half_t3) + sin(half_t2)*sin(half_t3)*cos(half_t1);
    }
    else if (seq[0] == 2 && seq[1] == 3 && seq[2] == 1)
    {
        q->r = sin(half_t1)*sin(half_t2)*sin(half_t3) + cos(half_t1)*cos(half_t2)*cos(half_t3);
        q->i = sin(half_t1)*cos(half_t2)*cos(half_t3) - sin(half_t2)*sin(half_t3)*cos(half_t1);
        q->j = -sin(half_t1)*sin(half_t2)*cos(half_t3) + sin(half_t3)*cos(half_t1)*cos(half_t2);
        q->k = sin(half_t1)*sin(half_t3)*cos(half_t2) + sin(half_t2)*cos(half_t1)*cos(half_t3);
    }
    else if (seq[0] == 3 && seq[1] == 1 && seq[2] == 2)
    {
        q->r = sin(half_t1)*sin(half_t2)*sin(half_t3) + cos(half_t1)*cos(half_t2)*cos(half_t3);
        q->i = sin(half_t1)*sin(half_t3)*cos(half_t2) + sin(half_t2)*cos(half_t1)*cos(half_t3);
        q->j = sin(half_t1)*cos(half_t2)*cos(half_t3) - sin(half_t2)*sin(half_t3)*cos(half_t1);
        q->k = -sin(half_t1)*sin(half_t2)*cos(half_t3) + sin(half_t3)*cos(half_t1)*cos(half_t2);
    }
    else if (seq[0] == 3 && seq[1] == 2 && seq[2] == 1)
    {
        q->r = -sin(half_t1)*sin(half_t2)*sin(half_t3) + cos(half_t1)*cos(half_t2)*cos(half_t3);
        q->i = sin(half_t1)*cos(half_t2)*cos(half_t3) + sin(half_t2)*sin(half_t3)*cos(half_t1);
        q->j = -sin(half_t1)*sin(half_t3)*cos(half_t2) + sin(half_t2)*cos(half_t1)*cos(half_t3);
        q->k = sin(half_t1)*sin(half_t2)*cos(half_t3) + sin(half_t3)*cos(half_t1)*cos(half_t2);
    }
    else if (seq[0] == 1 && seq[1] == 2 && seq[2] == 1)
    {
        q->r = cos(half_t2)*cos(half_t1 + half_t3);
        q->i = cos(half_t2)*sin(half_t1 + half_t3);
        q->j = sin(half_t2)*cos(half_t1 - half_t3);
        q->k = sin(half_t2)*sin(half_t1 - half_t3);
    }
    else if (seq[0] == 1 && seq[1] == 3 && seq[2] == 1)
    {
        q->r = cos(half_t2)*cos(half_t1 + half_t3);
        q->i = cos(half_t2)*sin(half_t1 + half_t3);
        q->j = -sin(half_t2)*sin(half_t1 - half_t3);
        q->k = sin(half_t2)*cos(half_t1 - half_t3);
    }
    else if (seq[0] == 2 && seq[1] == 1 && seq[2] == 2)
    {
        q->r = cos(half_t2)*cos(half_t1 + half_t3);
        q->i = sin(half_t2)*cos(half_t1 - half_t3);
        q->j = cos(half_t2)*sin(half_t1 + half_t3);
        q->k = -sin(half_t2)*sin(half_t1 - half_t3);
    }
    else if (seq[0] == 2 && seq[1] == 3 && seq[2] == 2)
    {
        q->r = cos(half_t2)*cos(half_t1 + half_t3);
        q->i = sin(half_t2)*sin(half_t1 - half_t3);
        q->j = cos(half_t2)*sin(half_t1 + half_t3);
        q->k = sin(half_t2)*cos(half_t1 - half_t3);
    }
    else if (seq[0] == 3 && seq[1] == 1 && seq[2] == 3)
    {
        q->r = cos(half_t2)*cos(half_t1 + half_t3);
        q->i = sin(half_t2)*cos(half_t1 - half_t3);
        q->j = sin(half_t2)*sin(half_t1 - half_t3);
        q->k = cos(half_t2)*sin(half_t1 + half_t3);
    }
    else if (seq[0] == 3 && seq[1] == 2 && seq[2] == 3)
    {
        q->r = cos(half_t2)*cos(half_t1 + half_t3);
        q->i = -sin(half_t2)*sin(half_t1 - half_t3);
        q->j = sin(half_t2)*cos(half_t1 - half_t3);
        q->k = cos(half_t2)*sin(half_t1 + half_t3);
    }
    else
    {
        /* Invalid sequence given. */
        return false;
    }

    return true;
}

bool euler_from_quaternion(quaternion_t q, double *theta_1, double *theta_2, double *theta_3, uint8_t *seq, bool extrinsic)
{
    if (!extrinsic)
    {
        /* If an intrinsic rotation, switch order. */
        uint8_t temp = seq[0];
        seq[0] = seq[2];
        seq[2] = temp;
    }

    /* create quaternion indices and quaternion array so we can index into it. */
    uint8_t i = seq[0];
    uint8_t j = seq[1];
    uint8_t k = seq[2];

    double quat[4] = {q.r, q.i, q.j, q.k};

    bool not_proper = true;
    if (seq[0] == seq[2])
    {
        not_proper = false;
        k = 6 - i - j;
    }

    double a = 0.0f;
    double b = 0.0f;
    double c = 0.0f;
    double d = 0.0f;

    double eta = (double) (i - j)*(j - k)*(k - i)/2.0f;

    if (not_proper)
    {
        a = quat[0] - quat[j];
        b = quat[i] + quat[k]*eta;
        c = quat[j] + quat[0];
        d = quat[k]*eta - quat[i];
    }
    else
    {
        a = quat[0];
        b = quat[i];
        c = quat[j];
        d = quat[k]*eta;
    }

    *theta_2 = acos(2.0f*((a*a + b*b)/(a*a + b*b + c*c + d*d)) - 1.0f);

    bool safe1 = fabs(*theta_2) >= FLOAT_ZERO_THRESHOLD;
    bool safe2 = fabs((*theta_2) - M_PI) >= FLOAT_ZERO_THRESHOLD && fabs((*theta_2) + M_PI) >= FLOAT_ZERO_THRESHOLD;
    bool safe = safe1 && safe2;

    if (safe)
    {
        double half_sum = atan2(b,a);
        double half_diff = atan2(-1.0f*d,c);
        *theta_1 = half_sum + half_diff;
        *theta_3 = half_sum - half_diff;
    }
    else
    {
        if (!extrinsic)
        {
            *theta_1 = 0.0f;
            if (!safe1)
            {
                double half_sum = atan2(b,a);
                *theta_3 = 2.0f*half_sum;
            }
            else if (!safe2)
            {
                double half_diff = atan2(-1.0f*d,c);
                *theta_3 = -2.0f*half_diff;
            }
        }
        else
        {
            *theta_3 = 0.0f;
            if (!safe1)
            {
                double half_sum = atan2(b,a);
                *theta_1 = 2.0f*half_sum;
            }
            else if (!safe2)
            {
                double half_diff = atan2(-1.0f*d,c);
                *theta_1 = 2.0f*half_diff;
            }
        }
    }

    /* Clamp angles to [-pi,pi]*/
    if (*theta_1 < -1.0f*M_PI)
    {
        *theta_1 = *theta_1 + 2.0f*M_PI;
    }
    else if (*theta_1 > M_PI)
    {
        *theta_1 = *theta_1 - 2.0f*M_PI;
    }
    if (*theta_2 < -1.0f*M_PI)
    {
        *theta_2 = *theta_2 + 2.0f*M_PI;
    }
    else if (*theta_2 > M_PI)
    {
        *theta_2 = *theta_2 - 2.0f*M_PI;
    }
    if (*theta_3 < -1.0f*M_PI)
    {
        *theta_3 = *theta_3 + 2.0f*M_PI;
    }
    else if (*theta_3 > M_PI)
    {
        *theta_3 = *theta_3 - 2.0f*M_PI;
    }

    if (not_proper)
    {
        *theta_3 = eta*(*theta_3);
        *theta_2 = *theta_2 - M_PI/2.0f;
    }

    if (!extrinsic)
    {
        double temp = *theta_1;
        *theta_1 = *theta_3;
        *theta_3 = temp;
    }

    return true;
}

bool quaternion_from_axis_angle(double angle, double axis_x, double axis_y, double axis_z, quaternion_t *q)
{
    /* Check for output location. */
    if (q == NULL)
    {
        return false;
    }
    double axis_mag = sqrt(axis_x*axis_x + axis_y*axis_y + axis_z*axis_z);
    if (axis_mag < FLOAT_ZERO_THRESHOLD)
    {
        return false;
    }

    q->r = cos(angle/2.0f);
    q->i = (axis_x/axis_mag)*sin(angle/2.0f);
    q->j = (axis_y/axis_mag)*sin(angle/2.0f);
    q->k = (axis_z/axis_mag)*sin(angle/2.0f);
    return true;
}

bool axis_angle_from_quaternion(quaternion_t q, double *angle, double *axis_x, double *axis_y, double *axis_z)
{
    if (angle == NULL || axis_x == NULL || axis_y == NULL || axis_z == NULL)
    {
        return false;
    }

    quaternion_t q_normalized = quaternion_normalize(q);
    if (q_normalized.r >= INFINITY)
    {
        return false;
    }
    else if (fabs(fabs(q_normalized.r) - 1.0f) < FLOAT_ZERO_THRESHOLD)
    {
        /* No rotation. */
        *angle = 0.0f;
        *axis_x = 1.0f/sqrt(3);
        *axis_y = *axis_x;
        *axis_z = *axis_x;
        return true;
    }

    *angle = 2.0f*acos(q_normalized.r);
    double denom = sqrt(1.0f - q_normalized.r*q_normalized.r);
    *axis_x = q_normalized.i/denom;
    *axis_y = q_normalized.j/denom;
    *axis_z = q_normalized.k/denom;
    return true;
}

bool axis_angle_from_euler(double theta_1, double theta_2, double theta_3, uint8_t *seq, bool extrinsic, double *angle, double *axis_x, double *axis_y, double *axis_z)
{
    quaternion_t q;
    if (!quaternion_from_euler(theta_1, theta_2, theta_3, &q, seq, extrinsic))
    {
        return false;
    }

    if (!axis_angle_from_quaternion(q, angle, axis_x, axis_y, axis_z))
    {
        return false;
    }
    return true;
}

bool euler_from_axis_angle(double angle, double axis_x, double axis_y, double axis_z, uint8_t *seq, bool extrinsic, double *theta_1, double *theta_2, double *theta_3)
{
    quaternion_t q;
    if (!quaternion_from_axis_angle(angle, axis_x, axis_y, axis_z, &q))
    {
        return false;
    }

    if (!euler_from_quaternion(q, theta_1, theta_2, theta_3, seq, extrinsic))
    {
        return false;
    }
    return true;
}

bool quaternion_from_rotation_matrix(const asp_array_t *rotation_matrix, quaternion_t *q)
{
    if (q == NULL || rotation_matrix == NULL || rotation_matrix->row_count != 3 || rotation_matrix->column_count != 3)
    {
        /* Rotation matrix must exist in the right dimensions. */
        return false;
    }

    /* Computed per the algorithm described in https://www.euclideanspace.com/maths/geometry/rotations/conversions/matrixToQuaternion/ */

    double tr = rotation_matrix->data[0].real + rotation_matrix->data[4].real + rotation_matrix->data[8].real;

    if (tr > 0.0f)
    {
        double val = sqrt(tr + 1.0f)*2.0f; //val=4*qr
        q->r = 0.25f*val;
        q->i = (rotation_matrix->data[7].real - rotation_matrix->data[5].real) / val;
        q->j = (rotation_matrix->data[2].real - rotation_matrix->data[6].real) / val;
        q->k = (rotation_matrix->data[3].real - rotation_matrix->data[1].real) / val;
    }
    else if ((rotation_matrix->data[0].real > rotation_matrix->data[4].real)&&(rotation_matrix->data[0].real > rotation_matrix->data[8].real))
    {
        double val = sqrt(1.0f + rotation_matrix->data[0].real - rotation_matrix->data[4].real - rotation_matrix->data[8].real)*2.0f; //val=4*qi
        q->r = (rotation_matrix->data[7].real - rotation_matrix->data[5].real) / val;
        q->i = 0.25f*val;
        q->j = (rotation_matrix->data[1].real + rotation_matrix->data[3].real) / val;
        q->k = (rotation_matrix->data[2].real + rotation_matrix->data[6].real) / val;
    }
    else if (rotation_matrix->data[4].real > rotation_matrix->data[8].real)
    {
        double val = sqrt(1.0f + rotation_matrix->data[4].real - rotation_matrix->data[0].real - rotation_matrix->data[8].real)*2.0f; //val=4*qj
        q->r = (rotation_matrix->data[2].real - rotation_matrix->data[6].real) / val;
        q->i = (rotation_matrix->data[1].real + rotation_matrix->data[3].real) / val;
        q->j = 0.25f*val;
        q->k = (rotation_matrix->data[5].real + rotation_matrix->data[7].real) / val;
    }
    else
    {
        double val = sqrt(1.0f + rotation_matrix->data[8].real - rotation_matrix->data[0].real - rotation_matrix->data[4].real)*2.0f; //val=4*qk
        q->r = (rotation_matrix->data[3].real - rotation_matrix->data[1].real) / val;
        q->i = (rotation_matrix->data[2].real + rotation_matrix->data[6].real) / val;
        q->j = (rotation_matrix->data[5].real + rotation_matrix->data[7].real) / val;
        q->k = 0.25f*val;
    }

    return true;
}

bool axis_angle_from_rotation_matrix(const asp_array_t *rotation_matrix, double *angle, double *axis_x, double *axis_y, double *axis_z)
{
    /* Check for valid inputs */
    if (rotation_matrix == NULL || angle == NULL || axis_x == NULL || axis_y == NULL || axis_z == NULL ||
        rotation_matrix->column_count != 3 || rotation_matrix->row_count != 3)
    {
        return false;
    }

    double trace_val = rotation_matrix->data[0].real + rotation_matrix->data[4].real + rotation_matrix->data[8].real;
    if (fabs(trace_val - 3.0f) < FLOAT_ZERO_THRESHOLD)
    {
        /* Identity matrix: zero rotation. */
        *angle = 0.0f;
        *axis_x = 0.0f;
        *axis_y = 0.0f;
        *axis_z = 0.0f;
        return true;
    }
    else if (fabs(trace_val + 1.0f) < FLOAT_ZERO_THRESHOLD)
    {
        /* Half rotation (the angle will be approx pi). */
        if (rotation_matrix->data[0].real < -1.0f)
        {
            /* This is an impossible value for a valid rotation matrix, but we want to avoid an accidental sqrt(-1). */
            return false;
        }
        double denom = sqrt(2.0f*(rotation_matrix->data[0].real + 1.0f));
        *angle = M_PI;
        *axis_x = (rotation_matrix->data[0].real + 1.0f)/denom;
        *axis_y = rotation_matrix->data[4].real/denom;
        *axis_z = rotation_matrix->data[8].real/denom;
        return true;
    }
    else
    {
        *angle = acos((trace_val - 1.0f)/2.0f);
        double denom = 2.0f*sin(*angle);
        *axis_x = (rotation_matrix->data[7].real - rotation_matrix->data[5].real)/denom;
        *axis_y = (rotation_matrix->data[2].real - rotation_matrix->data[6].real)/denom;
        *axis_z = (rotation_matrix->data[3].real - rotation_matrix->data[1].real)/denom;
        return true;
    }
}

bool euler_from_rotation_matrix(const asp_array_t *rotation_matrix, double *theta_1, double *theta_2, double *theta_3, uint8_t *seq, bool extrinsic)
{
    quaternion_t q;
    if (!quaternion_from_rotation_matrix(rotation_matrix, &q))
    {
        return false;
    }

    if (!euler_from_quaternion(q, theta_1, theta_2, theta_3, seq, extrinsic))
    {
        return false;
    }

    return true;
}

bool rotation_matrix_from_quaternion(quaternion_t q, asp_array_t **rotation_matrix)
{
    /*
     *  R = [ 1-2*(qj^2 + qk^2), 2*(qiqj - qkqw), 2*(qiqk + qjqw) ]
     *      [ 2*(qiqj + qkqw), 1-2*(qi^2 + qk^2), 2*(qjqk - qiqw) ]
     *      [ 2*(qiqk - qjqw), 2*(qjqk + qiqw), 1-2*(qi^2 + qj^2) ]
     */
    /* Ensure that quaternion is valid and normalize it. */
    quaternion_t quat_normalized = quaternion_normalize(q);
    if (quat_normalized.r >= INFINITY || rotation_matrix == NULL)
    {
        /* Quaternion has zero magnitude!! Undefined */
        /* Also used to catch error when rotation matrix output is NULL. */
        return false;
    }

    if ((*rotation_matrix) == NULL)
    {
        (*rotation_matrix) = (asp_array_t *)mymalloc(sizeof(asp_array_t) + 9*sizeof(complex_t));
        if ((*rotation_matrix) == NULL)
        {
            return false;
        }
        (*rotation_matrix)->row_count = 3;
        (*rotation_matrix)->column_count = 3;
    }
    else if ((*rotation_matrix)->column_count != 3 || (*rotation_matrix)->row_count != 3)
    {
        /* Rotation matrix output is of the wrong shape. */
        return false;
    }

    /* Compute matrix elements */
    (*rotation_matrix)->data[0].real = 1.0f - 2.0f*(quat_normalized.j*quat_normalized.j + quat_normalized.k*quat_normalized.k);
    (*rotation_matrix)->data[1].real = 2.0f*(quat_normalized.i*quat_normalized.j - quat_normalized.k*quat_normalized.r);
    (*rotation_matrix)->data[2].real = 2.0f*(quat_normalized.i*quat_normalized.k + quat_normalized.j*quat_normalized.r);
    (*rotation_matrix)->data[3].real = 2.0f*(quat_normalized.i*quat_normalized.j + quat_normalized.k*quat_normalized.r);
    (*rotation_matrix)->data[4].real = 1.0f - 2.0f*(quat_normalized.i*quat_normalized.i + quat_normalized.k*quat_normalized.k);
    (*rotation_matrix)->data[5].real = 2.0f*(quat_normalized.j*quat_normalized.k - quat_normalized.i*quat_normalized.r);
    (*rotation_matrix)->data[6].real = 2.0f*(quat_normalized.i*quat_normalized.k - quat_normalized.j*quat_normalized.r);
    (*rotation_matrix)->data[7].real = 2.0f*(quat_normalized.k*quat_normalized.k + quat_normalized.i*quat_normalized.r);
    (*rotation_matrix)->data[8].real = 1.0f - 2.0f*(quat_normalized.i*quat_normalized.i + quat_normalized.j*quat_normalized.j);

    return true;
}

bool rotation_matrix_from_euler(double theta_1, double theta_2, double theta_3, asp_array_t **rotation_matrix, uint8_t *seq, bool extrinsic)
{
    quaternion_t q;
    if (!quaternion_from_euler(theta_1, theta_2, theta_3, &q, seq, extrinsic))
    {
        return false;
    }

    if (!rotation_matrix_from_quaternion(q, rotation_matrix))
    {
        return false;
    }

    return true;
}

bool rotation_matrix_from_axis_angle(double angle, double axis_x, double axis_y, double axis_z, asp_array_t **rotation_matrix)
{
    /* With c = cos(angle), s = sin(angle), t = 1 - cos(angle)
     * R = [ t*axis_x^2 + c, t*axis_x*axis_y - axis_z*s, t*axis_x*axis_z + axis_y*s]
     *     [ t*axis_x*axis_y + axis_z*s, t*axis_y^2 + c, t*axis_y*axis_z - axis_x*s]
     *     [ t*axis_x*axis_z - axis_y*s, t*axis_y*axis_z + axis_x*s, t*axis_z^2 + c]
     */
    double axis_mag = sqrt(axis_x*axis_x + axis_y*axis_y + axis_z*axis_z);
    if (axis_mag < FLOAT_ZERO_THRESHOLD)
    {
        /* Zero axis provided! */
        return false;
    }
    else
    {
        /* Normalize axis. */
        axis_x = axis_x/axis_mag;
        axis_y = axis_y/axis_mag;
        axis_z = axis_z/axis_mag;
    }

    if (rotation_matrix == NULL)
    {
        /* error when rotation matrix output is NULL. */
        return false;
    }

    if ((*rotation_matrix) == NULL)
    {
        (*rotation_matrix) = (asp_array_t *)mymalloc(sizeof(asp_array_t) + 9*sizeof(complex_t));
        if ((*rotation_matrix) == NULL)
        {
            return false;
        }
        (*rotation_matrix)->row_count = 3;
        (*rotation_matrix)->column_count = 3;
    }
    else if ((*rotation_matrix)->column_count != 3 || (*rotation_matrix)->row_count != 3)
    {
        /* Rotation matrix output is of the wrong shape. */
        return false;
    }

    /* Precompute trig functions that will be used repeatedly. */
    double c = cos(angle);
    double s = sin(angle);
    double t = 1.0f - c;

    /* Compute matrix values. */
    (*rotation_matrix)->data[0].real = t*axis_x*axis_x + c;
    (*rotation_matrix)->data[1].real = t*axis_x*axis_y - axis_z*s;
    (*rotation_matrix)->data[2].real = t*axis_x*axis_z + axis_y*s;
    (*rotation_matrix)->data[3].real = t*axis_x*axis_y + axis_z*s;
    (*rotation_matrix)->data[4].real = t*axis_y*axis_y + c;
    (*rotation_matrix)->data[5].real = t*axis_y*axis_z - axis_x*s;
    (*rotation_matrix)->data[6].real = t*axis_x*axis_z - axis_y*s;
    (*rotation_matrix)->data[7].real = t*axis_y*axis_z + axis_x*s;
    (*rotation_matrix)->data[8].real = t*axis_z*axis_z + c;

    return true;
}

