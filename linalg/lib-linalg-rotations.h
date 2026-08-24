#ifndef __ASP_LINALG_ROTATIONS_H__
#define __ASP_LINALG_ROTATIONS_H__

#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <math.h>
#include "lib-linalg-math.h"

typedef struct
{
    double r;
    double i;
    double j;
    double k;
} quaternion_t;

/*
 *
 */
quaternion_t quaternion_add(quaternion_t q1, quaternion_t q2);

/*
 *
 */
quaternion_t quaternion_subtract(quaternion_t q1, quaternion_t q2);

/*
 *
 */
double quaternion_norm(quaternion_t q1);

/*
 *
 */
quaternion_t quaternion_normalize(quaternion_t q1);

/*
 *
 */
quaternion_t quaternion_scale(quaternion_t q, double scalar);

/*
 *
 */
quaternion_t quaternion_conjugate(quaternion_t q);

/*
 *
 */
quaternion_t quaternion_product(quaternion_t q1, quaternion_t q2);

/*
 *
 */
quaternion_t quaternion_inverse(quaternion_t q1);

/*
 *
 */
bool quaternion_rotate_vector(quaternion_t q, const asp_array_t *v, asp_array_t **v_rotated);

/*
 *
 */
bool matrix_rotate_vector(const asp_array_t *rotation_matrix, const asp_array_t *v, asp_array_t **v_rotated);

/*
 *
 */
bool axis_angle_rotate_vector(double angle, double axis_x, double axis_y, double axis_z, const asp_array_t *v, asp_array_t **v_rotated);

/*
 * seq is a sequence of 3 values for the sequence of rotations where x = 1, y = 2, z = 3
 */
bool euler_rotate_vector(double theta_1, double theta_2, double theta_3, const asp_array_t *v, uint8_t *seq, bool extrinsic, asp_array_t **v_rotated);

/*
 *
 */
bool axis_angle_from_euler(double theta_1, double theta_2, double theta_3, uint8_t *seq, bool extrinsic, double *angle, double *axis_x, double *axis_y, double *axis_z);

/*
 *
 */
bool euler_from_axis_angle(double angle, double axis_x, double axis_y, double axis_z, uint8_t *seq, bool extrinsic, double *theta_1, double *theta_2, double *theta_3);

/*
 *
 */
bool axis_angle_from_rotation_matrix(const asp_array_t *rotation_matrix, double *angle, double *axis_x, double *axis_y, double *axis_z);

/*
 *
 */
bool euler_from_rotation_matrix(const asp_array_t *rotation_matrix, double *theta_1, double *theta_2, double *theta_3, uint8_t *seq, bool extrinsic);

/*
 *
 */
bool rotation_matrix_from_axis_angle(double angle, double axis_x, double axis_y, double axis_z, asp_array_t **rotation_matrix);

/*
 * Follows formulae described in https://ntrs.nasa.gov/api/citations/19770019231/downloads/19770019231.pdf
 */
bool quaternion_from_euler(double theta_1, double theta_2, double theta_3, quaternion_t *q, uint8_t *seq, bool extrinsic);

/*
 * Follows algorithm described in https://amu.hal.science/hal-03848730/document
 */
bool euler_from_quaternion(quaternion_t q, double *theta_1, double *theta_2, double *theta_3, uint8_t *seq, bool extrinsic);

/*
 *
 */
bool quaternion_from_axis_angle(double angle, double axis_x, double axis_y, double axis_z, quaternion_t *q);

/*
 *
 */
bool axis_angle_from_quaternion(quaternion_t q, double *angle, double *axis_x, double *axis_y, double *axis_z);

/*
 *
 */
bool quaternion_from_rotation_matrix(const asp_array_t *rotation_matrix, quaternion_t *q);

/*
 *
 */
bool rotation_matrix_from_quaternion(quaternion_t q, asp_array_t **rotation_matrix);

/*
 *
 */
bool rotation_matrix_from_euler(double theta_1, double theta_2, double theta_3, asp_array_t **rotation_matrix, uint8_t *seq, bool extrinsic);

#endif
