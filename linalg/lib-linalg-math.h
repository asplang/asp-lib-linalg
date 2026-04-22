

#ifndef __ASP_LINALG_MATH_H__
#define __ASP_LINALG_MATH_H__

#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <math.h>

#define FLOAT_ZERO_THRESHOLD 0.00000001
#define EIG_QR_MAX_ITERATIONS 1000
#define EIG_QR_ROW_THRESHOLD 0.00001
#define EIG_QR_COMPLEX_ANSWER_THRESHOLD 0.001

/* Type Definitions. */
typedef struct
{
    double real;
    double imaginary;
} complex_t;

typedef struct
{
    uint32_t row_count; //If we have a 1D array, the number of elements will be stored in the row_count, as this is the way the shape is defined in NumPy
    uint32_t column_count;
    complex_t data[];
} asp_array_t;


/* Exported Functions */

/*
 *
 */
complex_t complex_add(complex_t addend_1, complex_t addend_2);

/*
 *
 */
complex_t complex_subtract(complex_t minuend, complex_t subtrahend);

/*
 *
 */
complex_t complex_multiply(complex_t multiplicand, complex_t multiplier);

/*
 *
 */
complex_t complex_divide(complex_t dividend, complex_t divisor);

/*
 *
 */
complex_t complex_conjugate(complex_t base);

/*
 *
 */
double complex_magnitude(complex_t base);

/*
 *
 */
complex_t complex_sqrt(complex_t base);

/*
 *
 */
complex_t complex_exp(complex_t base, complex_t exponent);

/*
 *
 */
complex_t complex_pow(complex_t base, complex_t power);

/*
 *
 */
complex_t complex_log(bool natural, complex_t base, complex_t val);

/*
 *
 */
complex_t complex_sin(complex_t theta);

/*
 *
 */
complex_t complex_cos(complex_t theta);

/*
 *
 */
complex_t complex_tan(complex_t theta);

/*
 *
 */
complex_t complex_asin(complex_t val);

/*
 *
 */
complex_t complex_acos(complex_t val);

/*
 *
 */
complex_t complex_atan(complex_t val);

/*
 *
 */
complex_t complex_atan2(complex_t y, complex_t x);

/*
 *
 */
complex_t complex_cosh(complex_t theta);

/*
 *
 */
complex_t complex_sinh(complex_t theta);

/*
 *
 */
complex_t complex_tanh(complex_t theta);

/*
 *
 */
complex_t complex_acosh(complex_t val);

/*
 *
 */
complex_t complex_asinh(complex_t val);

/*
 *
 */
complex_t complex_atanh(complex_t val);

/*
 *
 */
bool asp_array_add(const asp_array_t *addend_1, const asp_array_t *addend_2, asp_array_t **sum);

/*
 *
 */
bool asp_array_subtract(const asp_array_t * minuend, const asp_array_t *subtrahend, asp_array_t **difference);

/*
 *
 */
bool asp_array_multiply(const asp_array_t * multiplicand, const asp_array_t *multiplier, asp_array_t **product);

/*
 *
 */
bool asp_array_scale(const asp_array_t *base, const complex_t factor, asp_array_t **scaled_array);

/*
 * Computes the Frobenius norm, which is the L2 norm for 1D vectors.
 */
double asp_array_norm(const asp_array_t *array);

/*
 *
 */
complex_t asp_array_trace(const asp_array_t *array);

/*
 *
 */
bool asp_array_transpose(const asp_array_t *array, bool make_conjugate, asp_array_t **transposed_array);

/*
 *
 */
bool asp_array_to_row_echelon(const asp_array_t *array, asp_array_t **row_echelon_array, complex_t *determinant);

/*
 *
 */
bool asp_array_to_reduced_row_echelon(const asp_array_t *array, asp_array_t **row_echelon_array, complex_t *determinant);

/*
 *
 */
bool asp_solve_linear(const asp_array_t *matrix_A, const asp_array_t *vector_b, asp_array_t **vector_x);

/*
 *
 */
bool asp_array_dot(const asp_array_t *vector_a, const asp_array_t *vector_b, bool conjugate, complex_t *dot_product);

/*
 *
 */
bool asp_array_cross(const asp_array_t *vector_a, const asp_array_t *vector_b, asp_array_t **vector_x);

/*
 *
 */
bool qr_factorization(const asp_array_t *matrix_A, asp_array_t **matrix_Q, asp_array_t **matrix_R);

/*
 *
 */
bool compute_eigen_values(const asp_array_t *matrix_A, complex_t *eigen_values, asp_array_t **eigen_vectors);

/*
 *
 */
bool asp_array_inverse(const asp_array_t *matrix_A, asp_array_t **matrix_inv);

/*
 *
 */
bool asp_solve_lstsq(const asp_array_t *matrix_A, asp_array_t *vector_b, asp_array_t **vector_x);

/*
 *
 */
bool singular_value_decomposition(const asp_array_t *matrix_A, asp_array_t **matrix_U, asp_array_t **matrix_S, asp_array_t **matrix_V);

#endif
