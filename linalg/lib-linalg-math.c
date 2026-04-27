#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <math.h>
#include <string.h>
#include "lib-linalg-math.h"
#include "lib-linalg-malloc.h"
#include "lib-linalg-debug.h"

#define MAX_INT(a, b) ((a) > (b) ? (a) : (b))

complex_t complex_add(complex_t addend_1, complex_t addend_2)
{
    complex_t sum;
    sum.real = addend_1.real + addend_2.real;
    sum.imaginary = addend_1.imaginary + addend_2.imaginary;
    return sum;
}

complex_t complex_subtract(complex_t minuend, complex_t subtrahend)
{
    complex_t difference;
    difference.real = minuend.real - subtrahend.real;
    difference.imaginary = minuend.imaginary - subtrahend.imaginary;
    return difference;
}

complex_t complex_multiply(complex_t multiplicand, complex_t multiplier)
{
    complex_t product;
    product.real = multiplicand.real*multiplier.real - multiplicand.imaginary*multiplier.imaginary;
    product.imaginary = multiplicand.real*multiplier.imaginary + multiplicand.imaginary*multiplier.real;
    return product;
}

complex_t complex_divide(complex_t dividend, complex_t divisor)
{
    complex_t quotient;
    double divisor_mag = complex_magnitude(divisor);
    if (divisor_mag < FLOAT_ZERO_THRESHOLD)
    {
        quotient.real = INFINITY*dividend.real;
        quotient.imaginary = INFINITY*dividend.imaginary;
    }
    else
    {
        quotient.real = (dividend.real*divisor.real + dividend.imaginary*divisor.imaginary)/(divisor_mag*divisor_mag);
        quotient.imaginary = (dividend.imaginary*divisor.real - dividend.real*divisor.imaginary)/(divisor_mag*divisor_mag);
    }
    return quotient;
}

complex_t complex_conjugate(complex_t base)
{
    complex_t conjugate;
    conjugate.real = base.real;
    conjugate.imaginary = -1.0f*base.imaginary;
    return conjugate;
}

double complex_magnitude(complex_t base)
{
    /* normal sqrt safe to use since this is guaranteed to be a non-negative number. */
    return sqrt(base.real*base.real + base.imaginary*base.imaginary);
}

complex_t complex_sqrt(complex_t base)
{
    /* This can be computed by converting to polar form and then taking the square root of r*e^(i*theta).
       However, we don't need to perform the computation, as we can simply use the formula for the full conversion.
       This produces two results, with the positive or negative root.
       We will always take the positive root.*/
    complex_t return_value = {0.0f, 0.0f};
    double magnitude = complex_magnitude(base);
    return_value.real = sqrt((magnitude + base.real) / 2.0f);
    return_value.imaginary = sqrt((magnitude - base.real) / 2.0f);
    if (base.imaginary < 0)
    {
        return_value.imaginary = return_value.imaginary*-1.0f;
    }
    return return_value;
}

complex_t complex_exp(bool natural, complex_t base, complex_t exponent)
{
    /* (a + bi)^(c+di) = e^((c+di)*ln(a+bi))
       e^(a+bi) = (e^a)*(cos(b) + i*sin(b))
     */
    complex_t return_value = {0.0f, 0.0f};
    if (complex_magnitude(exponent) < FLOAT_ZERO_THRESHOLD)
    {
        /* If the exponent is 0, the answer is 1+0i */
        return_value.real = 1.0f;
        return return_value;
    }

    if (natural)
    {
        /* Ignore the base, solve for e^exponent. */
        return_value.real = exp(exponent.real)*cos(exponent.imaginary);
        return_value.imaginary = exp(exponent.real)*sin(exponent.imaginary);
    }
    else
    {
        if (complex_magnitude(base) < FLOAT_ZERO_THRESHOLD)
        {
            /* If the base is zero, the answer is zero */
            return_value.real = 0.0f;
            return_value.imaginary = 0.0f;
            return return_value;
        }
        complex_t log_base = {0.0f, 0.0f};
        complex_t combined_exponent = complex_log(true, log_base, base);
        combined_exponent = complex_multiply(exponent,combined_exponent);
        return_value.real = exp(combined_exponent.real)*cos(combined_exponent.imaginary);
        return_value.imaginary = exp(combined_exponent.real)*sin(combined_exponent.imaginary);
    }

    return return_value;
}

complex_t complex_log(bool natural, complex_t base, complex_t val)
{
    /* note that a+bi = r*e^(iT) in polar form
      log_(a + bi)_(c + di) = ln(c + di)/ln(a + bi)
      ln(a + bi) = ln(r*e^(iT))
                 = ln(r) + ln(e^iT)
                 = ln(r) + i*T
      if a == 0
          ln(bi) = (pi/2)*i + ln(b)
      if (mag(val) == 0)
          undefined
      ln(-a) = ln(a*e^(i*pi)) = ln(a) + pi*i
     */
    complex_t return_value = {0.0f, 0.0f};
    if (complex_magnitude(val) < FLOAT_ZERO_THRESHOLD)
    {
        /* If the value is zero, this goes to negative infinity. */
        return_value.real = -INFINITY;
        return return_value;
    }

    if (natural)
    {
        /* Ignore the base, use e as the base. */
        if (fabs(val.real) < FLOAT_ZERO_THRESHOLD)
        {
            double r = complex_magnitude(val);
            /* Log of a purely imaginary number. */
            if (val.imaginary >= 0.0f)
            {
                return_value.real = log(r);
                return_value.imaginary = M_PI/2.0f;
            }
            else
            {
                return_value.real = log(r);
                return_value.imaginary = -1.0f*M_PI/2.0f;
            }
        }
        else
        {
            double r = complex_magnitude(val);
            double theta = atan(val.imaginary/val.real);
            if (val.real < 0.0f && val.imaginary >= 0.0f)
            { //in quadrant 2, add pi to value
                theta = theta + M_PI;
            }
            else if (val.real < 0.0f && val.imaginary < 0.0f)
            { //in quadrant 3, subtract pi from the value
                theta = theta - M_PI;
            }
            return_value.real = log(r);
            return_value.imaginary = theta;
        }
    }
    else //Use the provided base value
    {
        if (complex_magnitude(base) < FLOAT_ZERO_THRESHOLD || fabs(complex_magnitude(base) - 1) < FLOAT_ZERO_THRESHOLD)
        {
            /* The base cannot be 0 or 1*/
            return_value.real = NAN;
            return_value.imaginary = NAN;
            return return_value;
        }
        complex_t numerator = {0.0f, 0.0f};
        complex_t denominator = {0.0f, 0.0f};
        double r_num = complex_magnitude(val);
        double theta_num = atan(val.imaginary/val.real);
        double r_denom = complex_magnitude(base);
        double theta_denom = atan(base.imaginary/base.real);
        if (val.real < 0)
        { //in quadrant 2/3, add pi to value
            theta_num = theta_num + M_PI;
        }
        if (base.real < 0)
        { //in quadrant 2/3, add pi to value
            theta_denom = theta_denom + M_PI;
        }
        numerator.real = log(r_num);
        numerator.imaginary = theta_num;
        denominator.real = log(r_denom);
        denominator.imaginary = theta_denom;
        return_value = complex_divide(numerator,denominator);
    }

    return return_value;
}

complex_t complex_sin(complex_t theta)
{
    /* From sin(x) = e^(ix) - e^(-ix)/2i
       And angle addition formulas
       We get sin(a + bi) = sin(a)cosh(b) + i*cos(a)sinh(b)
    */
    complex_t return_value = {0.0f, 0.0f};
    return_value.real = sin(theta.real)*cosh(theta.imaginary);
    return_value.imaginary = cos(theta.real)*sinh(theta.imaginary);
    return return_value;
}

complex_t complex_cos(complex_t theta)
{
    /* From cin(x) = e^(ix) + e^(-ix)/2i
       And angle addition formulas
       We get cos(a + bi) = cos(a)cosh(b) - i*sin(a)sinh(b)
    */
    complex_t return_value = {0.0f, 0.0f};
    return_value.real = cos(theta.real)*cosh(theta.imaginary);
    return_value.imaginary = -1.0f*sin(theta.real)*sinh(theta.imaginary);
    return return_value;
}

complex_t complex_tan(complex_t theta)
{
    /*
      Simply use that tan(theta) = sin(theta)/cos(theta).
      if cos(theta) is too small, we return infinity or negative infinity.
    */
    complex_t return_value = {0.0f, 0.0f};
    complex_t cos_theta = complex_cos(theta);
    complex_t sin_theta = complex_sin(theta);
    if (complex_magnitude(cos_theta) < FLOAT_ZERO_THRESHOLD)
    {
        return_value.real = INFINITY;
        return_value.imaginary = INFINITY;
        if ((cos_theta.real < 0 && sin_theta.real > 0) || (cos_theta.real > 0 && sin_theta.real < 0))
        {
            return_value.real = -INFINITY;
        }
        if ((cos_theta.imaginary < 0 && sin_theta.imaginary > 0) || (cos_theta.imaginary > 0 && sin_theta.imaginary < 0))
        {
            return_value.imaginary = -INFINITY;
        }
    }
    else
    {
        return_value = complex_divide(sin_theta,cos_theta);
    }

    return return_value;
}

complex_t complex_asin(complex_t val)
{
    /*
     sin^-1(x) = -i*ln(i*x +- sqrt(1-x^2))
     */
    complex_t return_value = {0.0f, 0.0f};
    complex_t my_i = {0.0f , 1.0f};
    complex_t my_1 = {1.0f , 0.0f};
    complex_t to_be_logged = complex_add(complex_multiply(my_i,val), complex_sqrt(complex_subtract(my_1,complex_multiply(val,val))));
    my_i.imaginary = -1.0f;
    return_value = complex_multiply(my_i,complex_log(true,my_1,to_be_logged));
    return return_value;
}

complex_t complex_acos(complex_t val)
{
    /*
     cos^-1(x) = -i*ln(x +- i*sqrt(1-x^2))
     We will take the positive root in the logarithm
     */
    complex_t return_value = {0.0f, 0.0f};
    complex_t my_i = {0.0f , 1.0f};
    complex_t my_1 = {1.0f , 0.0f};
    complex_t to_be_logged = complex_add(val, complex_multiply(my_i,complex_sqrt(complex_subtract(my_1,complex_multiply(val,val)))));
    my_i.imaginary = -1.0f;
    return_value = complex_multiply(my_i,complex_log(true,my_1,to_be_logged));
    return return_value;
}

complex_t complex_atan(complex_t val)
{
    /*
     tan^-1(x) = (i/2)*ln((i + x)/(i - x))
     */
    complex_t return_value = {0.0f, 0.0f};
    complex_t my_i = {0.0f , 1.0f};
    complex_t my_i_2 = {0.0f , 0.5f};
    /* Ensure that the division won't cause a divide-by-zero. */
    complex_t to_be_logged = complex_subtract(my_i,val);
    if (complex_magnitude(to_be_logged) < FLOAT_ZERO_THRESHOLD)
    {
        return_value.real = INFINITY;
        return_value.imaginary = INFINITY;
        return return_value;
    }
    to_be_logged = complex_divide(complex_add(my_i,val), to_be_logged);
    return_value = complex_multiply(my_i_2, complex_log(true,my_i,to_be_logged));
    return return_value;
}

complex_t complex_cosh(complex_t theta)
{
    /*
     cosh(a + bi) = cosh(a)*cos(b) + i*sinh(a)*sin(b)
     */
    complex_t return_value = {0.0f, 0.0f};
    return_value.real = cosh(theta.real)*cos(theta.imaginary);
    return_value.imaginary = sinh(theta.real)*sin(theta.imaginary);
    return return_value;
}

complex_t complex_sinh(complex_t theta)
{
    /*
     sinh(a + bi) = sinh(a)*cos(b) + i*cosh(a)*sin(b)
     */
    complex_t return_value = {0.0f, 0.0f};
    return_value.real = sinh(theta.real)*cos(theta.imaginary);
    return_value.imaginary = cosh(theta.real)*sin(theta.imaginary);
    return return_value;
}

complex_t complex_tanh(complex_t theta)
{
    /*
      Simply use that tanh(theta) = sinh(theta)/cosh(theta).
      if cosh(theta) is too small, we return infinity or negative infinity.
    */
    complex_t return_value = {0.0f, 0.0f};
    complex_t cosh_theta = complex_cosh(theta);
    complex_t sinh_theta = complex_sinh(theta);
    if (complex_magnitude(cosh_theta) < FLOAT_ZERO_THRESHOLD)
    {
        return_value.real = INFINITY;
        return_value.imaginary = INFINITY;
        if ((cosh_theta.real < 0 && sinh_theta.real > 0) || (cosh_theta.real > 0 && sinh_theta.real < 0))
        {
            return_value.real = -INFINITY;
        }
        if ((cosh_theta.imaginary < 0 && sinh_theta.imaginary > 0) || (cosh_theta.imaginary > 0 && sinh_theta.imaginary < 0))
        {
            return_value.imaginary = -INFINITY;
        }
    }
    else
    {
        return_value = complex_divide(sinh_theta,cosh_theta);
    }

    return return_value;
}

complex_t complex_acosh(complex_t val)
{
    /*
     cosh^-1(x) = ln(x +- sqrt(x^2 - 1))
     We'll use the positive root
     */
    complex_t my_1 = {1.0f, 0.0f};
    complex_t return_value = complex_log(true,my_1,complex_add(val,complex_sqrt(complex_subtract(complex_multiply(val,val),my_1))));
    return return_value;
}

complex_t complex_asinh(complex_t val)
{
    /*
     sinh^-1(x) = ln(x +- sqrt(x^2 + 1))
     We'll use the positive root
     */
    complex_t my_1 = {1.0f, 0.0f};
    complex_t return_value = complex_log(true,my_1,complex_add(val,complex_sqrt(complex_add(complex_multiply(val,val),my_1))));
    return return_value;
}

complex_t complex_atanh(complex_t val)
{
    /*
     tanh^-1(x) = (1/2)*(ln(1+x) - ln(1-x))
     */
    complex_t return_value = {0.0f, 0.0f};
    complex_t my_1 = {1.0f , 0.0f};
    complex_t my_1_2 = {0.5f , 0.0f};
    return_value = complex_multiply(my_1_2, complex_subtract(complex_log(true,my_1,complex_add(my_1,val)),complex_log(true,my_1,complex_subtract(my_1,val))));
    return return_value;
}

bool asp_array_add(const asp_array_t *addend_1, const asp_array_t *addend_2, asp_array_t **sum)
{
    /* Check that the arrays are not zero length, and that they have the same shape */
    if (addend_1->row_count == 0 ||
        addend_1->row_count != addend_2->row_count ||
        addend_1->column_count != addend_2->column_count)
    {
        return false;
    }

    if ((*sum) == NULL)
    {
        (*sum) = (asp_array_t *)mymalloc(sizeof(asp_array_t) + addend_1->row_count*MAX_INT(addend_1->column_count,1)*sizeof(complex_t));
        if ((*sum) == NULL)
        {
            return false;
        }
        (*sum)->row_count = addend_1->row_count;
        (*sum)->column_count = addend_1->column_count;
    }
    else if ((*sum)->row_count != addend_1->row_count || (*sum)->column_count != addend_1->column_count)
    {
        return false;
    }

    if ((*sum)->column_count > 0) //2D array
    {
        for (int row = 0; row < (*sum)->row_count; row++)
        {
            for (int column = 0; column < (*sum)->column_count; column++)
            {
                (*sum)->data[(row*(*sum)->column_count) + column] = complex_add(addend_1->data[(row*(*sum)->column_count) + column], addend_2->data[(row*(*sum)->column_count) + column]);
            }
        }
    }
    else //1D array
    {
        for (int row = 0; row < (*sum)->row_count; row++)
        {
            (*sum)->data[row] = complex_add(addend_1->data[row], addend_2->data[row]);
        }
    }

    return true;
}

/*
 *
 */
bool asp_array_subtract(const asp_array_t * minuend, const asp_array_t *subtrahend, asp_array_t **difference)
{
    /* Check that the arrays are not zero length, and that they have the same shape */
    if (minuend->row_count == 0 ||
        minuend->row_count != subtrahend->row_count ||
        minuend->column_count != subtrahend->column_count)
    {
        return false;
    }

    if (*difference == NULL)
    {
        (*difference) = (asp_array_t *)mymalloc(sizeof(asp_array_t) + minuend->row_count*MAX_INT(minuend->column_count,1)*sizeof(complex_t));
        if ((*difference) == NULL)
        {
            return false;
        }
        (*difference)->row_count = minuend->row_count;
        (*difference)->column_count = minuend->column_count;
    }
    else if ((*difference)->row_count != minuend->row_count || (*difference)->column_count != minuend->column_count)
    {
        return false;
    }

    if ((*difference)->column_count > 0) //2D array
    {
        for (int row = 0; row < (*difference)->row_count; row++)
        {
            for (int column = 0; column < (*difference)->column_count; column++)
            {
                (*difference)->data[(row*(*difference)->column_count) + column] = complex_subtract(minuend->data[(row*(*difference)->column_count) + column], subtrahend->data[(row*(*difference)->column_count) + column]);
            }
        }
    }
    else //1D array
    {
        for (int row = 0; row < (*difference)->row_count; row++)
        {
            (*difference)->data[row] = complex_subtract(minuend->data[row], subtrahend->data[row]);
        }
    }

    return true;
}

/*
 *
 */
bool asp_array_multiply(const asp_array_t * multiplicand, const asp_array_t *multiplier, asp_array_t **product)
{
    /* Check that matrices are valid */
    if (multiplicand->row_count == 0 || multiplier->row_count == 0)
    {
        return false;
    }

    if (multiplicand->column_count == 0 && multiplier->column_count == 0 &&
        multiplicand->row_count == multiplier->row_count)
    {
        /* If a1 is 1D and a2 is 1D with the same number of elements. Return a 2D array with 1 element. */
        if ((*product) == NULL)
        {
            (*product) = (asp_array_t *)mymalloc(sizeof(asp_array_t) + sizeof(complex_t));
            if ((*product) == NULL)
            {
                return false;
            }
            (*product)->row_count = 1;
            (*product)->column_count = 1;
        }
        else if ((*product)->row_count != 1 || (*product)->column_count != 1)
        {
            return false;
        }
        complex_t sum_value = {0.0f, 0.0f};
        for (int element = 0; element < multiplicand->row_count; element++)
        {
            sum_value = complex_add(sum_value, complex_multiply(multiplicand->data[element],multiplier->data[element]));
        }
        (*product)->data[0] = sum_value;
    }
    else if (multiplicand->column_count == 0 &&
             multiplicand->row_count == multiplier->row_count)
    {
        /* If a1 is 1D and a2 is 2D */
        /* Treat a1 as a row vector to be multiplied by a2 on the right, resulting in another row vector (as a 2D array). */
        if ((*product) == NULL)
        {
            (*product) = (asp_array_t *)mymalloc(sizeof(asp_array_t) + multiplier->column_count*sizeof(complex_t));
            if ((*product) == NULL)
            {
                return false;
            }
            (*product)->row_count = 1;
            (*product)->column_count = multiplier->column_count;
        }
        else if ((*product)->row_count != 1 || (*product)->column_count != multiplier->column_count)
        {
            return false;
        }

        for (int column_number = 0; column_number < multiplier->column_count; column_number++)
        {
            complex_t sum_value = {0.0f, 0.0f};
            for (int element = 0; element < multiplicand->row_count; element++)
            {
                sum_value = complex_add(sum_value, complex_multiply(multiplicand->data[element],multiplier->data[(element*multiplier->column_count) + column_number]));
            }
            (*product)->data[column_number] = sum_value;
        }
    }
    else if (multiplier->column_count == 0 &&
             multiplier->row_count == multiplicand->column_count)
    {
       /* If a1 is 2D and a2 is 1D */
       /* Treat a2 as a column vector to be multiplied by a1 on the left, resulting in another column vector */
        if ((*product) == NULL)
        {
            (*product) = (asp_array_t *)mymalloc(sizeof(asp_array_t) + multiplicand->row_count*sizeof(complex_t));
            if ((*product) == NULL)
            {
                return false;
            }
            (*product)->row_count = multiplicand->row_count;
            (*product)->column_count = 1;
        }
        else if ((*product)->row_count != multiplicand->row_count || (*product)->column_count != 1)
        {
                return false;
        }
        for (int row_number = 0; row_number < multiplicand->row_count; row_number++)
        {
            complex_t sum_value = {0.0f, 0.0f};
            for (int element = 0; element < multiplicand->column_count; element++)
            {
                sum_value = complex_add(sum_value, complex_multiply(multiplicand->data[(row_number*multiplicand->column_count) + element],multiplier->data[element]));
            }
            (*product)->data[row_number] = sum_value;
        }
    }
    else if ( multiplicand->column_count == multiplier->row_count )
    {
        /* If a1 is 2D and a2 is 2D */
        /* Construct and allocate result matrix based on input sizes. The size of an (M,N)*(N,P) product is a (M,P) matrix. */
        if ((*product) == NULL)
        {
            (*product) = (asp_array_t *)mymalloc(sizeof(asp_array_t) + multiplicand->row_count*multiplier->column_count*sizeof(complex_t));
            if ((*product) == NULL)
            {
                return false;
            }
            (*product)->row_count = multiplicand->row_count;
            (*product)->column_count = multiplier->column_count;
        }
        else if ((*product)->row_count != multiplicand->row_count || (*product)->column_count != multiplier->column_count)
        {
            return false;
        }

        /* Construct */
        for (int prod_row = 0; prod_row < (*product)->row_count; prod_row++)
        {
            for (int prod_column = 0; prod_column < (*product)->column_count; prod_column++)
            {
                complex_t sum_val = {0.0f, 0.0f};
                for (int sum_index = 0; sum_index < multiplicand->column_count; sum_index++)
                {
                    sum_val = complex_add(sum_val, complex_multiply(multiplicand->data[(prod_row*multiplicand->column_count) + sum_index], multiplier->data[(sum_index*multiplier->column_count) + prod_column]));
                }
                (*product)->data[(prod_row*(*product)->column_count) + prod_column] = sum_val;
            }
        }
    }
    else
    {
        /* Invalid sizes for multiplication. */
        return false;
    }

    return true;
}

/*
 *
 */
bool asp_array_scale(const asp_array_t *base, const complex_t factor, asp_array_t **scaled_array)
{
    if (base == NULL || base->row_count == 0)
    {
        /* Invalid input */
        return false;
    }

    /* Create output array. */
    if ((*scaled_array) == NULL)
    {
        (*scaled_array) = (asp_array_t *)mymalloc(sizeof(asp_array_t) + base->row_count*MAX_INT(base->column_count,1)*sizeof(complex_t));
        if ((*scaled_array) == NULL)
        {
            return false;
        }
        (*scaled_array)->row_count = base->row_count;
        (*scaled_array)->column_count = base->column_count;
    }
    else if ((*scaled_array)->row_count != base->row_count || (*scaled_array)->column_count != base->column_count)
    {
        return false;
    }

    if (base->column_count == 0)
    {
        /* 1D array */

        for (int index = 0; index < base->row_count; index++)
        {
            (*scaled_array)->data[index] = complex_multiply(base->data[index],factor);
        }
    }
    else
    {
        /* 2D array */
        for (int row = 0; row < base->row_count; row++)
        {
            for (int column = 0; column < base->column_count; column++)
            {
                (*scaled_array)->data[(row*base->column_count) + column] = complex_multiply(base->data[(row*base->column_count) + column],factor);
            }
        }
    }

    return true;
}

double asp_array_norm(const asp_array_t *array)
{
    if (array == NULL || array->row_count <= 0)
    {
        return 0.0f;
    }

    double norm_value = 0.0f;

    if (array->column_count <= 0)
    {
        /* 1D array. Iterate only over row number. */
        for (int index = 0; index < array->row_count; index++)
        {
            double mag = complex_magnitude(array->data[index]);
            norm_value += mag*mag;
        }
    }
    else
    {
        /* 2D array. Iterate over rows and columns. */
        for (int row = 0; row < array->row_count; row++)
        {
            for (int column = 0; column < array->column_count; column++)
            {
                double mag = complex_magnitude(array->data[(row*array->column_count) + column]);
                norm_value += mag*mag;
            }
        }
    }
    /* normal sqrt is safe to use since this is guaranteed to be a non-negative number. */
    return sqrt(norm_value);
}

complex_t asp_array_trace(const asp_array_t *array)
{
    complex_t trace_value = {0.0f, 0.0f};
    /* Only defined for square matrices. */
    if (array == NULL || array->row_count <= 0 || array->row_count != array->column_count)
    {
        return trace_value;
    }

    /* Iterate only over row number, as we are moving diagonally. */
    for (int row = 0; row < array->row_count; row++)
    {
        trace_value = complex_add(trace_value, array->data[(row*array->column_count) + row]);
    }

    return trace_value;
}

bool asp_array_transpose(const asp_array_t *array, bool make_conjugate, asp_array_t **transposed_array)
{
    if (array == NULL || array->row_count == 0)
    {
        /* Invalid input */
        return false;
    }

    /* Create output array. */
    if ((*transposed_array) == NULL)
    {
        (*transposed_array) = (asp_array_t *)mymalloc(sizeof(asp_array_t) + array->row_count*MAX_INT(array->column_count,1)*sizeof(complex_t));
        if ((*transposed_array) == NULL)
        {
            return false;
        }
        (*transposed_array)->row_count = MAX_INT(array->column_count,1);
        (*transposed_array)->column_count = array->row_count;
    }
    else if ((*transposed_array)->row_count != MAX_INT(array->column_count,1) || (*transposed_array)->column_count != array->row_count)
    {
        return false;
    }

    if (array->column_count == 0)
    {
        if (make_conjugate)
        {
            for (int data_value = 0; data_value < array->row_count; data_value++)
            {
                (*transposed_array)->data[data_value] = complex_conjugate(array->data[data_value]);
            }
        }
        else
        {
            /* 1D array. Memory will look exactly the same, just swapping its row_count and column_count. */
            memcpy((*transposed_array)->data,array->data,array->row_count*sizeof(complex_t));
        }
    }
    else
    {
        /* 2D array */
        for (int row = 0; row < array->row_count; row++)
        {
            for (int column = 0; column < array->column_count; column++)
            {
                if (make_conjugate)
                {
                    (*transposed_array)->data[(column*(*transposed_array)->column_count) + row] = complex_conjugate(array->data[(row*array->column_count) + column]);
                }
                else
                {
                    (*transposed_array)->data[(column*(*transposed_array)->column_count) + row] = array->data[(row*array->column_count) + column];
                }
            }
        }
    }

    return true;
}

bool asp_array_to_row_echelon(const asp_array_t *array, asp_array_t **row_echelon_array, complex_t *determinant)
{
    if (array == NULL || determinant == NULL ||
        array->row_count == 0 || array->column_count == 0)
    {
        /* row echelon form is only defined for 2D arrays. */
        return false;
    }

    /* Create output array. */
    if ((*row_echelon_array) == NULL)
    {
        (*row_echelon_array) = (asp_array_t *)mymalloc(sizeof(asp_array_t) + array->row_count*MAX_INT(array->column_count,1)*sizeof(complex_t));
        if ((*row_echelon_array) == NULL)
        {
            return false;
        }
        (*row_echelon_array)->column_count = MAX_INT(array->column_count,1);
        (*row_echelon_array)->row_count = array->row_count;
    }
    else if ((*row_echelon_array)->column_count != MAX_INT(array->column_count,1) || (*row_echelon_array)->row_count != array->row_count)
    {
        return false;
    }

    /* Initialize the row_echelon_array to be a copy of the input array. */
    memcpy((*row_echelon_array)->data, array->data, array->row_count*array->column_count*sizeof(complex_t));

    /* Initialize the determinant. */
    determinant->real = 1.0f;
    determinant->imaginary = 0.0f;

    /* For every column, we want to make sure that the corresponding row has a value of {1.0f, 0.0f}, and every row beneath that one is a {0.0f, 0.0f} */
    for (int column = 0; column < array->column_count; column++)
    {
        if (column >= array->row_count)
        {
            /* This is a non-square matrix with more columns than rows, we end here. */
            break;
        }
        /* Find a row with a non-zero element in this column. */
        int non_zero_row = -1;
        for (int row = column; row < array->row_count; row++)
        {
            if (complex_magnitude((*row_echelon_array)->data[(row*array->column_count) + column]) > FLOAT_ZERO_THRESHOLD)
            {
                non_zero_row = row;
                break;
            }
        }
        if (non_zero_row >= 0)
        {
            /* We can populate this column. */
            if (non_zero_row != column)
            {
                /* The first available non-zero row is not the current row, so we need to swap rows. */
                complex_t temp_row[array->column_count];
                memcpy(temp_row, &(*row_echelon_array)->data[column*array->column_count], sizeof(temp_row));
                memcpy(&(*row_echelon_array)->data[column*array->column_count], &(*row_echelon_array)->data[non_zero_row*array->column_count], sizeof(temp_row));
                memcpy(&(*row_echelon_array)->data[non_zero_row*array->column_count], temp_row, sizeof(temp_row));
                /* Swapping rows is equivalent to multiplying by a matrix with a determinant of {-1.0, 0.0}, so we multiply the determinant by that. */
                complex_t determinant_factor = {-1.0f, 0.0f};
                *determinant = complex_multiply(*determinant, determinant_factor);
            }
            /* We want to make the element in this diagonal element equal {1.0f, 0.0f}. */
            complex_t diagonal_value = (*row_echelon_array)->data[(column*array->column_count) + column];
            /* Divide this whole row by the diagonal element. */
            for (int column_index = 0; column_index < array->column_count; column_index++)
            {
                (*row_echelon_array)->data[(column*array->column_count) + column_index] = complex_divide((*row_echelon_array)->data[(column*array->column_count) + column_index], diagonal_value);
            }
            /* Dividing by this value is equivalent to multiplying by a matrix with a determinant of 1/diagonal_value. So we multiply our determinant by the diagonal value. */
            *determinant = complex_multiply(*determinant, diagonal_value);
            /* Now, we want to eliminate any values in this column below the current row. */
            for (int row = column+1; row < array->row_count; row++)
            {
                complex_t column_factor = (*row_echelon_array)->data[(row*array->column_count) + column];
                for (int column_index = 0; column_index < array->column_count; column_index++)
                {
                    (*row_echelon_array)->data[(row*array->column_count) + column_index] = complex_subtract((*row_echelon_array)->data[(row*array->column_count) + column_index],complex_multiply(column_factor,(*row_echelon_array)->data[(column*array->column_count) + column_index]));
                }
            }
        }
        else
        {
            /* If no row could be found, then this matrix has rank < ncolumns and is not invertible, so its determinant is zero. */
            determinant->real = 0.0f;
            determinant->imaginary = 0.0f;
        }
    }

    return true;
}

bool asp_array_to_reduced_row_echelon(const asp_array_t *array, asp_array_t **row_echelon_array, complex_t *determinant)
{

    if (array == NULL || determinant == NULL ||
        array->row_count == 0 || array->column_count == 0)
    {
        /* row echelon form is only defined for 2D arrays. */
        /* TODO: This may also require another look since reduced row echelon does not necessarily mean that the last row is left with values... reduced row echelon should go to identity.*/
        return false;
    }

    /* Create output array. */
    if ((*row_echelon_array) == NULL)
    {
        (*row_echelon_array) = (asp_array_t *)mymalloc(sizeof(asp_array_t) + array->row_count*MAX_INT(array->column_count,1)*sizeof(complex_t));
        if ((*row_echelon_array) == NULL)
        {
            return false;
        }
        (*row_echelon_array)->column_count = MAX_INT(array->column_count,1);
        (*row_echelon_array)->row_count = array->row_count;
    }
    else if ((*row_echelon_array)->column_count != MAX_INT(array->column_count,1) || (*row_echelon_array)->row_count != array->row_count)
    {
        return false;
    }

    /* Place the array in row echelon form. */
    if (!asp_array_to_row_echelon(array, row_echelon_array, determinant))
    {
        return false;
    }

    /* Get the reduced row echelon form from the row echelon form. */
    /* For every row except the last row (which should look like [0,0,0...,0,1] already) */
    for (int row = 0; row < array->row_count - 1; row++)
    {
        /* For every column on the right of the diagonal, except for the last column. */
        for (int column = row+1; column < array->column_count - 1; column++)
        {
            if (column >= array->row_count)
            {
                /* This is a non-square matrix with more columns than rows. We should break out and not process all of the columns on the right.*/
                break;
            }
            complex_t element_to_remove = (*row_echelon_array)->data[(row*array->column_count) + column];
            /* If this element is not zero. */
            if (complex_magnitude(element_to_remove) > FLOAT_ZERO_THRESHOLD)
            {
                /* From this row, subtract the row with a 1 in this column multiplied by the value in this column. */
                for (int column_index = 0; column_index < array->column_count; column_index++)
                {
                    (*row_echelon_array)->data[(row*array->column_count) + column_index] = complex_subtract((*row_echelon_array)->data[(row*array->column_count) + column_index], complex_multiply((*row_echelon_array)->data[(column*array->column_count) + column_index],element_to_remove));
                }
            }
        }
    }

    return true;
}

bool asp_solve_linear(const asp_array_t *matrix_A, const asp_array_t *vector_b, asp_array_t **vector_x)
{
    /* This function solves the equation Ax = b, if the system has a solution (if matrix A has full rank). */
    if (matrix_A == NULL ||
        vector_b == NULL ||
        vector_x == NULL ||
        matrix_A->row_count <= 0 ||
        matrix_A->row_count != matrix_A->column_count ||
        vector_b->row_count != matrix_A->column_count)
    {
        return false;
    }

    if ((*vector_x) == NULL)
    {
        (*vector_x) = (asp_array_t *)mymalloc(sizeof(asp_array_t) + matrix_A->column_count*sizeof(complex_t));
        if ((*vector_x) == NULL)
        {
            return false;
        }
        (*vector_x)->column_count = 1;
        (*vector_x)->row_count = matrix_A->column_count;
    }
    else if ((*vector_x)->column_count != 1 || (*vector_x)->row_count != matrix_A->column_count)
    {
        return false;
    }

    asp_array_t *augmented_matrix = (asp_array_t *)mymalloc(sizeof(asp_array_t) + (matrix_A->row_count+1)*(matrix_A->column_count+1)*sizeof(complex_t));
    if (augmented_matrix == NULL)
    {
        return false;
    }
    augmented_matrix->row_count = matrix_A->row_count + 1;
    augmented_matrix->column_count = matrix_A->column_count + 1;

    for (int row = 0; row < augmented_matrix->row_count; row++)
    {
        for (int column = 0; column < augmented_matrix->column_count; column++)
        {
            if (row == matrix_A->row_count)
            {
                if (column == matrix_A->column_count)
                {
                    complex_t new_value = {1.0f, 0.0f};
                    augmented_matrix->data[(row*augmented_matrix->column_count) + column] = new_value;
                }
                else
                {
                    complex_t new_value = {0.0f, 0.0f};
                    augmented_matrix->data[(row*augmented_matrix->column_count) + column] = new_value;
                }
            }
            else
            {
                if (column == matrix_A->column_count)
                {
                    augmented_matrix->data[(row*augmented_matrix->column_count) + column] = vector_b->data[row];
                }
                else
                {
                    augmented_matrix->data[(row*augmented_matrix->column_count) + column] = matrix_A->data[(row*matrix_A->column_count) + column];
                }
            }
        }
    }

    asp_array_t *row_echelon_array = NULL;
    complex_t determinant;
    if (!asp_array_to_reduced_row_echelon(augmented_matrix, &row_echelon_array, &determinant))
    {
        if (row_echelon_array != NULL)
        {
            myfree(row_echelon_array);
        }
        myfree(augmented_matrix);
        return false;
    }

    if (complex_magnitude(determinant) < FLOAT_ZERO_THRESHOLD)
    {
        /* A has insufficient rank, return zero.*/
        memset((*vector_x)->data,0,(*vector_x)->row_count*sizeof(complex_t));
    }
    else
    {
        for (int row = 0; row < (*vector_x)->row_count; row++)
        {
            /* Copy the last column of the augmented matrix into the X vector: this is the solution to our system of equations. */
            (*vector_x)->data[row] = row_echelon_array->data[(row * row_echelon_array->column_count) + (row_echelon_array->column_count - 1)];
        }
    }

    myfree(row_echelon_array);
    myfree(augmented_matrix);

    return true;
}

bool asp_solve_lstsq(const asp_array_t *matrix_A, asp_array_t *vector_b, asp_array_t **vector_x)
{
    /* This function attempts to solve the best fit to the equation Ax = b, if the system has linearly independent columns. */
    /* Note that this works for A e C(mxn), x e C(nx1), b e C(mx1). If m=n, this is the exact solution. */
    if (matrix_A == NULL ||
        vector_b == NULL ||
        vector_x == NULL ||
        matrix_A->row_count <= 0 ||
        matrix_A->column_count <= 0 ||
        vector_b->row_count != matrix_A->row_count ||
        (vector_b->column_count != 0 && vector_b->column_count != 1))
    {
        /* Vector b must have the correct number of elements and must be either a 1D array, or a column vector*/
        return false;
    }

    /* The solution to the least squares problem is achieved by solving the linear equation:
       A.T*A*x = A.T*b
       This is because to be the minimum solution, the error vector e= b-Ax must be orthogonal
       to the column space of A, so A.T*e = 0.
       A.T(b-Ax) = 0
       A.Tb - A.TAx = 0
       A.TAx = A.Tb*/

    asp_array_t *a_T = NULL;
    asp_array_t *a_T_a = NULL;
    asp_array_t *a_T_b = NULL;

    if (!asp_array_transpose(matrix_A, true, &a_T))
    {
        if (a_T != NULL)
        {
            myfree(a_T);
        }
        return false;
    }

    if (!asp_array_multiply(a_T, matrix_A, &a_T_a))
    {
        if (a_T != NULL)
        {
            myfree(a_T);
        }
        if (a_T_a != NULL)
        {
            myfree(a_T_a);
        }
        return false;
    }

    if (!asp_array_multiply(a_T, vector_b, &a_T_b))
    {
        if (a_T != NULL)
        {
            myfree(a_T);
        }
        if (a_T_a != NULL)
        {
            myfree(a_T_a);
        }
        if (a_T_b != NULL)
        {
            myfree(a_T_b);
        }
        return false;
    }

    if (!asp_solve_linear(a_T_a, a_T_b, vector_x))
    {
        if (a_T != NULL)
        {
            myfree(a_T);
        }
        if (a_T_a != NULL)
        {
            myfree(a_T_a);
        }
        if (a_T_b != NULL)
        {
            myfree(a_T_b);
        }
        return false;
    }

    /* Free arrays used for intermediate computation.*/
    if (a_T != NULL)
    {
        myfree(a_T);
    }
    if (a_T_a != NULL)
    {
        myfree(a_T_a);
    }
    if (a_T_b != NULL)
    {
        myfree(a_T_b);
    }
    return true;
}

bool asp_array_inverse(const asp_array_t *matrix_A, asp_array_t **matrix_inv)
{
    /* Computes the matrix inverse of A, if it exists.*/
    if (matrix_A == NULL ||
        matrix_A->row_count <= 0 ||
        matrix_A->row_count != matrix_A->column_count)
    {
        /* matrix_A is only invertible if it is square. Else we need a pseudo-inverse. */
        return false;
    }

    /* We want to make an augmented matrix, which we can then compute the row-echelon form of. If the main matrix can then be brought to Identity, then it is invertible. Else it is not. */
    asp_array_t *augmented_matrix = (asp_array_t *)mymalloc(sizeof(asp_array_t) + matrix_A->row_count*(2*matrix_A->column_count)*sizeof(complex_t));
    if (augmented_matrix == NULL)
    {
        return false;
    }
    augmented_matrix->row_count = matrix_A->row_count;
    augmented_matrix->column_count = 2*matrix_A->column_count;

    for (int row = 0; row < augmented_matrix->row_count; row++)
    {
        for (int column = 0; column < augmented_matrix->column_count; column++)
        {
            if (column >= matrix_A->column_count)
            {
                /* Populate the augmented columns with an nxn identity matrix. */
                complex_t identity_value = {0.0f, 0.0f};
                if (row == column - matrix_A->column_count)
                {
                    identity_value.real = 1.0f;
                }
                augmented_matrix->data[(row*augmented_matrix->column_count) + column] = identity_value;
            }
            else
            {
                augmented_matrix->data[(row*augmented_matrix->column_count) + column] = matrix_A->data[(row*matrix_A->column_count) + column];
            }
        }
    }

    /* Compute the row_echelon form of the augmented matrix. */
    asp_array_t *row_echelon_array = NULL;
    /* This determinant is not to be used since determinants are only defined for square matrices. */
    complex_t determinant;
    if (!asp_array_to_reduced_row_echelon(augmented_matrix, &row_echelon_array, &determinant))
    {
        if (row_echelon_array != NULL)
        {
            myfree(row_echelon_array);
        }
        myfree(augmented_matrix);
        return false;
    }

    /* We no longer need the augmented matrix. */
    myfree(augmented_matrix);

    /* Attempt to get the row_echelon_array into reduced_row_echelon form. */
    for (int row = 0; row < row_echelon_array->row_count; row++)
    {
        /* Check if the leading value is a 1. If not, the inverse does not exist. */
        if (fabs(row_echelon_array->data[(row*row_echelon_array->column_count) + row].real - 1.0f) > FLOAT_ZERO_THRESHOLD ||
            fabs(row_echelon_array->data[(row*row_echelon_array->column_count) + row].imaginary) > FLOAT_ZERO_THRESHOLD)
        {
            /* The row echelon form does not go to identity, and so the matrix inverse does not exist. Don't error, just return Null. */
            myfree(row_echelon_array);
            return true;
        }
        for (int col = row+1; col < matrix_A->column_count; col++)
        {
            /* For we want all of the remaining elements of the left square half of the matrix to go to zero. */
            if (complex_magnitude(row_echelon_array->data[(row*row_echelon_array->column_count) + col]) > FLOAT_ZERO_THRESHOLD)
            {
                /* Subtract the row from below us that would make this column zero. */
                complex_t factor = row_echelon_array->data[(row*row_echelon_array->column_count) + col];
                for (int col_subtracted = col; col_subtracted < row_echelon_array->column_count; col_subtracted++)
                {
                    row_echelon_array->data[(row*row_echelon_array->column_count) + col_subtracted] = complex_subtract(row_echelon_array->data[(row*row_echelon_array->column_count) + col_subtracted], row_echelon_array->data[(col*row_echelon_array->column_count) + col_subtracted]);
                }
            }
        }
    }

    /* At this point we know that the inverse exists, and it should be in the augmented portion of the row_echelon_array. */
    if ((*matrix_inv) == NULL)
    {
        (*matrix_inv) = (asp_array_t *)mymalloc(sizeof(asp_array_t) + matrix_A->row_count*matrix_A->column_count*sizeof(complex_t));
        if ((*matrix_inv) == NULL)
        {
            myfree(row_echelon_array);
            return false;
        }
        (*matrix_inv)->column_count = matrix_A->column_count;
        (*matrix_inv)->row_count = matrix_A->row_count;
    }
    else if ((*matrix_inv)->column_count != matrix_A->column_count || (*matrix_inv)->row_count != matrix_A->row_count)
    {
        myfree(row_echelon_array);
        return false;
    }

    for (int row = 0; row < row_echelon_array->row_count; row++)
    {
        /* Copy this rows augmented portion into the new array. */
        memcpy(&(*matrix_inv)->data[row*matrix_A->column_count], &row_echelon_array->data[(row*row_echelon_array->column_count) + matrix_A->column_count], matrix_A->column_count*sizeof(complex_t));
    }

    myfree(row_echelon_array);
    return true;
}

bool asp_array_dot(const asp_array_t *vector_a, const asp_array_t *vector_b, bool conjugate, complex_t *dot_product)
{
    /* Dot product only defined for 1D input vectors of the same length. Else, use matmul. */
    if (vector_a == NULL || vector_b == NULL || dot_product == NULL ||
        vector_a->column_count != 0 || vector_b->column_count != 0 || vector_a->row_count <= 0 ||
        vector_a->row_count != vector_b->row_count)
    {
        return false;
    }

    dot_product->real = 0.0f;
    dot_product->imaginary = 0.0f;
    for (int index = 0; index < vector_a->row_count; index++)
    {
        if (conjugate)
        {
            *dot_product = complex_add(*dot_product, complex_multiply(complex_conjugate(vector_a->data[index]), vector_b->data[index]));
        }
        else
        {
            *dot_product = complex_add(*dot_product, complex_multiply(vector_a->data[index], vector_b->data[index]));
        }
    }

    return true;
}

bool asp_array_cross(const asp_array_t *vector_a, const asp_array_t *vector_b, asp_array_t **vector_x)
{
    /* This function calculates the cross product of vectors a and b. This is only defined for 1D vectors in 3 dimensions. */
    if (vector_a == NULL || vector_b == NULL || vector_x == NULL ||
        vector_a->row_count <= 0 || vector_a->column_count != 0 || vector_b->column_count != 0 ||
        vector_a->row_count != 3 || vector_b->row_count != vector_a->row_count)
    {
        return false;
    }

    if ((*vector_x) == NULL)
    {
        (*vector_x) = (asp_array_t *)mymalloc(sizeof(asp_array_t) + vector_a->row_count*sizeof(complex_t));
        if ((*vector_x) == NULL)
        {
            return false;
        }
        (*vector_x)->column_count = 0;
        (*vector_x)->row_count = vector_a->row_count;
    }
    else if ((*vector_x)->column_count != 0 || (*vector_x)->row_count != vector_a->row_count)
    {
        return false;
    }

    (*vector_x)->data[0] = complex_subtract(complex_multiply(vector_a->data[1], vector_b->data[2]), complex_multiply(vector_a->data[2], vector_b->data[1]));
    (*vector_x)->data[1] = complex_subtract(complex_multiply(vector_a->data[2], vector_b->data[0]), complex_multiply(vector_a->data[0], vector_b->data[2]));
    (*vector_x)->data[2] = complex_subtract(complex_multiply(vector_a->data[0], vector_b->data[1]), complex_multiply(vector_a->data[1], vector_b->data[0]));

    return true;
}

bool qr_factorization(const asp_array_t *matrix_A, asp_array_t **matrix_Q, asp_array_t **matrix_R)
{
    /* Computes the decomposition of matrix A into A=Q*R of an orthonormal matrix Q and an upper triangular matrix R.*/

    if (matrix_A == NULL || matrix_A->column_count <= 0 || matrix_A->row_count <= 0)
    {
        /* Matrix is NULL or is not a valid 2D array */
        return false;
    }

    /* Determine shape of output arrays. For A=mxn:
       If m=n: Q=mxm, R=mxm.
       If m>n: Q=mxm, R=mxn.
       If m<n: Q=mxn, R=nxn.*/

    int Q_num_cols = 0;
    int Q_num_rows = 0;
    int R_num_cols = 0;
    int R_num_rows = 0;

    if (matrix_A->row_count >= matrix_A->column_count)
    {
        Q_num_cols = matrix_A->row_count;
        Q_num_rows = matrix_A->row_count;
        R_num_cols = matrix_A->column_count;
        R_num_rows = matrix_A->row_count;
    }
    else
    {
        /* matrix_A->row_count < matrix_A->column_count */
        Q_num_cols = matrix_A->column_count;
        Q_num_rows = matrix_A->row_count;
        R_num_cols = matrix_A->column_count;
        R_num_rows = matrix_A->column_count;
    }

    /* Allocate the output arrays. */
    if ((*matrix_Q) == NULL)
    {
        (*matrix_Q) = (asp_array_t *)mymalloc(sizeof(asp_array_t) + Q_num_rows*Q_num_cols*sizeof(complex_t));
        if ((*matrix_Q) == NULL)
        {
            return false;
        }
        (*matrix_Q)->column_count = Q_num_cols;
        (*matrix_Q)->row_count = Q_num_rows;
    }
    else if ((*matrix_Q)->column_count != Q_num_cols || (*matrix_Q)->row_count != Q_num_rows)
    {
        return false;
    }

    if ((*matrix_R) == NULL)
    {
        (*matrix_R) = (asp_array_t *)mymalloc(sizeof(asp_array_t) + R_num_rows*R_num_cols*sizeof(complex_t));
        if ((*matrix_R) == NULL)
        {
            return false;
        }
        (*matrix_R)->column_count = R_num_cols;
        (*matrix_R)->row_count = R_num_rows;
    }
    else if ((*matrix_R)->column_count != R_num_cols || (*matrix_R)->row_count != R_num_rows)
    {
        return false;
    }

    /* Compute special cases. */
    if (matrix_A->row_count == 1)
    {
        /* Special case where the row count is 1. Q = {1}, R = A */
        complex_t q1 = {1.0f, 0.0f};
        (*matrix_Q)->data[0] = q1;
        memcpy((*matrix_R)->data, matrix_A->data, matrix_A->column_count*sizeof(complex_t));
        /* Return a success without performing the full algorithm. */
        return true;
    }
    else if (matrix_A->column_count == 1)
    {
        /* Special case where the column count is 1. Q = A/magnitude(A), R = {magnitude(A)}*/
        double mag_A = asp_array_norm(matrix_A);
        if (mag_A < FLOAT_ZERO_THRESHOLD)
        {
            complex_t r1 = {mag_A, 0.0f};
            complex_t factor = {1.0f/mag_A, 0.0f};
            (*matrix_R)->data[0] = r1;
            if (!asp_array_scale(matrix_A, factor, matrix_Q))
            {
                return false;
            }
        }
        else
        {
            memset((*matrix_R)->data,0,sizeof(complex_t));
            memset((*matrix_Q)->data,0,matrix_A->row_count*sizeof(complex_t));
        }
        /* Return a success without performing the full algorithm. */
        return true;
    }

    /* A is mxn, with m,n > 1. We can now compute the QR factorization. */
    /*
    for columns of A = [ a1 ... an]. If A has more columns than rows, this is only done up to the maximum number of rows (Q will come out square)
                                     If A has more rows than columns, this is done for all columns, and Q will come out tall and skinny
                                     If A is square, Q will come out square
    {
        if a1 -> u1 = a1
        else -> ui = ai - projection(ai,ui-1) - projection(ai,ui-2) - ... - projection(ai,u1)

        Q[:,i] = ui/magnitude(ui) or zero col if magnitude(ui) < threshold
    }

    with Q defined, we now can compute R as
    R = conjugate_transpose(Q)*A;
    */

    for (int col = 0; col < MAX_INT(matrix_A->row_count, matrix_A->column_count); col++)
    {
        complex_t A_i[matrix_A->row_count];
        complex_t u_i[matrix_A->row_count];
        for (int row = 0; row < matrix_A->row_count; row++)
        {
            A_i[row] = matrix_A->data[(row*matrix_A->column_count) + col];
            u_i[row] = A_i[row];
        }

        if (col != 0)
        {
            /* compute projection of this column on the previous u_i columns */
            for (int previous_column = 0; previous_column < col; previous_column++)
            {
                /* Projection of v on u is v_T*u/magnitude(u) * u. Fortunately, uprev should be normalized since it's already in Q, so we should be able to simply compute the dot product of v with u and use that to scale u*/
                complex_t scaling_factor = {0.0f, 0.0f};
                for (int row = 0; row < matrix_A->row_count; row++)
                {
                    scaling_factor = complex_add(scaling_factor,complex_multiply(A_i[row],complex_conjugate((*matrix_Q)->data[(row * (*matrix_Q)->column_count) + previous_column])));
                }

                /* Subtract the scaled column from the current u_i */
                for (int row = 0; row < matrix_A->row_count; row++)
                {
                    u_i[row] = complex_subtract(u_i[row], complex_multiply(scaling_factor, (*matrix_Q)->data[(row * (*matrix_Q)->column_count) + previous_column]));
                }
            }
        }

        /* Compute the magnitude of the column that we've found*/
        double magnitude_ui = 0.0f;
        for (int row = 0; row < matrix_A->row_count; row++)
        {
            double complex_mag = complex_magnitude(u_i[row]);
            magnitude_ui += complex_mag*complex_mag;
        }

        /* normal sqrt is safe to use since this is guaranteed to be a non-neative number. */
        magnitude_ui = sqrt(magnitude_ui);

        if (magnitude_ui < FLOAT_ZERO_THRESHOLD)
        {
            /* set column of Q equal to zero */
            for (int row = 0; row < (*matrix_Q)->row_count; row++)
            {
                complex_t val = {0.0f, 0.0f};
                (*matrix_Q)->data[(row*(*matrix_Q)->column_count) + col] = val;
            }
        }
        else
        {
            /* set column of Q equal to u_i/magnitude_ui */
            for (int row = 0; row < (*matrix_Q)->row_count; row++)
            {
                complex_t val = {1.0f/magnitude_ui, 0.0f};
                (*matrix_Q)->data[(row*(*matrix_Q)->column_count) + col] = complex_multiply(val, u_i[row]);
            }
        }
    }

    /* At this point matrix_Q is calculated. Now we need matrix_R = matrix_Q_T*matrix_A*/
    /* Make a temporary place to hold Q_T and perform the computation. */
    asp_array_t *Q_t = NULL;

    if (!asp_array_transpose((*matrix_Q), true, &Q_t))
    {
        if (Q_t != NULL)
        {
            myfree(Q_t);
        }
        return false;
    }

    if (!asp_array_multiply(Q_t, matrix_A, matrix_R))
    {
        if (Q_t != NULL)
        {
            myfree(Q_t);
        }
        return false;
    }

    myfree(Q_t);

    return true;
}

bool compute_eigen_values(const asp_array_t *matrix_A, complex_t *eigen_values, asp_array_t **eigen_vectors)
{
    /* This computes the eigenvalues of a matrix A.
       Note for this to be true, the matrix A must be a square matrix.
       This should be done by using ARPACK, or by implementing our own QR algorithm to compute the eigenvalues.*/
    if (matrix_A == NULL || eigen_values == NULL ||
        matrix_A->row_count <= 0 || matrix_A->row_count != matrix_A->column_count)
    {
        /* Must provide a square 2D matrix and an empty list to hold the eigen values */
        return false;
    }

    /* special case of a 1x1 matrix (a scalar) */
    if (matrix_A->row_count == 1)
    {
        eigen_values[0] = matrix_A->data[0];
        return true;
    }

    /* Initialize the eigen_vectors to be empty. */
    if ((*eigen_vectors) == NULL)
    {
        (*eigen_vectors) = (asp_array_t *)mymalloc(sizeof(asp_array_t) + matrix_A->row_count*matrix_A->column_count*sizeof(complex_t));
        if ((*eigen_vectors) == NULL)
        {
            return false;
        }
        (*eigen_vectors)->column_count = matrix_A->column_count;
        (*eigen_vectors)->row_count = matrix_A->row_count;
    }
    else if ((*eigen_vectors)->column_count != matrix_A->column_count || (*eigen_vectors)->row_count != matrix_A->row_count)
    {
        return false;
    }
    memset((*eigen_vectors)->data,0,matrix_A->row_count*matrix_A->column_count*sizeof(complex_t));
    for (int row = 0; row < (*eigen_vectors)->row_count; row++)
    {
        complex_t unit_value = {1.0f, 0.0f};
        (*eigen_vectors)->data[(row*(*eigen_vectors)->column_count) + row] = unit_value;
    }

    /* Initialize list of eigenvalues to be empty. */
    memset(eigen_values,0,matrix_A->row_count*sizeof(complex_t));

    asp_array_t *matrix_Q = NULL;
    asp_array_t *matrix_R = NULL;
    asp_array_t *matrix_A_updated = NULL;

    /* Initially, set up matrix_A_updated = matrix_A */
    matrix_A_updated = (asp_array_t *)mymalloc(sizeof(asp_array_t) + matrix_A->row_count*matrix_A->column_count*sizeof(complex_t));
    if (matrix_A_updated == NULL)
    {
        return false;
    }
    memcpy(matrix_A_updated,matrix_A,sizeof(asp_array_t) + matrix_A->row_count*matrix_A->column_count*sizeof(complex_t));

    /* We will iteratively update the matrix A towards its schur form by performing qr factorization. */
    for (int i = 0; i < EIG_QR_MAX_ITERATIONS; i++)
    {
        /* Compute Q_k and R_k from A_k*/
        if (!qr_factorization(matrix_A_updated, &matrix_Q, &matrix_R))
        {
            if (matrix_Q != NULL)
            {
                myfree(matrix_Q);
            }
            if (matrix_R != NULL)
            {
                myfree(matrix_R);
            }
            if (matrix_A_updated != NULL)
            {
                myfree(matrix_A_updated);
            }
            return false;
        }

        /* Compute A_k+1 = R_k*Q_k*/
        if (!asp_array_multiply(matrix_R, matrix_Q, &matrix_A_updated))
        {
            if (matrix_Q != NULL)
            {
                myfree(matrix_Q);
            }
            if (matrix_R != NULL)
            {
                myfree(matrix_R);
            }
            if (matrix_A_updated != NULL)
            {
                myfree(matrix_A_updated);
            }
            return false;
        }

        bool within_tolerance = true;
        /* Check if we've done enough iterations such that we are close enough to the schur form. */
        for (int row = 1; row < matrix_A_updated->row_count; row++)
        {
            /* Compute sum of elements up to and excluding the current column and the column preceding this column. */
            complex_t total_sum = {0.0f, 0.0f};
            for (int col = 0; col < row - 1; col ++)
            {
                /* Here we compute the sum of the below-diagonal elements, exlcuding the directly off diagonal elements as these could be part of a complex-valued eigenvalue. */
                total_sum = complex_add(total_sum, matrix_A_updated->data[(row*matrix_A_updated->column_count) + col]);
            }
            if (complex_magnitude(total_sum) >= EIG_QR_ROW_THRESHOLD)
            {
                /* If the sum of the below-diagonal elements is too large, perform another iteration. */
                within_tolerance = false;
            }
            if (complex_magnitude(matrix_A_updated->data[(row*matrix_A_updated->column_count) + row - 1]) >= EIG_QR_ROW_THRESHOLD &&
                i < 3*matrix_A_updated->row_count)
            {
                /* If there's an off diagonal element, this may correspond to a complex value, but it might also just require us to iterate more times.
                   rather than compute this every time, we'll run a minimum number of iterations to accept complex values*/
                within_tolerance = false;
            }
            if (row >= 2 &&
                complex_magnitude(matrix_A_updated->data[((row - 1)*matrix_A_updated->column_count) + row - 2]) >= EIG_QR_ROW_THRESHOLD &&
                complex_magnitude(matrix_A_updated->data[(row*matrix_A_updated->column_count) + row - 1]) >= EIG_QR_ROW_THRESHOLD)
            {
                /* Two off-diagonal elements cannot be "adjacent" to each other since complex valued eigenvalues will come in pairs in the schur form, leaving a gap between off-diagonal elements. */
                within_tolerance = false;
            }
        }

        if (within_tolerance)
        {
            /* All of the rows are sufficiently reduced. */
            break;
        }
    }

    /* For each row, we want to extract the eigenvalue. */
    for (int row = 0; row < matrix_A_updated->row_count; row++)
    {
        if (row == matrix_A_updated->row_count - 1)
        {
            /* This is the last row. Add the element to the end of eigenvalues list. */
            eigen_values[row] = matrix_A_updated->data[(row*matrix_A_updated->column_count) + row];
        }
        else if ( complex_magnitude(matrix_A_updated->data[((row+1)*matrix_A_updated->column_count) + row]) > EIG_QR_COMPLEX_ANSWER_THRESHOLD)
        {
            complex_t a = matrix_A_updated->data[(row*matrix_A_updated->column_count) + row];
            complex_t b = matrix_A_updated->data[(row*matrix_A_updated->column_count) + row + 1];
            complex_t c = matrix_A_updated->data[((row+1)*matrix_A_updated->column_count) + row];
            complex_t d = matrix_A_updated->data[((row+1)*matrix_A_updated->column_count) + row + 1];
            complex_t four = {4.0f, 0.0f};
            complex_t two = {2.0f, 0.0f};
            complex_t eig = complex_divide(complex_add(complex_add(a,d), complex_sqrt(complex_subtract(complex_multiply(complex_add(a,d),complex_add(a,d)),complex_multiply(four,complex_subtract(complex_multiply(a,d),complex_multiply(b,c)))))),two);
            eigen_values[row] = eig;
            eig.imaginary = -1.0f*eig.imaginary;
            eigen_values[row+1] = eig;
            row++;
        }
        else
        {
            /* The eigenvalue should lie on the diagonal. */
            eigen_values[row] = matrix_A_updated->data[(row*matrix_A_updated->column_count) + row];
        }
    }

    /* Create temporary arrays used for eigenvector computation. */
    asp_array_t *a_minus_lambdaI = (asp_array_t *)mymalloc(sizeof(asp_array_t) + matrix_A->row_count*matrix_A->column_count*sizeof(complex_t));
    if (a_minus_lambdaI == NULL)
    {
        if (matrix_Q != NULL)
        {
            myfree(matrix_Q);
        }
        if (matrix_R != NULL)
        {
            myfree(matrix_R);
        }
        if (matrix_A_updated != NULL)
        {
            myfree(matrix_A_updated);
        }
        if (a_minus_lambdaI != NULL)
        {
            myfree(a_minus_lambdaI);
        }
        return false;
    }
    a_minus_lambdaI->row_count = matrix_A->row_count;
    a_minus_lambdaI->column_count = matrix_A->column_count;

    asp_array_t *intermediate_column = mymalloc(sizeof(asp_array_t) + matrix_A->row_count*sizeof(complex_t));
    if (intermediate_column == NULL)
    {
        if (matrix_Q != NULL)
        {
            myfree(matrix_Q);
        }
        if (matrix_R != NULL)
        {
            myfree(matrix_R);
        }
        if (matrix_A_updated != NULL)
        {
            myfree(matrix_A_updated);
        }
        if (a_minus_lambdaI != NULL)
        {
            myfree(a_minus_lambdaI);
        }
        if (intermediate_column != NULL)
        {
            myfree(intermediate_column);
        }
        return false;
    }
    intermediate_column->row_count = matrix_A->row_count;
    intermediate_column->column_count = 1;

    /* Iterate through all of the eigenvalues and compute the corresponding eigen vectors */
    for (int eig_val_index = 0; eig_val_index < matrix_A->column_count; eig_val_index++)
    {
        /* Initialize the matrix to be the initial matrix minus the eigenvalues on the diagonal. */
        memset(a_minus_lambdaI->data,0,matrix_A->row_count*matrix_A->column_count*sizeof(complex_t));
        for (int row = 0; row < a_minus_lambdaI->row_count; row++)
        {
            a_minus_lambdaI->data[(row*a_minus_lambdaI->column_count) + row] = eigen_values[eig_val_index];
        }
        memset(intermediate_column->data,0,matrix_A->row_count*sizeof(complex_t));

        if (!asp_array_subtract(matrix_A, a_minus_lambdaI, &a_minus_lambdaI))
        {
            /* Some error with the subtraction */
            if (matrix_Q != NULL)
            {
                myfree(matrix_Q);
            }
            if (matrix_R != NULL)
            {
                myfree(matrix_R);
            }
            if (matrix_A_updated != NULL)
            {
                myfree(matrix_A_updated);
            }
            if (a_minus_lambdaI != NULL)
            {
                myfree(a_minus_lambdaI);
            }
            if (intermediate_column != NULL)
            {
                myfree(intermediate_column);
            }
            return false;
        }

        /* Check if this eigenvalue has "zero columns", indicating that there exists an eigenvector pointed in that direction. */
        int multiplicity = 0;
        for (int column = 0; column < a_minus_lambdaI->column_count; column++)
        {
            for (int row = 0; row < a_minus_lambdaI->row_count; row++)
            {
                intermediate_column->data[row] = a_minus_lambdaI->data[(row*a_minus_lambdaI->column_count) + column];
            }
            /* Check if columns are empty after subtracting the eigenvalue */
            if (asp_array_norm(intermediate_column) <= FLOAT_ZERO_THRESHOLD)
            {
                /* Increment multiplicity and set an eigenvector pointed in that direction */
                complex_t unity = {1.0f, 0.0f};
                (*eigen_vectors)->data[(column*(*eigen_vectors)->column_count) + eig_val_index + multiplicity] = unity;
                multiplicity++;
            }
        }
        if (multiplicity > 0)
        {
            /* we've found a zero column, increment eig_val_index by the multiplicity and continue */
            eig_val_index = eig_val_index + (multiplicity - 1);
            continue;
        }

        int start_row = 0;
        for (int column = 0; column < a_minus_lambdaI->column_count - 1; column++)
        {
            start_row = column+1;
            if (complex_magnitude(a_minus_lambdaI->data[(column*a_minus_lambdaI->column_count) + column]) <= FLOAT_ZERO_THRESHOLD)
            {
                /* We've found the break in the diagonals, exit out at this column. */
                start_row--;
                break;
            }

            for (int row = column; row < a_minus_lambdaI->row_count; row++)
            {
                if (complex_magnitude(a_minus_lambdaI->data[(row*a_minus_lambdaI->column_count) + column]) > FLOAT_ZERO_THRESHOLD)
                {
                    complex_t value_at_column = a_minus_lambdaI->data[(row*a_minus_lambdaI->column_count) + column];
                    for (int selection_column = 0; selection_column < a_minus_lambdaI->column_count; selection_column++)
                    {
                        a_minus_lambdaI->data[(row*a_minus_lambdaI->column_count) + selection_column] = complex_divide(a_minus_lambdaI->data[(row*a_minus_lambdaI->column_count) + selection_column],value_at_column);
                    }
                    if (row > column)
                    {
                        /* It has been made ==1 due to the previous loop, subtract the row with the diagonal element of interest (A-lI[row] = A-lI[row] - A-lI[col]) */
                        for (int selection_column = 0; selection_column < a_minus_lambdaI->column_count; selection_column++)
                        {
                            a_minus_lambdaI->data[(row*a_minus_lambdaI->column_count) + selection_column] = complex_subtract(a_minus_lambdaI->data[(row*a_minus_lambdaI->column_count) + selection_column], a_minus_lambdaI->data[(column*a_minus_lambdaI->column_count) + selection_column]);
                        }
                    }
                }
            }

        }

        memset(intermediate_column->data,0,matrix_A->row_count*sizeof(complex_t));
        intermediate_column->data[start_row].real = 1.0f;
        for (int row = start_row - 1; row >= 0; row--)
        {
            /* intermediate_column->data[row] = matmul(-1.0f*A_minus_my_I[row],eigen_vector as it is right now) */
            complex_t row_value = {0.0f, 0.0f};
            for (int index = 0; index < a_minus_lambdaI->column_count; index++)
            {
                complex_t matrix_value = {-1.0f*a_minus_lambdaI->data[(row*a_minus_lambdaI->column_count) + index].real, -1.0f*a_minus_lambdaI->data[(row*a_minus_lambdaI->column_count) + index].imaginary};
                row_value = complex_add(row_value, complex_multiply(matrix_value,intermediate_column->data[index]));
            }
            intermediate_column->data[row] = row_value;
        }

        /* normalize eigen_vector and make sure it's in the eigen_vectors set */
        double row_magnitude = asp_array_norm(intermediate_column);
        if (row_magnitude > FLOAT_ZERO_THRESHOLD)
        {
            complex_t row_mag_complex = {1.0f/row_magnitude, 0.0f};
            asp_array_scale(intermediate_column, row_mag_complex, &intermediate_column);
        }
        for (int row = 0; row < (*eigen_vectors)->row_count; row++)
        {
            (*eigen_vectors)->data[(row*(*eigen_vectors)->column_count) + eig_val_index] = intermediate_column->data[row];
        }
    }

    /* Free matrices used solely for the computation. */
    if (matrix_Q != NULL)
    {
        myfree(matrix_Q);
    }
    if (matrix_R != NULL)
    {
        myfree(matrix_R);
    }
    if (matrix_A_updated != NULL)
    {
        myfree(matrix_A_updated);
    }
    if (a_minus_lambdaI != NULL)
    {
        myfree(a_minus_lambdaI);
    }
    if (intermediate_column != NULL)
    {
        myfree(intermediate_column);
    }
    return true;
}

bool singular_value_decomposition(const asp_array_t *matrix_A, asp_array_t **matrix_U, asp_array_t **matrix_S, asp_array_t **matrix_V)
{
    /* This gets the decomposition of the m*n matrix A = U*S*V_T,
       with U being the m*r matrix of left-singular vectors,
       S being the r*r diagonal matrix of singular values,
       and V being the r*n matrix of right singular values. */
    if (matrix_A == NULL || matrix_U == NULL || matrix_S == NULL || matrix_V == NULL ||
        matrix_A->row_count <= 0 || matrix_A->column_count <= 0)
    {
        /* Must provide a square 2D matrix and an empty list to hold the eigen values */
        return false;
    }

    /* Since S is rxr, an unknown number of singular values, preallocated matrices are not supported */
    if ((*matrix_U) != NULL || (*matrix_S) != NULL || (*matrix_V) != NULL)
    {
        return false;
    }

    //Step 1: Compute A_T and A_T*A
    asp_array_t *a_T = NULL;
    asp_array_t *a_T_a = NULL;

    if (!asp_array_transpose(matrix_A, true, &a_T))
    {
        if (a_T != NULL)
        {
            myfree(a_T);
        }
        return false;
    }

    if (!asp_array_multiply(a_T, matrix_A, &a_T_a))
    {
        if (a_T != NULL)
        {
            myfree(a_T);
        }
        if (a_T_a != NULL)
        {
            myfree(a_T_a);
        }
        return false;
    }

    //Step 2: Determine the eigenvalues of A_T*A and sort these in descending oder, in the absolute sense. Square roots these to obtain the singular values of A
    complex_t eigenvalues[a_T_a->row_count];
    memset(eigenvalues,0,sizeof(eigenvalues));
    asp_array_t *eigenvectors = NULL;

    if (!compute_eigen_values(a_T_a, eigenvalues, &eigenvectors))
    {
        if (a_T != NULL)
        {
            myfree(a_T);
        }
        if (a_T_a != NULL)
        {
            myfree(a_T_a);
        }
        if (eigenvectors != NULL)
        {
            myfree(eigenvectors);
        }
        return false;
    }

    //Step 3: Construct the diagonal matrix S by placing singular values in descending order along its diagonal. Compute its inverse S^-1
    // First, we order the eigenvalues in their proper order and determine how many non-zero eigenvalues there are.
    int eigen_value_order[a_T_a->row_count];
    int num_singular_values = 0;
    for (int i = 0; i < a_T_a->row_count; i++)
    {
        eigen_value_order[i] = i;
    }
    for (int i = 0; i < a_T_a->row_count; i++)
    {
        bool swapped = false;
        for (int j = 0; j < a_T_a->row_count - i - 1; j++)
        {
            if (complex_magnitude(eigenvalues[eigen_value_order[j]]) < complex_magnitude(eigenvalues[eigen_value_order[j+1]]))
            {
                int temp_val = eigen_value_order[j];
                eigen_value_order[j] = eigen_value_order[j+1];
                eigen_value_order[j+1] = temp_val;
            }
        }
        if (!swapped)
        {
            // Done sorting
            break;
        }
    }
    for (int i = 0; i < a_T_a->row_count; i++)
    {
        if (complex_magnitude(eigenvalues[i]) > FLOAT_ZERO_THRESHOLD)
        {
            /* Exclude all zeroes from the singular values. */
            num_singular_values++;
        }
    }

    /* we now now the dimension of r in the mxr, rxr, rxn matrices, so we can allocate all of these arrays.*/
    (*matrix_U) = (asp_array_t *)mymalloc(sizeof(asp_array_t) + matrix_A->row_count*num_singular_values*sizeof(complex_t));
    (*matrix_S) = (asp_array_t *)mymalloc(sizeof(asp_array_t) + num_singular_values*num_singular_values*sizeof(complex_t));
    (*matrix_V) = (asp_array_t *)mymalloc(sizeof(asp_array_t) + num_singular_values*matrix_A->column_count*sizeof(complex_t));
    if ((*matrix_U) == NULL || (*matrix_S) == NULL || (*matrix_V) == NULL)
    {
        if (a_T != NULL)
        {
            myfree(a_T);
        }
        if (a_T_a != NULL)
        {
            myfree(a_T_a);
        }
        if (eigenvectors != NULL)
        {
            myfree(eigenvectors);
        }
        return false;
    }
    (*matrix_U)->row_count = matrix_A->row_count;
    (*matrix_U)->column_count = num_singular_values;
    (*matrix_S)->row_count = num_singular_values;
    (*matrix_S)->column_count = num_singular_values;
    (*matrix_V)->row_count = num_singular_values;
    (*matrix_V)->column_count = matrix_A->column_count;
    memset((*matrix_U)->data,0,matrix_A->row_count*num_singular_values*sizeof(complex_t));
    memset((*matrix_S)->data,0,num_singular_values*num_singular_values*sizeof(complex_t));
    memset((*matrix_V)->data,0,num_singular_values*matrix_A->column_count*sizeof(complex_t));

    /* Construct matrix S as the ordered (by magnitude) eigenvalues along the diagonal.*/
    for (int eigen_index = 0; eigen_index < num_singular_values; eigen_index++)
    {
        (*matrix_S)->data[(eigen_index*(*matrix_S)->column_count) + eigen_index] = complex_sqrt(eigenvalues[eigen_value_order[eigen_index]]);
    }

    /* compute s_inverse from matrix_S */
    asp_array_t *matrix_S_inv = NULL;
    if (!asp_array_inverse((*matrix_S), &matrix_S_inv) || matrix_S_inv == NULL)
    {
        if (a_T != NULL)
        {
            myfree(a_T);
        }
        if (a_T_a != NULL)
        {
            myfree(a_T_a);
        }
        if (eigenvectors != NULL)
        {
            myfree(eigenvectors);
        }
        if (matrix_S_inv != NULL)
        {
            myfree(matrix_S_inv);
        }
        return false;
    }

    //Step 4: Use the ordered eigenvalues from step 2 and compute the eigenvectors of A_T*A. Place these eigenvectors along the columns of V and compute its transpose, V_T
    //Step 4: Use the ordered eigenvalues from step 2 and compute the eigenvectors of A_T*A. Place these eigenvectors along the rows of V (each eigenvector should be n elements, and V has r rows)
//TODO: Can combine this loop with the previous loop through singular values
    for (int eigen_index = 0; eigen_index < num_singular_values; eigen_index++)
    {
        /* get the eigen vector located at column eigen_value_order[eigen_index], and place that eigen vector in matrix_V */
        for (int value_ind = 0; value_ind < (*matrix_V)->column_count; value_ind++)
        {
            (*matrix_V)->data[(eigen_index*(*matrix_V)->column_count) + value_ind] = eigenvectors->data[(eigen_value_order[eigen_index]*eigenvectors->column_count) + value_ind];
        }
    }

    //Step 5: Compute U as U = A*V_T*S^-1

    asp_array_t *matrix_A_V = NULL;
    if (!asp_array_multiply(matrix_A, *matrix_V, &matrix_A_V))
    {
        if (a_T != NULL)
        {
            myfree(a_T);
        }
        if (a_T_a != NULL)
        {
            myfree(a_T_a);
        }
        if (eigenvectors != NULL)
        {
            myfree(eigenvectors);
        }
        if (matrix_S_inv != NULL)
        {
            myfree(matrix_S_inv);
        }
        if (matrix_A_V != NULL)
        {
            myfree(matrix_A_V);
        }
        return false;
    }

    if (!asp_array_multiply(matrix_A_V, matrix_S_inv, matrix_U))
    {
        if (a_T != NULL)
        {
            myfree(a_T);
        }
        if (a_T_a != NULL)
        {
            myfree(a_T_a);
        }
        if (eigenvectors != NULL)
        {
            myfree(eigenvectors);
        }
        if (matrix_S_inv != NULL)
        {
            myfree(matrix_S_inv);
        }
        if (matrix_A_V != NULL)
        {
            myfree(matrix_A_V);
        }
        return false;
    }

    //Delete Intermediate Matrices
    if (a_T != NULL)
    {
        myfree(a_T);
    }
    if (a_T_a != NULL)
    {
        myfree(a_T_a);
    }
    if (eigenvectors != NULL)
    {
        myfree(eigenvectors);
    }
    if (matrix_S_inv != NULL)
    {
        myfree(matrix_S_inv);
    }
    if (matrix_A_V != NULL)
    {
        myfree(matrix_A_V);
    }

    return true;
}
