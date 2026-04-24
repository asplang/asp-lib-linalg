/*
 * Asp script function library implementation: linear algebra functions.
 */

#include <asp.h>
#include <math.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#include "lib-linalg-math.h"
#include "lib-linalg-malloc.h"

/* Type Definitions */
typedef enum
{
    TYPE_ARRAY = 0, //Type value for array data types
} asp_linalg_data_types;

typedef enum
{
    CONDITION_LT = 0, //Less than
    CONDITION_GT = 1, //Greater than
    CONDITION_EQ = 2, //Equal to
    CONDITION_NE = 3, //Not Equal to
    CONDITION_LE = 4, //Less than or equal to
    CONDITION_GE = 5, //Greater than or equal to
} asp_linalg_condition_types;

/* Static Function Declarations */
static void linalg_destructor(AspEngine *engine, int16_t appType, void * value);
static AspRunResult get_complex_from_input(AspEngine *engine, AspDataEntry *data_entry, complex_t *complex_value);
static AspRunResult complex_to_data_entry(AspEngine *engine, complex_t complex_value, AspDataEntry **data_entry);

ASP_LIB_API AspRunResult AspLib_array
    (AspEngine *engine,
     AspDataEntry *array_data,
     AspDataEntry **return_value)
{
    asp_array_t *new_array;
    if (AspIsList(array_data))
    {
        int element_count = 0;
        AspCount(engine, array_data, &element_count);
        if (element_count <= 0)
        {
            return AspRunResult_UnexpectedType;
        }
        bool two_d_array = AspIsList(AspElement(engine, array_data, 0)) || AspIsRange(AspElement(engine, array_data, 0));
        if (two_d_array)
        {
            /* In a 2D array, each element of the array could be either a list or a range. Determine which one each element is, and treat appropriately. */
            /* Every element of the array_data should itself be a list.
               Each internal list should have the same length.
               Each element inside the internal lists should be either an int or a float.
               The number of lists is the number of rows, the number of elements per internal list is the number of columns.*/
            /* First figure out row and column count*/
            int row_count = element_count;
            int column_count = 0;
            if (AspIsList(AspElement(engine, array_data, 0)))
            {
                AspCount(engine, AspElement(engine, array_data, 0), &column_count);
            }
            else //This is a range
            {
                int32_t range_start = 0;
                int32_t range_end = 0;
                int32_t range_step = 0;
                bool range_bounded = false;
                AspRangeValues(engine, AspElement(engine, array_data, 0), &range_start, &range_end, &range_step, &range_bounded);
                if (!range_bounded || range_step == 0)
                {
                    return AspRunResult_Application;
                }
                column_count = (int)ceil((float)(range_end - range_start)/(float)range_step);
            }

            if (row_count <= 0 || column_count <= 0)
            {
                return AspRunResult_Application;
            }
            new_array = (asp_array_t *)mymalloc(sizeof(asp_array_t) + row_count*column_count*sizeof(complex_t));
            if (new_array == NULL)
            {
                return AspRunResult_Application;
            }
            new_array->row_count = (uint32_t)row_count;
            new_array->column_count = (uint32_t)column_count;
            for (int row = 0; row < row_count; row++)
            {
                if (AspIsList(AspElement(engine, array_data, row)))
                {
                    int columns_this_row = 0;
                    AspCount(engine, AspElement(engine, array_data, row), &columns_this_row);
                    if (columns_this_row != column_count)
                    {
                        myfree(new_array);
                        return AspRunResult_UnexpectedType;
                    }
                    for (int column = 0; column < column_count; column++)
                    {
                        complex_t cell_value = {0.0f, 0.0f};
                        AspRunResult parse_value_result = get_complex_from_input(engine, AspElement(engine, AspElement(engine, array_data, row), column), &cell_value);
                        if (parse_value_result != AspRunResult_OK)
                        {
                            myfree(new_array);
                            return parse_value_result;
                        }
                        new_array->data[(row*column_count) + column] = cell_value;
                    }
                }
                else if (AspIsRange(AspElement(engine, array_data, row)))
                {
                    /* If this is a range, create a 1D array with the elements of the range */
                    int32_t range_start = 0;
                    int32_t range_end = 0;
                    int32_t range_step = 0;
                    bool range_bounded = false;
                    AspRangeValues(engine, AspElement(engine, array_data, row), &range_start, &range_end, &range_step, &range_bounded);
                    if (range_step == 0 || !range_bounded)
                    {
                        /* Cannot create an array from a range with a step size of zero. */
                        return AspRunResult_Application;
                    }

                    int columns_this_row = (int)ceil((float)(range_end - range_start)/(float)range_step);

                    if (columns_this_row != column_count)
                    {
                        myfree(new_array);
                        return AspRunResult_Application;
                    }

                    double current_value = (double)range_start;
                    for (int column = 0; column < column_count; column++)
                    {
                        complex_t cell_value = {current_value, 0.0f};
                        new_array->data[(row*column_count) + column] = cell_value;
                        current_value += (double)range_step;
                    }
                }
                else
                {
                    myfree(new_array);
                    return AspRunResult_UnexpectedType;
                }
            }
        }
        else //1D array
        {
            /* Every element should be either a float, an integer, a boolean, or a two tuple. The number of elements is the number of columns */
            /* Allocate memory for the number of values, then return stuff */
            new_array = (asp_array_t *)mymalloc(sizeof(asp_array_t) + element_count*sizeof(complex_t));
            if (new_array == NULL)
            {
                return AspRunResult_Application;
            }
            new_array->row_count = element_count;
            new_array->column_count = 0;
            for (int element = 0; element < element_count; element++)
            {
                complex_t cell_value = {0.0f, 0.0f};
                AspRunResult parse_value_result = get_complex_from_input(engine, AspElement(engine, array_data, element), &cell_value);
                if (parse_value_result != AspRunResult_OK)
                {
                    myfree(new_array);
                    return parse_value_result;
                }
                new_array->data[element] = cell_value;
            }
        }
    }
    else if (AspIsRange(array_data))
    {
        /* If this is a range, create a 1D array with the elements of the range */
        int32_t range_start = 0;
        int32_t range_end = 0;
        int32_t range_step = 0;
        bool range_bounded = false;
        AspRangeValues(engine, array_data, &range_start, &range_end, &range_step, &range_bounded);
        if (range_step == 0 || !range_bounded)
        {
            /* Cannot create an array from a range with a step size of zero or an unbounded range. */
            return AspRunResult_Application;
        }
        int num_values = (int)ceil((float)(range_end - range_start)/(float)range_step);
        if (num_values == 0)
        {
            /* Cannot create a zero length array */
            return AspRunResult_Application;
        }
        new_array = (asp_array_t *)mymalloc(sizeof(asp_array_t) + num_values*sizeof(complex_t));
        if (new_array == NULL)
        {
            return AspRunResult_Application;
        }

        double current_value = (double)range_start;
        for (int column = 0; column < num_values; column++)
        {
            complex_t cell_value = {current_value, 0.0f};
            new_array->data[column] = cell_value;
            current_value += (double)range_step;
        }
        new_array->row_count = num_values;
        new_array->column_count = 0;
    }
    else
    {
        return AspRunResult_UnexpectedType;
    }

    *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, new_array, linalg_destructor);
    if (*return_value == NULL)
    {
        myfree(new_array);
        return AspRunResult_OutOfDataMemory;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_array_to_list
    (AspEngine *engine,
     AspDataEntry *array,
     AspDataEntry **return_value)
{
    /* Check to make sure the input is an array type, and that it has a valid size. */
    if (!AspIsAppPointerObject(array))
    {
        return AspRunResult_UnexpectedType;
    }

    int16_t appType = 0;
    asp_array_t *linalg_array = NULL;
    if (!AspAppPointerObjectValues(engine, array, &appType, (void **)&linalg_array))
    {
        return AspRunResult_UnexpectedType;
    }

    if (appType != TYPE_ARRAY ||
        linalg_array->row_count == 0)
    {
        return AspRunResult_Application;
    }

    *return_value = AspNewList(engine);
    if (*return_value == NULL)
    {
        return AspRunResult_OutOfDataMemory;
    }

    if (linalg_array->column_count > 0)
    {
        for (int row = 0; row < linalg_array->row_count; row++)
        {
            AspDataEntry * row_list = AspNewList(engine);
            if (row_list == NULL)
            {
                return AspRunResult_OutOfDataMemory;
            }
            for (int column = 0; column < linalg_array->column_count; column++)
            {
                AspDataEntry * cell_value = NULL;
                AspRunResult tuple_creation = complex_to_data_entry(engine, linalg_array->data[(row*linalg_array->column_count) + column], &cell_value);
                if (tuple_creation != AspRunResult_OK)
                {
                    return tuple_creation;
                }

                if (!AspListAppend(engine, row_list, cell_value, true))
                {
                    return AspRunResult_OutOfDataMemory;
                }
            }
            if (!AspListAppend(engine, *return_value, row_list, true))
            {
                return AspRunResult_OutOfDataMemory;
            }
        }
    }
    else //1D array
    {
        for (int index = 0; index < linalg_array->row_count; index++)
        {
            AspDataEntry * cell_value = NULL;
            AspRunResult tuple_creation = complex_to_data_entry(engine, linalg_array->data[index], &cell_value);
            if (tuple_creation != AspRunResult_OK)
            {
                return tuple_creation;
            }

            if (!AspListAppend(engine, *return_value, cell_value, true))
            {
                return AspRunResult_OutOfDataMemory;
            }
        }
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_get
    (AspEngine *engine,
     AspDataEntry *array,
     AspDataEntry *index,
     AspDataEntry **return_value)
{
    /* This should work like indexing into a numpy array...*/
    /* If the index is an individual value, return the value (complex number or real)*/
    /* If the index is referring to a slice, then return an array */
    /* The index could be:
           - An integer
               - If a 1D array, return this element
               - If a 2D array, return the row as a 1D array
           - An list
               - If a 1D array, return a 1D array with each value requested
               - If a 2D array, return a 2D array with the selected rows and all columns
           - A tuple
               - If a tuple, this refers to a (row,column) pair
               - Each element could be an integer, a list of rows, or a range of rows
               - If both are integers, return the element, else return a sub-array with that combination of rows/columns
           - A range
               - Behaves much the same as an integer or a list
     */

    if (!AspIsAppPointerObject(array))
    {
        return AspRunResult_UnexpectedType;
    }

    int16_t appType = 0;
    asp_array_t *linalg_array = NULL;
    if (!AspAppPointerObjectValues(engine, array, &appType, (void **)&linalg_array) ||
        appType != TYPE_ARRAY || linalg_array->row_count <= 0)
    {
        return AspRunResult_UnexpectedType;
    }

    if (AspIsTuple(index))
    {
        /* This tuple can contain only two members.*/
        /* The first element of the tuple refers to 1 or multiple rows.*/
        /* The second element of the tuple refers to 1 or multiple columns. */
        /* If both the row and column refers to only 1 element, this will return just the value at that index. */
        /* Else, this will create a new 2D array with the shape specified (number_of_rows_referenced,number_of_columns_referenced)*/
        /* Each element can be either an integer, a list, or a range. */
        /* This should be a tuple of length 2, with a row and column address to update. Tuple indexing is only supported for 2D arrays. */

        int num_tuple_elements = 0;
        AspCount(engine, index, &num_tuple_elements);
        if (linalg_array->column_count <= 0 || num_tuple_elements != 2)
        {
            /* Not a 2D array, or number of tuple elements is incorrect. */
            return AspRunResult_Application;
        }
        /* The elements of the tuple may be a list, an integer, or a range itself. */
        if (AspIsInteger(AspElement(engine,index,0)) && AspIsInteger(AspElement(engine,index,1)))
        {
            /* If both elements are integers, this refers to a single (row,column) coordinate */
            int row_coordinate = 0;
            int column_coordinate = 0;
            if (!AspIntegerValue(AspElement(engine,index,0),&row_coordinate) || !AspIntegerValue(AspElement(engine,index,1),&column_coordinate) )
            {
                return AspRunResult_Application;
            }
            if (row_coordinate < 0 || row_coordinate >= linalg_array->row_count ||
                column_coordinate < 0 || column_coordinate >= linalg_array->column_count)
            {
                return AspRunResult_Application;
            }
            /* Update value now that we know the coordinate is safe to use. */
            AspRunResult get_return_result = complex_to_data_entry(engine, linalg_array->data[(row_coordinate*linalg_array->column_count) + column_coordinate], return_value);

            if (get_return_result != AspRunResult_OK)
            {
                return get_return_result;
            }
        }
        else if (AspIsList(AspElement(engine,index,0)) && AspIsList(AspElement(engine,index,1)))
        {
            /* If both elements are lists, they must be of the same length, at which point this refers to a sequence of (row,column) pairs. */
            int num_row_coordinates = 0;
            int num_col_coordinates = 0;
            AspCount(engine, AspElement(engine,index,0), &num_row_coordinates);
            AspCount(engine, AspElement(engine,index,1), &num_col_coordinates);
            /* Check if valid dimensions of each list. */
            if (num_row_coordinates <= 0 || num_col_coordinates <= 0)
            {
                return AspRunResult_Application;
            }

            asp_array_t *array_copy = NULL;
            array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + num_row_coordinates*num_col_coordinates*sizeof(complex_t));
            if (array_copy == NULL)
            {
                return AspRunResult_Application;
            }
            array_copy->row_count = num_row_coordinates;
            array_copy->column_count = num_col_coordinates;

            for (int row_index = 0; row_index < num_row_coordinates; row_index++)
            {
                if (!AspIsInteger(AspElement(engine, AspElement(engine,index,0), row_index)))
                {
                    /* One of the values is not an integer (not indexible) */
                    myfree(array_copy);
                    return AspRunResult_Application;
                }
                int row_coordinate = 0;
                if (!AspIntegerValue(AspElement(engine, AspElement(engine,index,0), row_index), &row_coordinate))
                {
                    /* Could not extract integer values. */
                    myfree(array_copy);
                    return AspRunResult_Application;
                }
                if (row_coordinate < 0 || row_coordinate >= linalg_array->row_count)
                {
                    /* Indices out of range. */
                    myfree(array_copy);
                    return AspRunResult_Application;
                }

                for (int col_index = 0; col_index < num_col_coordinates; col_index++)
                {
                    /* For each column coordinate, copy a value into the new array. */
                    if (!AspIsInteger(AspElement(engine, AspElement(engine,index,1), col_index)))
                    {
                        /* One of the values is not an integer (not indexible) */
                        myfree(array_copy);
                        return AspRunResult_Application;
                    }
                    int column_coordinate = 0;
                    if (!AspIntegerValue(AspElement(engine, AspElement(engine,index,1), col_index), &column_coordinate))
                    {
                        /* Could not extract integer values. */
                        myfree(array_copy);
                        return AspRunResult_Application;
                    }
                    if (column_coordinate < 0 || column_coordinate >= linalg_array->column_count)
                    {
                        /* Indices out of range. */
                        myfree(array_copy);
                        return AspRunResult_Application;
                    }
                    /* These indices are safe to use, copy the value. */
                    array_copy->data[(row_index*array_copy->column_count) + col_index] = linalg_array->data[(row_coordinate*linalg_array->column_count) + column_coordinate];
                }
            }
            /* Set the return value. */
            *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
            if (*return_value == NULL)
            {
                myfree(array_copy);
                return AspRunResult_OutOfDataMemory;
            }
        }
        else if (AspIsRange(AspElement(engine,index,0)) && AspIsRange(AspElement(engine,index,1)))
        {
            /* If both elements are ranges, it is treated that the first range is a list of rows, for each row in that range, copy all columns into the new array. */
            /* Extract range values. */
            int32_t row_range_start = 0;
            int32_t row_range_end = 0;
            int32_t row_range_step = 0;
            bool row_range_bounded = false;
            AspRangeValues(engine, AspElement(engine,index,0), &row_range_start, &row_range_end, &row_range_step, &row_range_bounded);
            int32_t col_range_start = 0;
            int32_t col_range_end = 0;
            int32_t col_range_step = 0;
            bool col_range_bounded = false;
            AspRangeValues(engine, AspElement(engine,index,1), &col_range_start, &col_range_end, &col_range_step, &col_range_bounded);
            /* Those values must not exceed the size of the array. */
            if (row_range_step == 0 || col_range_step == 0 ||
                row_range_start < 0 || col_range_start < 0 ||
                row_range_start >= linalg_array->row_count || col_range_start >= linalg_array->column_count ||
                (row_range_bounded && row_range_end < 0) || (col_range_bounded && col_range_end < 0) ||
                (row_range_bounded && row_range_end >= linalg_array->row_count) || (col_range_bounded && col_range_end >= linalg_array->column_count))
            {
                /* Cannot update values with zero step (invalid), a negative start (no negative indices), or a negative end (only if it is a bounded array. Unbounded arrays are legal too as they refer to "till the end") */
                return AspRunResult_Application;
            }
            /* Get the number of row values. */
            int num_row_values = 0;
            if (row_range_bounded)
            {
                num_row_values = (int)ceil((float)(row_range_end - row_range_start)/(float)row_range_step);
            }
            else
            {
                /* Unbounded, go either all the way to the start of the array, or all the way to the end of the array. */
                if (row_range_step < 0)
                {
                    num_row_values = (int)ceil((float)(-1*row_range_start)/(float)row_range_step);
                }
                else
                {
                    num_row_values = (int)ceil((float)(linalg_array->row_count - row_range_start)/(float)row_range_step);
                }
            }

            /* Get the number of column values. */
            int num_col_values = 0;
            if (col_range_bounded)
            {
                num_col_values = (int)ceil((float)(col_range_end - col_range_start)/(float)col_range_step);
            }
            else
            {
                /* Unbounded, go either all the way to the start of the array, or all the way to the end of the array. */
                if (col_range_step < 0)
                {
                    num_col_values = (int)ceil((float)(-1*col_range_start)/(float)col_range_step);
                }
                else
                {
                    num_col_values = (int)ceil((float)(linalg_array->column_count - col_range_start)/(float)col_range_step);
                }
            }

            if (num_row_values <= 0 || num_col_values <= 0)
            {
                /* Cannot edit zero elements of the array. */
                return AspRunResult_Application;
            }

            asp_array_t *array_copy = NULL;
            array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + num_row_values*num_col_values*sizeof(complex_t));
            if (array_copy == NULL)
            {
                return AspRunResult_Application;
            }
            array_copy->row_count = num_row_values;
            array_copy->column_count = num_col_values;

            int row_index = row_range_start;
            for (int rows_edited = 0; rows_edited < num_row_values; rows_edited++)
            {
                int column_index = col_range_start;
                for (int columns_edited = 0; columns_edited < num_col_values; columns_edited++)
                {
                    array_copy->data[(rows_edited*array_copy->column_count) + columns_edited] = linalg_array->data[(row_index*linalg_array->column_count) + column_index];
                    column_index += col_range_step;
                }
                row_index += row_range_step;
            }
            /* Set the return value. */
            *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
            if (*return_value == NULL)
            {
                myfree(array_copy);
                return AspRunResult_OutOfDataMemory;
            }
        }
        else if ( (AspIsList(AspElement(engine,index,0)) && AspIsInteger(AspElement(engine,index,1))) ||
                  (AspIsInteger(AspElement(engine,index,0)) && AspIsList(AspElement(engine,index,1))) )
        {
            /* If one element is an integer and the other is a list, this refers to either ([list of rows],column) or (row,[list of columns]) to update. */
            /* If list of rows */
            if ( AspIsList(AspElement(engine,index,0)) )
            {
                /* Get column index. */
                int column_index = 0;
                if (!AspIntegerValue(AspElement(engine,index,1), &column_index) ||
                    column_index < 0 || column_index >= linalg_array->column_count)
                {
                    /* Could not extract integer values, or column value out of range. */
                    return AspRunResult_Application;
                }

                int num_list_elements = 0;
                AspCount(engine, AspElement(engine,index,0), &num_list_elements);
                if (num_list_elements <= 0)
                {
                    return AspRunResult_Application;
                }

                asp_array_t *array_copy = NULL;
                array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + num_list_elements*sizeof(complex_t));
                if (array_copy == NULL)
                {
                    return AspRunResult_Application;
                }
                array_copy->row_count = num_list_elements;
                array_copy->column_count = 1;

                for (int index_list_index = 0; index_list_index < num_list_elements; index_list_index++)
                {
                    int row_index = 0;
                    if ( !AspIsInteger(AspElement(engine,AspElement(engine,index,0),index_list_index)) ||
                         !AspIntegerValue(AspElement(engine,AspElement(engine,index,0),index_list_index), &row_index) ||
                         row_index < 0 || row_index >= linalg_array->row_count)
                    {
                        /* Could not extract integer values, or row value out of range. */
                        return AspRunResult_Application;
                    }
                    array_copy->data[index_list_index] = linalg_array->data[(row_index*linalg_array->column_count) + column_index];
                }
                /* Set the return value. */
                *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
                if (*return_value == NULL)
                {
                    myfree(array_copy);
                    return AspRunResult_OutOfDataMemory;
                }
            }
            else
            {
                /* Get row index. */
                int row_index = 0;
                if (!AspIntegerValue(AspElement(engine,index,0), &row_index) ||
                    row_index < 0 || row_index >= linalg_array->row_count)
                {
                    /* Could not extract integer values, or column value out of range. */
                    return AspRunResult_Application;
                }

                int num_list_elements = 0;
                AspCount(engine, AspElement(engine,index,1), &num_list_elements);
                if (num_list_elements <= 0)
                {
                    return AspRunResult_Application;
                }

                asp_array_t *array_copy = NULL;
                array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + num_list_elements*sizeof(complex_t));
                if (array_copy == NULL)
                {
                    return AspRunResult_Application;
                }
                array_copy->row_count = 1;
                array_copy->column_count = num_list_elements;

                for (int index_list_index = 0; index_list_index < num_list_elements; index_list_index++)
                {
                    int column_index = 0;
                    if ( !AspIsInteger(AspElement(engine,AspElement(engine,index,1),index_list_index)) ||
                         !AspIntegerValue(AspElement(engine,AspElement(engine,index,1),index_list_index), &column_index) ||
                         column_index < 0 || column_index >= linalg_array->column_count)
                    {
                        /* Could not extract integer values, or row value out of range. */
                        return AspRunResult_Application;
                    }
                    array_copy->data[index_list_index] = linalg_array->data[(row_index*linalg_array->column_count) + column_index];
                }
                /* Set the return value. */
                *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
                if (*return_value == NULL)
                {
                    myfree(array_copy);
                    return AspRunResult_OutOfDataMemory;
                }
            }
        }
        else if ( (AspIsRange(AspElement(engine,index,0)) && AspIsInteger(AspElement(engine,index,1))) ||
                  (AspIsInteger(AspElement(engine,index,0)) && AspIsRange(AspElement(engine,index,1))) )
        {
            /* If one element is an integer and the other is a range, this refers to either (row,(range of columns)) or ((range of rows),column) to update. */
            if ( AspIsRange(AspElement(engine,index,0)) )
            {
                /* Range of rows, single column. */
                /* Extract column value. */
                int column_index = 0;
                if (!AspIntegerValue(AspElement(engine,index,1), &column_index) ||
                    column_index < 0 || column_index >= linalg_array->column_count)
                {
                    /* Could not extract integer values, or column value out of range. */
                    return AspRunResult_Application;
                }

                /* Extract and verify range values. */
                int32_t range_start = 0;
                int32_t range_end = 0;
                int32_t range_step = 0;
                bool range_bounded = false;
                AspRangeValues(engine, AspElement(engine,index,0), &range_start, &range_end, &range_step, &range_bounded);
                /* Those values must not exceed the size of the array. */
                if (range_step == 0 || range_start < 0 || range_start >= linalg_array->row_count || (range_bounded && range_end < 0) || (range_bounded && range_end >= linalg_array->row_count))
                {
                    /* Cannot update values with zero step (invalid), a negative start (no negative indices), or a negative end (only if it is a bounded array. Unbounded arrays are legal too as they refer to "till the end") */
                    return AspRunResult_Application;
                }
                /* This should set values as if it were an integer input for each value it the range*/
                int num_values = 0;
                if (range_bounded)
                {
                    num_values = (int)ceil((float)(range_end - range_start)/(float)range_step);
                }
                else
                {
                    if (range_step < 0)
                    {
                        num_values = (int)ceil((float)(-1*range_start)/(float)range_step);
                    }
                    else
                    {
                        num_values = (int)ceil((float)(linalg_array->row_count - range_start)/(float)range_step);
                    }
                }

                if (num_values <= 0)
                {
                    /* Cannot edit zero elements of the array*/
                    return AspRunResult_Application;
                }

                asp_array_t *array_copy = NULL;
                array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + num_values*sizeof(complex_t));
                if (array_copy == NULL)
                {
                    return AspRunResult_Application;
                }
                array_copy->row_count = num_values;
                array_copy->column_count = 1;

                /* Update all rows in the range at the specified column. */
                int row_index = range_start;
                for (int values_updated = 0; values_updated < num_values; values_updated++)
                {
                    array_copy->data[values_updated] = linalg_array->data[(row_index*linalg_array->column_count) + column_index];
                    row_index += range_step;
                }
                /* Set the return value. */
                *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
                if (*return_value == NULL)
                {
                    myfree(array_copy);
                    return AspRunResult_OutOfDataMemory;
                }
            }
            else
            {
                /* Range of columns, single row. */
                /* Extract row value. */
                int row_index = 0;
                if (!AspIntegerValue(AspElement(engine,index,0), &row_index) ||
                    row_index < 0 || row_index >= linalg_array->row_count)
                {
                    /* Could not extract integer values, or column value out of range. */
                    return AspRunResult_Application;
                }

                /* Extract and verify range values. */
                int32_t range_start = 0;
                int32_t range_end = 0;
                int32_t range_step = 0;
                bool range_bounded = false;
                AspRangeValues(engine, AspElement(engine,index,1), &range_start, &range_end, &range_step, &range_bounded);
                /* Those values must not exceed the size of the array. */
                if (range_step == 0 || range_start < 0 || range_start >= linalg_array->column_count || (range_bounded && range_end < 0) || (range_bounded && range_end >= linalg_array->column_count))
                {
                    /* Cannot update values with zero step (invalid), a negative start (no negative indices), or a negative end (only if it is a bounded array. Unbounded arrays are legal too as they refer to "till the end") */
                    return AspRunResult_Application;
                }
                /* This should set values as if it were an integer input for each value it the range*/
                int num_values = 0;
                if (range_bounded)
                {
                    num_values = (int)ceil((float)(range_end - range_start)/(float)range_step);
                }
                else
                {
                    if (range_step < 0)
                    {
                        num_values = (int)ceil((float)(-1*range_start)/(float)range_step);
                    }
                    else
                    {
                        num_values = (int)ceil((float)(linalg_array->column_count - range_start)/(float)range_step);
                    }
                }

                if (num_values <= 0)
                {
                    /* Cannot edit zero elements of the array. */
                    return AspRunResult_Application;
                }

                asp_array_t *array_copy = NULL;
                array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + num_values*sizeof(complex_t));
                if (array_copy == NULL)
                {
                    return AspRunResult_Application;
                }
                array_copy->row_count = 1;
                array_copy->column_count = num_values;

                /* Update all columns in the range at the specified row. */
                int column_index = range_start;
                for (int values_updated = 0; values_updated < num_values; values_updated++)
                {
                    array_copy->data[values_updated] = linalg_array->data[(row_index*linalg_array->column_count) + column_index];
                    column_index += range_step;
                }
                /* Set the return value. */
                *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
                if (*return_value == NULL)
                {
                    myfree(array_copy);
                    return AspRunResult_OutOfDataMemory;
                }
            }
        }
        else if ( (AspIsRange(AspElement(engine,index,0)) && AspIsList(AspElement(engine,index,1))) ||
                  (AspIsList(AspElement(engine,index,0)) && AspIsRange(AspElement(engine,index,1))) )
        {
            /* If one element is a list, and the other is a range, this refers to either ([list of rows],(range of columns within each of the list of rows)) or ((range of rows),[list of columns within each of the rows to update])*/
            if ( AspIsRange(AspElement(engine,index,0)) )
            {
                /* Range of rows, list of cols. */
                /* Extract and verify range values. */
                int32_t range_start = 0;
                int32_t range_end = 0;
                int32_t range_step = 0;
                bool range_bounded = false;
                AspRangeValues(engine, AspElement(engine,index,0), &range_start, &range_end, &range_step, &range_bounded);
                /* Those values must not exceed the size of the array. */
                if (range_step == 0 || range_start < 0 || range_start >= linalg_array->row_count || (range_bounded && range_end < 0) || (range_bounded && range_end >= linalg_array->row_count))
                {
                    /* Cannot update values with zero step (invalid), a negative start (no negative indices), or a negative end (only if it is a bounded array. Unbounded arrays are legal too as they refer to "till the end") */
                    return AspRunResult_Application;
                }
                /* This should set values as if it were an integer input for each value it the range*/
                int num_values = 0;
                if (range_bounded)
                {
                    num_values = (int)ceil((float)(range_end - range_start)/(float)range_step);
                }
                else
                {
                    if (range_step < 0)
                    {
                        num_values = (int)ceil((float)(-1*range_start)/(float)range_step);
                    }
                    else
                    {
                        num_values = (int)ceil((float)(linalg_array->row_count - range_start)/(float)range_step);
                    }
                }

                if (num_values <= 0)
                {
                    /* Cannot edit zero elements of the array. Simply do nothing and return, as NumPy does */
                    return AspRunResult_OK;
                }

                /* Extract row values. */
                int num_list_values = 0;
                AspCount(engine, AspElement(engine,index,1), &num_list_values);
                if (num_list_values <= 0)
                {
                    /* Cannot edit zero elements of the array. Simply do nothing and return, as NumPy does */
                    return AspRunResult_OK;
                }

                asp_array_t *array_copy = NULL;
                array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + num_values*num_list_values*sizeof(complex_t));
                if (array_copy == NULL)
                {
                    return AspRunResult_Application;
                }
                array_copy->row_count = num_values;
                array_copy->column_count = num_list_values;

                int row_index = range_start;
                for (int row_values_updated = 0; row_values_updated < num_values; row_values_updated++)
                {
                    for (int index_list_index = 0; index_list_index < num_list_values; index_list_index++)
                    {
                        int column_index = 0;
                        if (!AspIsInteger(AspElement(engine,AspElement(engine,index,1),index_list_index)) ||
                            !AspIntegerValue(AspElement(engine,AspElement(engine,index,1),index_list_index), &column_index) ||
                            column_index < 0 || column_index >= linalg_array->column_count)
                        {
                            /* Could not extract integer values, or column value out of range. */
                            myfree(array_copy);
                            return AspRunResult_Application;
                        }
                        array_copy->data[(row_values_updated*array_copy->column_count) + index_list_index] = linalg_array->data[(row_index*linalg_array->column_count) + column_index];
                    }
                    row_index += range_step;
                }
                /* Set the return value. */
                *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
                if (*return_value == NULL)
                {
                    myfree(array_copy);
                    return AspRunResult_OutOfDataMemory;
                }
            }
            else
            {
                /* Range of columns, list of rows. */
                /* Extract and verify range values. */
                int32_t range_start = 0;
                int32_t range_end = 0;
                int32_t range_step = 0;
                bool range_bounded = false;
                AspRangeValues(engine, AspElement(engine,index,1), &range_start, &range_end, &range_step, &range_bounded);
                /* Those values must not exceed the size of the array. */
                if (range_step == 0 || range_start < 0 || range_start >= linalg_array->column_count || (range_bounded && range_end < 0) || (range_bounded && range_end >= linalg_array->column_count))
                {
                    /* Cannot update values with zero step (invalid), a negative start (no negative indices), or a negative end (only if it is a bounded array. Unbounded arrays are legal too as they refer to "till the end") */
                    return AspRunResult_Application;
                }
                /* This should set values as if it were an integer input for each value it the range*/
                int num_values = 0;
                if (range_bounded)
                {
                    num_values = (int)ceil((float)(range_end - range_start)/(float)range_step);
                }
                else
                {
                    if (range_step < 0)
                    {
                        num_values = (int)ceil((float)(-1*range_start)/(float)range_step);
                    }
                    else
                    {
                        num_values = (int)ceil((float)(linalg_array->column_count - range_start)/(float)range_step);
                    }
                }

                if (num_values <= 0)
                {
                    /* Cannot edit zero elements of the array. Simply do nothing and return, as NumPy does */
                    return AspRunResult_OK;
                }

                /* Extract row values. */
                int num_list_values = 0;
                AspCount(engine, AspElement(engine,index,0), &num_list_values);
                if (num_list_values <= 0)
                {
                    /* Cannot edit zero elements of the array. Simply do nothing and return, as NumPy does */
                    return AspRunResult_OK;
                }

                asp_array_t *array_copy = NULL;
                array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + num_list_values*num_values*sizeof(complex_t));
                if (array_copy == NULL)
                {
                    return AspRunResult_Application;
                }
                array_copy->row_count = num_list_values;
                array_copy->column_count = num_values;

                for (int index_list_index = 0; index_list_index < num_list_values; index_list_index++)
                {
                    int row_index = 0;
                    if (!AspIsInteger(AspElement(engine,AspElement(engine,index,0),index_list_index)) ||
                        !AspIntegerValue(AspElement(engine,AspElement(engine,index,0),index_list_index), &row_index) ||
                        row_index < 0 || row_index >= linalg_array->row_count)
                    {
                        /* Could not extract integer values, or column value out of range. */
                        myfree(array_copy);
                        return AspRunResult_Application;
                    }

                    /* Get all columns in the range at the specified row. */
                    int column_index = range_start;
                    for (int values_updated = 0; values_updated < num_values; values_updated++)
                    {
                        array_copy->data[(index_list_index*array_copy->column_count) + values_updated] = linalg_array->data[(row_index*linalg_array->column_count) + column_index];
                        column_index += range_step;
                    }
                }
                /* Set the return value. */
                *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
                if (*return_value == NULL)
                {
                    myfree(array_copy);
                    return AspRunResult_OutOfDataMemory;
                }
            }
        }
        else
        {
            return AspRunResult_Application;
        }
    }
    else if (AspIsList(index))
    {
        /* This behaves a bit differently from the set function, since we'll only support integer value elements from this array*/
        int num_row_coordinates = 0;
        AspCount(engine, index, &num_row_coordinates);
        /* Check if valid dimensions of each list. */
        if (num_row_coordinates <= 0)
        {
            return AspRunResult_Application;
        }
        /* Get the list of row values that we want to copy. */
        int row_coordinates[num_row_coordinates];
        for (int row_index = 0; row_index < num_row_coordinates; row_index++)
        {
            if (!AspIsInteger(AspElement(engine, index, row_index)))
            {
                /* One of the values is not an integer (not indexible) */
                return AspRunResult_Application;
            }
            int retrieve_position = 0;
            if (!AspIntegerValue(AspElement(engine, index, row_index), &retrieve_position))
            {
                return AspRunResult_Application;
            }
            if (retrieve_position < 0 || retrieve_position >= linalg_array->row_count)
            {
                return AspRunResult_Application;
            }
            row_coordinates[row_index] = retrieve_position;
        }
        if (linalg_array->column_count <= 0)
        {
            /* This is a 1D array, get this list of values and then include them into a new 1D array. */
            asp_array_t *array_copy = NULL;
            array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + num_row_coordinates*sizeof(complex_t));
            if (array_copy == NULL)
            {
                return AspRunResult_Application;
            }
            array_copy->row_count = num_row_coordinates;
            array_copy->column_count = 0;
            for (int row_idx = 0; row_idx < num_row_coordinates; row_idx++)
            {
                array_copy->data[row_idx] = linalg_array->data[row_coordinates[row_idx]];
            }

            *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
            if (*return_value == NULL)
            {
                myfree(array_copy);
                return AspRunResult_OutOfDataMemory;
            }
        }
        else
        {
            /* This is a 2D array, copy each of the listed rows into a new 2D array. */
            asp_array_t *array_copy = NULL;
            array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + num_row_coordinates*linalg_array->column_count*sizeof(complex_t));
            if (array_copy == NULL)
            {
                return AspRunResult_Application;
            }
            array_copy->row_count = num_row_coordinates;
            array_copy->column_count = linalg_array->column_count;
            for (int row_idx = 0; row_idx < num_row_coordinates; row_idx++)
            {
                memcpy(&array_copy->data[row_idx*array_copy->column_count],&linalg_array->data[row_coordinates[row_idx]*linalg_array->column_count],linalg_array->column_count*sizeof(complex_t));
            }

            *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
            if (*return_value == NULL)
            {
                myfree(array_copy);
                return AspRunResult_OutOfDataMemory;
            }
        }
    }
    else if (AspIsRange(index))
    {
        /* This must be a range containing only non-negative values. */
        int32_t range_start = 0;
        int32_t range_end = 0;
        int32_t range_step = 0;
        bool range_bounded = false;
        AspRangeValues(engine, index, &range_start, &range_end, &range_step, &range_bounded);
        /* Those values must not exceed the size of the array. */
        if (range_step == 0 || range_start < 0 || range_start >= linalg_array->row_count || (range_bounded && range_end < 0) || (range_bounded && range_end >= linalg_array->row_count))
        {
            /* Cannot update values with zero step (invalid), a negative start (no negative indices), or a negative end (only if it is a bounded array. Unbounded arrays are legal too as they refer to "till the end") */
            return AspRunResult_Application;
        }
        /* This should set values as if it were an integer input for each value it the range*/
        int num_values = 0;
        if (range_bounded)
        {
            num_values = (int)ceil((float)(range_end - range_start)/(float)range_step);
        }
        else
        {
            if (range_step < 0)
            {
                num_values = (int)ceil((float)(-1*range_start)/(float)range_step);
            }
            else
            {
                num_values = (int)ceil((float)(linalg_array->row_count - range_start)/(float)range_step);
            }
        }

        if (num_values <= 0)
        {
            /* Cannot edit zero elements of the array. Simply do nothing and return, as NumPy does */
            return AspRunResult_OK;
        }

        if (linalg_array->column_count <= 0)
        {
            /* If we are getting from a 1D array, this index refers to the elements indices (ie. column number)*/
            /* retrieve all the values referenced in a new 1D array. */
            int retrieve_position = range_start;
            asp_array_t *array_copy = NULL;
            array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + num_values*sizeof(complex_t));
            if (array_copy == NULL)
            {
                return AspRunResult_Application;
            }
            array_copy->row_count = num_values;
            array_copy->column_count = 0;
            for (int values_retrieved = 0; values_retrieved < num_values; values_retrieved++)
            {
                array_copy->data[values_retrieved] = linalg_array->data[retrieve_position];
                retrieve_position += range_step;
            }

            *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
            if (*return_value == NULL)
            {
                myfree(array_copy);
                return AspRunResult_OutOfDataMemory;
            }
        }
        else
        {
            /* If this is a 2D array, this should get an array with all of the rows referred to */
            int retrieve_position = range_start;

            asp_array_t *array_copy = NULL;
            array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + num_values*linalg_array->column_count*sizeof(complex_t));
            if (array_copy == NULL)
            {
                return AspRunResult_Application;
            }
            array_copy->row_count = num_values;
            array_copy->column_count = linalg_array->column_count;

            for (int values_updated = 0; values_updated < num_values; values_updated++)
            {
                memcpy(&array_copy->data[values_updated*array_copy->column_count],&linalg_array->data[retrieve_position*linalg_array->column_count],linalg_array->column_count*sizeof(complex_t));
                retrieve_position += range_step;
            }

            *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
            if (*return_value == NULL)
            {
                myfree(array_copy);
                return AspRunResult_OutOfDataMemory;
            }
        }
    }
    else if (AspIsInteger(index))
    {
        /* Extract the index and value parameters. */
        int retrieve_position = 0;
        if (!AspIntegerValue(index, &retrieve_position))
        {
            return AspRunResult_Application;
        }
        /* Check that the index is in range. In both the 1D and 2D cases, the row_count is what is being indexed, so check its max. */
        if (retrieve_position >= linalg_array->row_count)
        {
            return AspRunResult_Application;
        }
        /* This must be a non-negative integer */
        if (linalg_array->column_count <= 0)
        {
            /* If we are updating a 1D array, this index refers to the element index (ie. column number)*/
            /* Return the value at that index */
            AspRunResult get_value_result = complex_to_data_entry(engine, linalg_array->data[retrieve_position], return_value);
            if (get_value_result != AspRunResult_OK)
            {
                return get_value_result;
            }
        }
        else
        {
            /* If this is a 2D array, this should return a 1D array which is the row */
            asp_array_t *array_copy = NULL;
            array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + linalg_array->column_count*sizeof(complex_t));
            if (array_copy == NULL)
            {
                return AspRunResult_Application;
            }
            array_copy->row_count = linalg_array->column_count;
            array_copy->column_count = 0;
            memcpy(array_copy->data,&linalg_array->data[retrieve_position*linalg_array->column_count],linalg_array->column_count*sizeof(complex_t));

            *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
            if (*return_value == NULL)
            {
                myfree(array_copy);
                return AspRunResult_OutOfDataMemory;
            }
        }
    }
    else
    {
        return AspRunResult_UnexpectedType;
    }


    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_find
    (AspEngine *engine,
     AspDataEntry *array,
     AspDataEntry *comparison_value,
     AspDataEntry *condition,
     AspDataEntry *tolerance,
     AspDataEntry **return_value)
{
    /* This function should return a list of indices where the condition is true. */
    /* The condition could be less than, greater than, less than or equal to, greater than or equal to, or equal to, as a two character string. */
    /* The comparison value should be a numeric value (if real) or a complex value. */
    if (!AspIsAppPointerObject(array))
    {
        return AspRunResult_UnexpectedType;
    }

    /* Get the array */
    int16_t appType = 0;
    asp_array_t *linalg_array = NULL;
    if (!AspAppPointerObjectValues(engine, array, &appType, (void **)&linalg_array))
    {
        return AspRunResult_UnexpectedType;
    }

    if (appType != TYPE_ARRAY || linalg_array->row_count <= 0)
    {
        return AspRunResult_UnexpectedType;
    }

    /* Get the comparison reference */
    complex_t complex_comparison = {0.0f, 0.0f};
    AspRunResult get_comparison = get_complex_from_input(engine, comparison_value, &complex_comparison);

    /* Get the tolerance */
    double tolerance_val = 0.0f;
    if (!AspIsNumeric(tolerance))
    {
        return AspRunResult_UnexpectedType;
    }
    if (!AspFloatValue(tolerance, &tolerance_val))
    {
        return AspRunResult_UnexpectedType;
    }

    if (tolerance_val < 0)
    {
        /* Make the tolerance positive */
        tolerance_val = tolerance_val * -1.0f;
    }

    if (get_comparison != AspRunResult_OK)
    {
        return get_comparison;
    }

    /* Get the comparison type */
    if (!AspIsString(condition))
    {
        return AspRunResult_UnexpectedType;
    }

    /* Get the number of bytes in the comparison string (should be 2) */
    char condition_string[3];
    size_t asp_string_size = 0;
    if (!AspStringValue(engine, condition, &asp_string_size, NULL, 0, 0) || asp_string_size != 2)
    {
        return AspRunResult_Application;
    }
    AspStringValue(engine, condition, &asp_string_size, condition_string, 0, sizeof(condition_string));

    //Do a lexicographical ordering here where the real part is considered first, and if the real parts are equal, the larger number is said to be the number with the larger complex portion
    int condition_type = -1;
    if (strncmp(condition_string,"lt",sizeof(condition_string)) == 0)
    {
        condition_type = CONDITION_LT;
    }
    else if (strncmp(condition_string,"gt",sizeof(condition_string)) == 0)
    {
        condition_type = CONDITION_GT;
    }
    else if (strncmp(condition_string,"eq",sizeof(condition_string)) == 0)
    {
        condition_type = CONDITION_EQ;
    }
    else if (strncmp(condition_string,"ne",sizeof(condition_string)) == 0)
    {
        condition_type = CONDITION_NE;
    }
    else if (strncmp(condition_string,"le",sizeof(condition_string)) == 0)
    {
        condition_type = CONDITION_LE;
    }
    else if (strncmp(condition_string,"ge",sizeof(condition_string)) == 0)
    {
        condition_type = CONDITION_GE;
    }
    else
    {
        /* Not a supported comparison method. */
        return AspRunResult_Application;
    }

    *return_value = AspNewList(engine);
    if (return_value == NULL)
    {
        return AspRunResult_OutOfDataMemory;
    }

    /* Iterate through the array, checking each. */
    if (linalg_array->column_count <= 0)
    {
        /* This is a 1D array, we should only traverse the rows, and return just integer indices */
        for (int row = 0; row < linalg_array->row_count; row++)
        {
            bool condition_met = false;
            switch(condition_type)
            {
                case CONDITION_LT:
                    condition_met = (linalg_array->data[row].real < complex_comparison.real && abs(linalg_array->data[row].real - complex_comparison.real) > tolerance_val) || (abs(linalg_array->data[row].real - complex_comparison.real) < tolerance_val && linalg_array->data[row].imaginary < complex_comparison.imaginary && abs(linalg_array->data[row].imaginary - complex_comparison.imaginary) > tolerance_val);
                    break;
                case CONDITION_GT:
                    condition_met = (linalg_array->data[row].real > complex_comparison.real && abs(linalg_array->data[row].real - complex_comparison.real) > tolerance_val) || (abs(linalg_array->data[row].real - complex_comparison.real) < tolerance_val && linalg_array->data[row].imaginary > complex_comparison.imaginary && abs(linalg_array->data[row].imaginary - complex_comparison.imaginary) > tolerance_val);
                    break;
                case CONDITION_EQ:
                    condition_met = abs(linalg_array->data[row].real - complex_comparison.real) <= tolerance_val && abs(linalg_array->data[row].imaginary - complex_comparison.imaginary) <= tolerance_val;
                    break;
                case CONDITION_NE:
                    condition_met = abs(linalg_array->data[row].real - complex_comparison.real) > tolerance_val || abs(linalg_array->data[row].imaginary - complex_comparison.imaginary) > tolerance_val;
                    break;
                case CONDITION_LE:
                    condition_met = linalg_array->data[row].real < complex_comparison.real || (abs(linalg_array->data[row].real - complex_comparison.real) < tolerance_val && (linalg_array->data[row].imaginary <= complex_comparison.imaginary || abs(linalg_array->data[row].imaginary - complex_comparison.imaginary) < tolerance_val));
                    break;
                case CONDITION_GE:
                    condition_met = linalg_array->data[row].real > complex_comparison.real || (abs(linalg_array->data[row].real - complex_comparison.real) < tolerance_val && (linalg_array->data[row].imaginary >= complex_comparison.imaginary || abs(linalg_array->data[row].imaginary - complex_comparison.imaginary) < tolerance_val));
                    break;
                default:
                    // This should never happen as if it is not one of these values, we should have broken out of the function earlier
                    break;
            }
            if (condition_met)
            {
                AspDataEntry *row_idx = AspNewInteger(engine, row);
                if (row_idx == NULL || !AspListAppend(engine, *return_value, row_idx, true))
                {
                    return AspRunResult_OutOfDataMemory;
                }
            }
        }
    }
    else
    {
        /* This is a 2D array, we should traverse rows and columns, and should return a tuple for each index. */
        for (int row = 0; row < linalg_array->row_count; row++)
        {
            for (int column = 0; column < linalg_array->column_count; column++)
            {
                bool condition_met = false;
                switch(condition_type)
                {
                    case CONDITION_LT:
                        condition_met = (linalg_array->data[(row*linalg_array->column_count) + column].real < complex_comparison.real && abs(linalg_array->data[(row*linalg_array->column_count) + column].real - complex_comparison.real) > tolerance_val) || (abs(linalg_array->data[(row*linalg_array->column_count) + column].real - complex_comparison.real) < tolerance_val && linalg_array->data[(row*linalg_array->column_count) + column].imaginary < complex_comparison.imaginary && abs(linalg_array->data[row].imaginary - complex_comparison.imaginary) > tolerance_val);
                        break;
                    case CONDITION_GT:
                        condition_met = (linalg_array->data[(row*linalg_array->column_count) + column].real > complex_comparison.real && abs(linalg_array->data[(row*linalg_array->column_count) + column].real - complex_comparison.real) > tolerance_val) || (abs(linalg_array->data[(row*linalg_array->column_count) + column].real - complex_comparison.real) < tolerance_val && linalg_array->data[(row*linalg_array->column_count) + column].imaginary > complex_comparison.imaginary && abs(linalg_array->data[(row*linalg_array->column_count) + column].imaginary - complex_comparison.imaginary) > tolerance_val);
                        break;
                    case CONDITION_EQ:
                        condition_met = abs(linalg_array->data[(row*linalg_array->column_count) + column].real - complex_comparison.real) <= tolerance_val && abs(linalg_array->data[(row*linalg_array->column_count) + column].imaginary - complex_comparison.imaginary) <= tolerance_val;
                        break;
                    case CONDITION_NE:
                        condition_met = abs(linalg_array->data[(row*linalg_array->column_count) + column].real - complex_comparison.real) > tolerance_val || abs(linalg_array->data[(row*linalg_array->column_count) + column].imaginary - complex_comparison.imaginary) > tolerance_val;
                        break;
                    case CONDITION_LE:
                        condition_met = linalg_array->data[(row*linalg_array->column_count) + column].real < complex_comparison.real || (abs(linalg_array->data[(row*linalg_array->column_count) + column].real - complex_comparison.real) < tolerance_val && (linalg_array->data[(row*linalg_array->column_count) + column].imaginary <= complex_comparison.imaginary || abs(linalg_array->data[(row*linalg_array->column_count) + column].imaginary - complex_comparison.imaginary) < tolerance_val));
                        break;
                    case CONDITION_GE:
                        condition_met = linalg_array->data[(row*linalg_array->column_count) + column].real > complex_comparison.real || (abs(linalg_array->data[(row*linalg_array->column_count) + column].real - complex_comparison.real) < tolerance_val && (linalg_array->data[(row*linalg_array->column_count) + column].imaginary >= complex_comparison.imaginary || abs(linalg_array->data[(row*linalg_array->column_count) + column].imaginary - complex_comparison.imaginary) < tolerance_val));
                        break;
                    default:
                        // This should never happen as if it is not one of these values, we should have broken out of the function earlier
                        break;
                }
                if (condition_met)
                {
                    AspDataEntry *row_idx = AspNewInteger(engine, row);
                    AspDataEntry *column_idx = AspNewInteger(engine, column);
                    AspDataEntry *idx_tuple = AspNewTuple(engine);
                    if (row_idx == NULL || column_idx == NULL || idx_tuple == NULL ||
                        !AspTupleAppend(engine, idx_tuple, row_idx, true) ||
                        !AspTupleAppend(engine, idx_tuple, column_idx, true) ||
                        !AspListAppend(engine, *return_value, idx_tuple, true))
                    {
                        return AspRunResult_OutOfDataMemory;
                    }
                }
            }
        }
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_array_set
    (AspEngine *engine,
     AspDataEntry *array,
     AspDataEntry *index,
     AspDataEntry *value,
     AspDataEntry **return_value)
{
    if (!AspIsAppPointerObject(array))
    {
        return AspRunResult_UnexpectedType;
    }

    int16_t appType = 0;
    asp_array_t *linalg_array = NULL;
    if (!AspAppPointerObjectValues(engine, array, &appType, (void **)&linalg_array))
    {
        return AspRunResult_UnexpectedType;
    }

    if (appType != TYPE_ARRAY || linalg_array->row_count <= 0)
    {
        return AspRunResult_UnexpectedType;
    }

    complex_t update_value = {0.0f, 0.0f};
    AspRunResult parse_value_result = get_complex_from_input(engine, value, &update_value);
    if (parse_value_result != AspRunResult_OK)
    {
        return parse_value_result;
    }

    /* We support tuples, lists, ranges, and integers as indices. Since NumPy does not support sets, we also do not support sets. */
    if (AspIsTuple(index))
    {
        /* This should be a tuple of length 2, with a row and column address to update. Tuple indexing is only supported for 2D arrays. */
        int num_tuple_elements = 0;
        AspCount(engine, index, &num_tuple_elements);
        if (linalg_array->column_count <= 0 || num_tuple_elements != 2)
        {
            /* Not a 2D array, or number of tuple elements is incorrect. */
            return AspRunResult_Application;
        }
        /* The elements of the tuple may be a list, an integer, or a range itself. */
        if (AspIsInteger(AspElement(engine,index,0)) && AspIsInteger(AspElement(engine,index,1)))
        {
            /* If both elements are integers, this refers to a single (row,column) coordinate */
            int row_coordinate = 0;
            int column_coordinate = 0;
            if (!AspIntegerValue(AspElement(engine,index,0),&row_coordinate) || !AspIntegerValue(AspElement(engine,index,1),&column_coordinate) )
            {
                return AspRunResult_Application;
            }
            if (row_coordinate < 0 || row_coordinate >= linalg_array->row_count ||
                column_coordinate < 0 || column_coordinate >= linalg_array->column_count)
            {
                return AspRunResult_Application;
            }
            /* Update value now that we know the coordinate is safe to use. */
            linalg_array->data[(row_coordinate*linalg_array->column_count) + column_coordinate] = update_value;
        }
        else if (AspIsList(AspElement(engine,index,0)) && AspIsList(AspElement(engine,index,1)))
        {
            /* If both elements are lists, they must be of the same length, at which point this refers to a sequence of (row,column) pairs. */
            int num_row_coordinates = 0;
            int num_col_coordinates = 0;
            AspCount(engine, AspElement(engine,index,0), &num_row_coordinates);
            AspCount(engine, AspElement(engine,index,1), &num_col_coordinates);
            /* Check if valid dimensions of each list. */
            if (num_row_coordinates != num_col_coordinates || num_row_coordinates <= 0)
            {
                return AspRunResult_Application;
            }
            for (int coordinate_index = 0; coordinate_index < num_row_coordinates; coordinate_index++)
            {
                if (!AspIsInteger(AspElement(engine, AspElement(engine,index,0), coordinate_index)) ||
                    !AspIsInteger(AspElement(engine, AspElement(engine,index,1), coordinate_index)))
                {
                    /* One of the values is not an integer (not indexible) */
                    return AspRunResult_Application;
                }
                int row_coordinate = 0;
                int column_coordinate = 0;
                if (!AspIntegerValue(AspElement(engine, AspElement(engine,index,0), coordinate_index), &row_coordinate) ||
                    !AspIntegerValue(AspElement(engine, AspElement(engine,index,1), coordinate_index), &column_coordinate) )
                {
                    /* Could not extract integer values. */
                    return AspRunResult_Application;
                }
                if (row_coordinate < 0 || row_coordinate >= linalg_array->row_count ||
                    column_coordinate < 0 || column_coordinate >= linalg_array->column_count)
                {
                    /* Indices out of range. */
                    return AspRunResult_Application;
                }
                /* Update value now that we know the coordinate is safe to use. */
                linalg_array->data[(row_coordinate*linalg_array->column_count) + column_coordinate] = update_value;
            }
        }
        else if (AspIsRange(AspElement(engine,index,0)) && AspIsRange(AspElement(engine,index,1)))
        {
            /* If both elements are ranges, it is treated that the first range is a list of rows, for each row in that range, update all column values from the second range. */
            /* Extract range values. */
            int32_t row_range_start = 0;
            int32_t row_range_end = 0;
            int32_t row_range_step = 0;
            bool row_range_bounded = false;
            AspRangeValues(engine, AspElement(engine,index,0), &row_range_start, &row_range_end, &row_range_step, &row_range_bounded);
            int32_t col_range_start = 0;
            int32_t col_range_end = 0;
            int32_t col_range_step = 0;
            bool col_range_bounded = false;
            AspRangeValues(engine, AspElement(engine,index,1), &col_range_start, &col_range_end, &col_range_step, &col_range_bounded);
            /* Those values must not exceed the size of the array. */
            if (row_range_step == 0 || col_range_step == 0 ||
                row_range_start < 0 || col_range_start < 0 ||
                row_range_start >= linalg_array->row_count || col_range_start >= linalg_array->column_count ||
                (row_range_bounded && row_range_end < 0) || (col_range_bounded && col_range_end < 0) ||
                (row_range_bounded && row_range_end >= linalg_array->row_count) || (col_range_bounded && col_range_end >= linalg_array->column_count))
            {
                /* Cannot update values with zero step (invalid), a negative start (no negative indices), or a negative end (only if it is a bounded array. Unbounded arrays are legal too as they refer to "till the end") */
                return AspRunResult_Application;
            }
            /* Get the number of row values. */
            int num_row_values = 0;
            if (row_range_bounded)
            {
                num_row_values = (int)ceil((float)(row_range_end - row_range_start)/(float)row_range_step);
            }
            else
            {
                /* Unbounded, go either all the way to the start of the array, or all the way to the end of the array. */
                if (row_range_step < 0)
                {
                    num_row_values = (int)ceil((float)(-1*row_range_start)/(float)row_range_step);
                }
                else
                {
                    num_row_values = (int)ceil((float)(linalg_array->row_count - row_range_start)/(float)row_range_step);
                }
            }

            /* Get the number of column values. */
            int num_col_values = 0;
            if (col_range_bounded)
            {
                num_col_values = (int)ceil((float)(col_range_end - col_range_start)/(float)col_range_step);
            }
            else
            {
                /* Unbounded, go either all the way to the start of the array, or all the way to the end of the array. */
                if (col_range_step < 0)
                {
                    num_col_values = (int)ceil((float)(-1*col_range_start)/(float)col_range_step);
                }
                else
                {
                    num_col_values = (int)ceil((float)(linalg_array->column_count - col_range_start)/(float)col_range_step);
                }
            }

            if (num_row_values <= 0 || num_col_values <= 0)
            {
                /* Cannot edit zero elements of the array. Simply do nothing and return, as NumPy does */
                return AspRunResult_OK;
            }

            int row_index = row_range_start;
            for (int rows_edited = 0; rows_edited < num_row_values; rows_edited++)
            {
                int column_index = col_range_start;
                for (int columns_edited = 0; columns_edited < num_col_values; columns_edited++)
                {
                    linalg_array->data[(row_index*linalg_array->column_count) + column_index] = update_value;
                    column_index += col_range_step;
                }
                row_index += row_range_step;
            }
        }
        else if ( (AspIsList(AspElement(engine,index,0)) && AspIsInteger(AspElement(engine,index,1))) ||
                  (AspIsInteger(AspElement(engine,index,0)) && AspIsList(AspElement(engine,index,1))) )
        {
            /* If one element is an integer and the other is a list, this refers to either ([list of rows],column) or (row,[list of columns]) to update. */
            /* If list of rows */
            if ( AspIsList(AspElement(engine,index,0)) )
            {
                /* Get column index. */
                int column_index = 0;
                if (!AspIntegerValue(AspElement(engine,index,1), &column_index) ||
                    column_index < 0 || column_index >= linalg_array->column_count)
                {
                    /* Could not extract integer values, or column value out of range. */
                    return AspRunResult_Application;
                }

                int num_list_elements = 0;
                AspCount(engine, AspElement(engine,index,0), &num_list_elements);
                if (num_list_elements <= 0)
                {
                    /* As in NumPy, here we simply update no values, and return OK*/
                    return AspRunResult_OK;
                }
                for (int index_list_index = 0; index_list_index < num_list_elements; index_list_index++)
                {
                    int row_index = 0;
                    if ( !AspIsInteger(AspElement(engine,AspElement(engine,index,0),index_list_index)) ||
                         !AspIntegerValue(AspElement(engine,AspElement(engine,index,0),index_list_index), &row_index) ||
                         row_index < 0 || row_index >= linalg_array->row_count)
                    {
                        /* Could not extract integer values, or row value out of range. */
                        return AspRunResult_Application;
                    }
                    linalg_array->data[(row_index*linalg_array->column_count) + column_index] = update_value;
                }
            }
            else
            {
                /* Get row index. */
                int row_index = 0;
                if (!AspIntegerValue(AspElement(engine,index,0), &row_index) ||
                    row_index < 0 || row_index >= linalg_array->row_count)
                {
                    /* Could not extract integer values, or column value out of range. */
                    return AspRunResult_Application;
                }

                int num_list_elements = 0;
                AspCount(engine, AspElement(engine,index,1), &num_list_elements);
                if (num_list_elements <= 0)
                {
                    /* As in NumPy, here we simply update no values, and return OK*/
                    return AspRunResult_OK;
                }
                for (int index_list_index = 0; index_list_index < num_list_elements; index_list_index++)
                {
                    int column_index = 0;
                    if ( !AspIsInteger(AspElement(engine,AspElement(engine,index,1),index_list_index)) ||
                         !AspIntegerValue(AspElement(engine,AspElement(engine,index,1),index_list_index), &column_index) ||
                         column_index < 0 || column_index >= linalg_array->column_count)
                    {
                        /* Could not extract integer values, or row value out of range. */
                        return AspRunResult_Application;
                    }
                    linalg_array->data[(row_index*linalg_array->column_count) + column_index] = update_value;
                }
            }
        }
        else if ( (AspIsRange(AspElement(engine,index,0)) && AspIsInteger(AspElement(engine,index,1))) ||
                  (AspIsInteger(AspElement(engine,index,0)) && AspIsRange(AspElement(engine,index,1))) )
        {
            /* If one element is an integer and the other is a range, this refers to either (row,(range of columns)) or ((range of rows),column) to update. */
            if ( AspIsRange(AspElement(engine,index,0)) )
            {
                /* Range of rows, single column. */
                /* Extract column value. */
                int column_index = 0;
                if (!AspIntegerValue(AspElement(engine,index,1), &column_index) ||
                    column_index < 0 || column_index >= linalg_array->column_count)
                {
                    /* Could not extract integer values, or column value out of range. */
                    return AspRunResult_Application;
                }

                /* Extract and verify range values. */
                int32_t range_start = 0;
                int32_t range_end = 0;
                int32_t range_step = 0;
                bool range_bounded = false;
                AspRangeValues(engine, AspElement(engine,index,0), &range_start, &range_end, &range_step, &range_bounded);
                /* Those values must not exceed the size of the array. */
                if (range_step == 0 || range_start < 0 || range_start >= linalg_array->row_count || (range_bounded && range_end < 0) || (range_bounded && range_end >= linalg_array->row_count))
                {
                    /* Cannot update values with zero step (invalid), a negative start (no negative indices), or a negative end (only if it is a bounded array. Unbounded arrays are legal too as they refer to "till the end") */
                    return AspRunResult_Application;
                }
                /* This should set values as if it were an integer input for each value it the range*/
                int num_values = 0;
                if (range_bounded)
                {
                    num_values = (int)ceil((float)(range_end - range_start)/(float)range_step);
                }
                else
                {
                    if (range_step < 0)
                    {
                        num_values = (int)ceil((float)(-1*range_start)/(float)range_step);
                    }
                    else
                    {
                        num_values = (int)ceil((float)(linalg_array->row_count - range_start)/(float)range_step);
                    }
                }

                if (num_values <= 0)
                {
                    /* Cannot edit zero elements of the array. Simply do nothing and return, as NumPy does */
                    return AspRunResult_OK;
                }

                /* Update all rows in the range at the specified column. */
                int row_index = range_start;
                for (int values_updated = 0; values_updated < num_values; values_updated++)
                {
                    linalg_array->data[(row_index*linalg_array->column_count) + column_index] = update_value;
                    row_index += range_step;
                }
            }
            else
            {
                /* Range of columns, single row. */
                /* Extract row value. */
                int row_index = 0;
                if (!AspIntegerValue(AspElement(engine,index,0), &row_index) ||
                    row_index < 0 || row_index >= linalg_array->row_count)
                {
                    /* Could not extract integer values, or column value out of range. */
                    return AspRunResult_Application;
                }

                /* Extract and verify range values. */
                int32_t range_start = 0;
                int32_t range_end = 0;
                int32_t range_step = 0;
                bool range_bounded = false;
                AspRangeValues(engine, AspElement(engine,index,1), &range_start, &range_end, &range_step, &range_bounded);
                /* Those values must not exceed the size of the array. */
                if (range_step == 0 || range_start < 0 || range_start >= linalg_array->column_count || (range_bounded && range_end < 0) || (range_bounded && range_end >= linalg_array->column_count))
                {
                    /* Cannot update values with zero step (invalid), a negative start (no negative indices), or a negative end (only if it is a bounded array. Unbounded arrays are legal too as they refer to "till the end") */
                    return AspRunResult_Application;
                }
                /* This should set values as if it were an integer input for each value it the range*/
                int num_values = 0;
                if (range_bounded)
                {
                    num_values = (int)ceil((float)(range_end - range_start)/(float)range_step);
                }
                else
                {
                    if (range_step < 0)
                    {
                        num_values = (int)ceil((float)(-1*range_start)/(float)range_step);
                    }
                    else
                    {
                        num_values = (int)ceil((float)(linalg_array->column_count - range_start)/(float)range_step);
                    }
                }

                if (num_values <= 0)
                {
                    /* Cannot edit zero elements of the array. Simply do nothing and return, as NumPy does */
                    return AspRunResult_OK;
                }

                /* Update all columns in the range at the specified row. */
                int column_index = range_start;
                for (int values_updated = 0; values_updated < num_values; values_updated++)
                {
                    linalg_array->data[(row_index*linalg_array->column_count) + column_index] = update_value;
                    column_index += range_step;
                }
            }
        }
        else if ( (AspIsRange(AspElement(engine,index,0)) && AspIsList(AspElement(engine,index,1))) ||
                  (AspIsList(AspElement(engine,index,0)) && AspIsRange(AspElement(engine,index,1))) )
        {
            /* If one element is a list, and the other is a range, this refers to either ([list of rows],(range of columns within each of the list of rows)) or ((range of rows),[list of columns within each of the rows to update])*/
            if ( AspIsRange(AspElement(engine,index,0)) )
            {
                /* Range of rows, list of cols. */
                /* Extract and verify range values. */
                int32_t range_start = 0;
                int32_t range_end = 0;
                int32_t range_step = 0;
                bool range_bounded = false;
                AspRangeValues(engine, AspElement(engine,index,0), &range_start, &range_end, &range_step, &range_bounded);
                /* Those values must not exceed the size of the array. */
                if (range_step == 0 || range_start < 0 || range_start >= linalg_array->row_count || (range_bounded && range_end < 0) || (range_bounded && range_end >= linalg_array->row_count))
                {
                    /* Cannot update values with zero step (invalid), a negative start (no negative indices), or a negative end (only if it is a bounded array. Unbounded arrays are legal too as they refer to "till the end") */
                    return AspRunResult_Application;
                }
                /* This should set values as if it were an integer input for each value it the range*/
                int num_values = 0;
                if (range_bounded)
                {
                    num_values = (int)ceil((float)(range_end - range_start)/(float)range_step);
                }
                else
                {
                    if (range_step < 0)
                    {
                        num_values = (int)ceil((float)(-1*range_start)/(float)range_step);
                    }
                    else
                    {
                        num_values = (int)ceil((float)(linalg_array->row_count - range_start)/(float)range_step);
                    }
                }

                if (num_values <= 0)
                {
                    /* Cannot edit zero elements of the array. Simply do nothing and return, as NumPy does */
                    return AspRunResult_OK;
                }

                /* Extract row values. */
                int num_list_values = 0;
                AspCount(engine, AspElement(engine,index,1), &num_list_values);
                if (num_list_values <= 0)
                {
                    /* Cannot edit zero elements of the array. Simply do nothing and return, as NumPy does */
                    return AspRunResult_OK;
                }

                for (int index_list_index = 0; index_list_index < num_list_values; index_list_index++)
                {
                    int column_index = 0;
                    if (!AspIsInteger(AspElement(engine,AspElement(engine,index,1),index_list_index)) ||
                        !AspIntegerValue(AspElement(engine,AspElement(engine,index,1),index_list_index), &column_index) ||
                        column_index < 0 || column_index >= linalg_array->column_count)
                    {
                        /* Could not extract integer values, or column value out of range. */
                        return AspRunResult_Application;
                    }

                    /* Update all columns in the range at the specified row. */
                    int row_index = range_start;
                    for (int values_updated = 0; values_updated < num_values; values_updated++)
                    {
                        linalg_array->data[(row_index*linalg_array->column_count) + column_index] = update_value;
                        row_index += range_step;
                    }
                }
            }
            else
            {
                /* Range of columns, list of rows. */
                /* Extract and verify range values. */
                int32_t range_start = 0;
                int32_t range_end = 0;
                int32_t range_step = 0;
                bool range_bounded = false;
                AspRangeValues(engine, AspElement(engine,index,1), &range_start, &range_end, &range_step, &range_bounded);
                /* Those values must not exceed the size of the array. */
                if (range_step == 0 || range_start < 0 || range_start >= linalg_array->column_count || (range_bounded && range_end < 0) || (range_bounded && range_end >= linalg_array->column_count))
                {
                    /* Cannot update values with zero step (invalid), a negative start (no negative indices), or a negative end (only if it is a bounded array. Unbounded arrays are legal too as they refer to "till the end") */
                    return AspRunResult_Application;
                }
                /* This should set values as if it were an integer input for each value it the range*/
                int num_values = 0;
                if (range_bounded)
                {
                    num_values = (int)ceil((float)(range_end - range_start)/(float)range_step);
                }
                else
                {
                    if (range_step < 0)
                    {
                        num_values = (int)ceil((float)(-1*range_start)/(float)range_step);
                    }
                    else
                    {
                        num_values = (int)ceil((float)(linalg_array->column_count - range_start)/(float)range_step);
                    }
                }

                if (num_values <= 0)
                {
                    /* Cannot edit zero elements of the array. Simply do nothing and return, as NumPy does */
                    return AspRunResult_OK;
                }

                /* Extract row values. */
                int num_list_values = 0;
                AspCount(engine, AspElement(engine,index,0), &num_list_values);
                if (num_list_values <= 0)
                {
                    /* Cannot edit zero elements of the array. Simply do nothing and return, as NumPy does */
                    return AspRunResult_OK;
                }

                for (int index_list_index = 0; index_list_index < num_list_values; index_list_index++)
                {
                    int row_index = 0;
                    if (!AspIsInteger(AspElement(engine,AspElement(engine,index,0),index_list_index)) ||
                        !AspIntegerValue(AspElement(engine,AspElement(engine,index,0),index_list_index), &row_index) ||
                        row_index < 0 || row_index >= linalg_array->row_count)
                    {
                        /* Could not extract integer values, or column value out of range. */
                        return AspRunResult_Application;
                    }

                    /* Update all columns in the range at the specified row. */
                    int column_index = range_start;
                    for (int values_updated = 0; values_updated < num_values; values_updated++)
                    {
                        linalg_array->data[(row_index*linalg_array->column_count) + column_index] = update_value;
                        column_index += range_step;
                    }
                }
            }
        }
        else
        {
            return AspRunResult_Application;
        }
    }
    else if (AspIsList(index))
    {
        /* This should be either a list of integers, or a list of tuples. */
        /* If the elements are integers, treat each as an integer input. */
        /* If the elements are tuples, only (row,column) integer value tuples are supported. */
        int num_list_elements = 0;
        AspCount(engine, index, &num_list_elements);
        if (num_list_elements <= 0)
        {
            /* As in NumPy, here we simply update no values, and return OK*/
            return AspRunResult_OK;
        }

        /* Iterate through list of elements, updating as required. */
        for (int index_list_index = 0; index_list_index < num_list_elements; index_list_index++)
        {
            if (AspIsInteger(AspElement(engine,index,index_list_index)))
            {
                /* Extract the index and value parameters. */
                int update_position = 0;
                if (!AspIntegerValue(AspElement(engine,index,index_list_index), &update_position))
                {
                    return AspRunResult_Application;
                }
                /* Check that the index is in range. In both the 1D and 2D cases, the row_count is what is being indexed, so check its max. */
                if (update_position >= linalg_array->row_count)
                {
                    return AspRunResult_Application;
                }
                /* This must be a non-negative integer */
                if (linalg_array->column_count <= 0)
                {
                    /* If we are updating a 1D array, this index refers to the element index (ie. column number)*/
                    /* Update value at index*/
                    linalg_array->data[update_position] = update_value;
                }
                else
                {
                    /* If this is a 2D array, this should update all elements in the row of this index (ex. update all columns in row number 3) */
                    for (int column = 0; column < linalg_array->column_count; column++)
                    {
                        linalg_array->data[(update_position*linalg_array->column_count) + column] = update_value;
                    }
                }
            }
            else if (AspIsTuple(AspElement(engine,index,index_list_index)))
            {
                int num_tuple_values = 0;
                AspCount(engine, AspElement(engine,index,index_list_index), &num_tuple_values);
                if (num_tuple_values != 2)
                {
                    return AspRunResult_Application;
                }
                /* Extract row and column index to update. */
                if (!AspIsInteger(AspElement(engine,AspElement(engine,index,index_list_index),0)) || !AspIsInteger(AspElement(engine,AspElement(engine,index,index_list_index),1)) )
                {
                    return AspRunResult_Application;
                }
                int row_coordinate = 0;
                int column_coordinate = 0;
                if (!AspIntegerValue(AspElement(engine,AspElement(engine,index,index_list_index),0), &row_coordinate) ||
                    !AspIntegerValue(AspElement(engine,AspElement(engine,index,index_list_index),1), &column_coordinate) )
                {
                    return AspRunResult_Application;
                }
                if (row_coordinate < 0 || row_coordinate >= linalg_array->row_count ||
                    column_coordinate < 0 || column_coordinate >= linalg_array->column_count) //Note that this will catch the case where we're doing a 1D array. Tuple indexing is only supported for 2D arrays.
                {
                    return AspRunResult_Application;
                }
                /* Update value now that we know the coordinate is safe to use. */
                linalg_array->data[(row_coordinate*linalg_array->column_count) + column_coordinate] = update_value;
            }
            else
            {
                return AspRunResult_Application;
            }
        }

    }
    else if (AspIsRange(index))
    {
        /* This must be a range containing only non-negative values. */
        int32_t range_start = 0;
        int32_t range_end = 0;
        int32_t range_step = 0;
        bool range_bounded = false;
        AspRangeValues(engine, index, &range_start, &range_end, &range_step, &range_bounded);
        /* Those values must not exceed the size of the array. */
        if (range_step == 0 || range_start < 0 || range_start >= linalg_array->row_count || (range_bounded && range_end < 0) || (range_bounded && range_end >= linalg_array->row_count))
        {
            /* Cannot update values with zero step (invalid), a negative start (no negative indices), or a negative end (only if it is a bounded array. Unbounded arrays are legal too as they refer to "till the end") */
            return AspRunResult_Application;
        }
        /* This should set values as if it were an integer input for each value it the range*/
        int num_values = 0;
        if (range_bounded)
        {
            num_values = (int)ceil((float)(range_end - range_start)/(float)range_step);
        }
        else
        {
            if (range_step < 0)
            {
                num_values = (int)ceil((float)(-1*range_start)/(float)range_step);
            }
            else
            {
                num_values = (int)ceil((float)(linalg_array->row_count - range_start)/(float)range_step);
            }
        }

        if (num_values <= 0)
        {
            /* Cannot edit zero elements of the array. Simply do nothing and return, as NumPy does */
            return AspRunResult_OK;
        }

        if (linalg_array->column_count <= 0)
        {
            /* If we are updating a 1D array, this index refers to the elements indices (ie. column number)*/
            /* Update value at index*/
            int update_position = range_start;
            for (int values_updated = 0; values_updated < num_values; values_updated++)
            {
                linalg_array->data[update_position] = update_value;
                update_position += range_step;
            }
        }
        else
        {
            /* If this is a 2D array, this should update all elements in the row of the range values (ex. update all columns in row number 3) */
            int update_position = range_start;
            for (int values_updated = 0; values_updated < num_values; values_updated++)
            {
                for (int column = 0; column < linalg_array->column_count; column++)
                {
                    linalg_array->data[(update_position*linalg_array->column_count) + column] = update_value;
                }
                update_position += range_step;
            }
        }
    }
    else if (AspIsInteger(index))
    {
        /* Extract the index and value parameters. */
        int update_position = 0;
        if (!AspIntegerValue(index, &update_position))
        {
            return AspRunResult_Application;
        }
        /* Check that the index is in range. In both the 1D and 2D cases, the row_count is what is being indexed, so check its max. */
        if (update_position >= linalg_array->row_count)
        {
            return AspRunResult_Application;
        }
        /* This must be a non-negative integer */
        if (linalg_array->column_count <= 0)
        {
            /* If we are updating a 1D array, this index refers to the element index (ie. column number)*/
            /* Update value at index*/
            linalg_array->data[update_position] = update_value;
        }
        else
        {
            /* If this is a 2D array, this should update all elements in the row of this index (ex. update all columns in row number 3) */
            for (int column = 0; column < linalg_array->column_count; column++)
            {
                linalg_array->data[(update_position*linalg_array->column_count) + column] = update_value;
            }
        }
    }
    else
    {
        return AspRunResult_UnexpectedType;
    }


    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_add
    (AspEngine *engine,
     AspDataEntry *x,
     AspDataEntry *y,
     AspDataEntry **return_value)
{
    /* Performs x + y. */
    if (AspIsAppPointerObject(x) && AspIsAppPointerObject(y))
    {
        /* If both are arrays, process directl.
           If the arrays are not the same shape, error.
         */
        int16_t appType = 0;
        asp_array_t *linalg_array = NULL;
        int16_t appTypeY = 0;
        asp_array_t *linalg_array_y = NULL;
        if (!AspAppPointerObjectValues(engine, x, &appType, (void **)&linalg_array) ||
            !AspAppPointerObjectValues(engine, y, &appTypeY, (void **)&linalg_array_y) ||
            appType != TYPE_ARRAY)
        {
            return AspRunResult_UnexpectedType;
        }

        if (linalg_array->row_count <= 0 ||
            linalg_array->row_count != linalg_array_y->row_count ||
            linalg_array->column_count != linalg_array_y->column_count)
        { //This is an invalid matrix, or they can't be broadcast together
            return AspRunResult_Application;
        }

        /* Create a new array of the same dimensions. */
        int rows = linalg_array->row_count;
        int columns = linalg_array->column_count;
        if (columns <= 0)
        {
            /* 1D array, use 1 column.*/
            columns = 1;
        }

        asp_array_t *array_copy = NULL;
        if (!asp_array_add(linalg_array, linalg_array_y, &array_copy))
        {
            if (array_copy != NULL)
            {
                myfree(array_copy);
            }
            return AspRunResult_Application;
        }

        *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
        if (*return_value == NULL)
        {
            myfree(array_copy);
            return AspRunResult_OutOfDataMemory;
        }
    }
    else if (AspIsAppPointerObject(x) && (AspIsTuple(y) || AspIsNumeric(y)))
    {
        /* Apply constant y to every element in x. */
        complex_t y_value = {0.0f, 0.0f};
        AspRunResult parse_inputs = get_complex_from_input(engine, y, &y_value);
        if (parse_inputs != AspRunResult_OK)
        {
            return parse_inputs;
        }

        int16_t appType = 0;
        asp_array_t *linalg_array = NULL;
        if (!AspAppPointerObjectValues(engine, x, &appType, (void **)&linalg_array) ||
            appType != TYPE_ARRAY)
        {
            return AspRunResult_UnexpectedType;
        }

        if (linalg_array->row_count <= 0)
        { //This is an invalid matrix
            return AspRunResult_Application;
        }

        /* Create a new array of the same dimensions. */
        int rows = linalg_array->row_count;
        int columns = linalg_array->column_count;
        if (columns <= 0)
        {
            /* 1D array, use 1 column.*/
            columns = 1;
        }

        asp_array_t *array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + rows*columns*sizeof(complex_t));
        if (array_copy == NULL)
        {
            return AspRunResult_Application;
        }
        array_copy->row_count = linalg_array->row_count;
        array_copy->column_count = linalg_array->column_count;
        for (int row = 0; row < rows; row++)
        {
            for (int column = 0; column < columns; column++)
            {
                array_copy->data[(row*columns) + column] = complex_add(linalg_array->data[(row*columns) + column], y_value);
            }
        }

        *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
        if (*return_value == NULL)
        {
            myfree(array_copy);
            return AspRunResult_OutOfDataMemory;
        }
    }
    else if ((AspIsTuple(x) || AspIsNumeric(x)) && AspIsAppPointerObject(y))
    {
        /* Apply constant x to every element in y. */
        complex_t x_value = {0.0f, 0.0f};
        AspRunResult parse_inputs = get_complex_from_input(engine, x, &x_value);
        if (parse_inputs != AspRunResult_OK)
        {
            return parse_inputs;
        }

        int16_t appType = 0;
        asp_array_t *linalg_array = NULL;
        if (!AspAppPointerObjectValues(engine, y, &appType, (void **)&linalg_array) ||
            appType != TYPE_ARRAY)
        {
            return AspRunResult_UnexpectedType;
        }

        if (linalg_array->row_count <= 0)
        { //This is an invalid matrix
            return AspRunResult_Application;
        }

        /* Create a new array of the same dimensions. */
        int rows = linalg_array->row_count;
        int columns = linalg_array->column_count;
        if (columns <= 0)
        {
            /* 1D array, use 1 column.*/
            columns = 1;
        }

        asp_array_t *array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + rows*columns*sizeof(complex_t));
        if (array_copy == NULL)
        {
            return AspRunResult_Application;
        }
        array_copy->row_count = linalg_array->row_count;
        array_copy->column_count = linalg_array->column_count;
        for (int row = 0; row < rows; row++)
        {
            for (int column = 0; column < columns; column++)
            {
                array_copy->data[(row*columns) + column] = complex_add(x_value,linalg_array->data[(row*columns) + column]);
            }
        }

        *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
        if (*return_value == NULL)
        {
            myfree(array_copy);
            return AspRunResult_OutOfDataMemory;
        }
    }
    else if ((AspIsTuple(x) || AspIsNumeric(x)) && (AspIsTuple(y) || AspIsNumeric(y)))
    {
        /* These are both single values, compute and return a single value. */
        complex_t x_value = {0.0f, 0.0f};
        complex_t y_value = {0.0f, 0.0f};
        AspRunResult parse_inputs = get_complex_from_input(engine, x, &x_value);
        if (parse_inputs != AspRunResult_OK)
        {
            return parse_inputs;
        }
        parse_inputs = get_complex_from_input(engine, y, &y_value);
        if (parse_inputs != AspRunResult_OK)
        {
            return parse_inputs;
        }
        complex_t result = complex_add(x_value, y_value);
        AspRunResult set_return_value = complex_to_data_entry(engine, result, return_value);
        if (set_return_value != AspRunResult_OK)
        {
            return set_return_value;
        }
    }
    else
    {
        return AspRunResult_UnexpectedType;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_shape
    (AspEngine *engine,
     AspDataEntry *array,
     AspDataEntry **return_value)
{
    if (!AspIsAppPointerObject(array))
    {
        return AspRunResult_UnexpectedType;
    }

    int16_t appType = 0;
    asp_array_t *linalg_array = NULL;
    if ( !AspAppPointerObjectValues(engine, array, &appType, (void **)&linalg_array) || appType != TYPE_ARRAY)
    {
        return AspRunResult_UnexpectedType;
    }

    *return_value = AspNewTuple(engine);
    AspDataEntry *row_count = AspNewInteger(engine, linalg_array->row_count);
    if (*return_value == NULL || row_count == NULL || !AspTupleAppend(engine, *return_value, row_count, true))
    {
        return AspRunResult_OutOfDataMemory;
    }

    if (linalg_array->column_count > 0)
    {
        AspDataEntry *column_count = AspNewInteger(engine, linalg_array->column_count);
        if (!AspTupleAppend(engine, *return_value, column_count, true))
        {
            return AspRunResult_OutOfDataMemory;
        }
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_copy
    (AspEngine *engine,
     AspDataEntry *array,
     AspDataEntry **return_value)
{
    if (!AspIsAppPointerObject(array))
    {
        return AspRunResult_UnexpectedType;
    }

    int16_t appType = 0;
    asp_array_t *linalg_array = NULL;
    asp_array_t *array_copy = NULL;
    if (!AspAppPointerObjectValues(engine, array, &appType, (void **)&linalg_array) ||
        appType != TYPE_ARRAY)
    {
        return AspRunResult_UnexpectedType;
    }

    int rows = linalg_array->row_count;
    int columns = linalg_array->column_count;
    if (columns <= 0)
    {
        /* 1D array, use 1 column.*/
        columns = 1;
    }

    array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + rows*columns*sizeof(complex_t));
    if (array_copy == NULL)
    {
        return AspRunResult_Application;
    }
    /* Copy all array parameters and data. */
    memcpy(array_copy,linalg_array,sizeof(asp_array_t) + rows*columns*sizeof(complex_t));

    *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
    if (*return_value == NULL)
    {
        myfree(array_copy);
        return AspRunResult_OutOfDataMemory;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_vstack
    (AspEngine *engine,
     AspDataEntry *array_top,
     AspDataEntry *array_bottom,
     AspDataEntry **return_value)
{
    if (!AspIsAppPointerObject(array_top) ||
        !AspIsAppPointerObject(array_bottom))
    {
        return AspRunResult_UnexpectedType;
    }

    int16_t appType_top = 0;
    int16_t appType_bottom = 0;
    asp_array_t *linalg_array_top = NULL;
    asp_array_t *linalg_array_bottom = NULL;
    asp_array_t *array_copy = NULL;
    if (!AspAppPointerObjectValues(engine, array_top, &appType_top, (void **)&linalg_array_top) ||
        !AspAppPointerObjectValues(engine, array_bottom, &appType_bottom, (void **)&linalg_array_bottom) ||
        appType_top != TYPE_ARRAY || appType_bottom != TYPE_ARRAY)
    {
        return AspRunResult_UnexpectedType;
    }

    /* Arrays must have the same number of columns. */
    if (linalg_array_top->row_count <= 0 || linalg_array_bottom->row_count <= 0 || linalg_array_top->column_count != linalg_array_bottom->column_count)
    {
        return AspRunResult_Application;
    }

    int columns = linalg_array_top->column_count;
    if (columns <= 0)
    {
        /* 1D array, use 1 column.*/
        columns = 1;
    }

    /* Always produces a 2D array. */
    array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + (linalg_array_top->row_count + linalg_array_bottom->row_count)*columns*sizeof(complex_t));
    if (array_copy == NULL)
    {
        return AspRunResult_Application;
    }
    array_copy->row_count = linalg_array_top->row_count + linalg_array_bottom->row_count;
    array_copy->column_count = columns;
    /* Copy all array data. */
    memcpy(array_copy->data,linalg_array_top->data, linalg_array_top->row_count*columns*sizeof(complex_t));
    memcpy(&array_copy->data[linalg_array_top->row_count*columns],linalg_array_bottom->data, linalg_array_bottom->row_count*columns*sizeof(complex_t));

    *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
    if (*return_value == NULL)
    {
        myfree(array_copy);
        return AspRunResult_OutOfDataMemory;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_hstack
    (AspEngine *engine,
     AspDataEntry *array_left,
     AspDataEntry *array_right,
     AspDataEntry **return_value)
{
    if (!AspIsAppPointerObject(array_left) ||
        !AspIsAppPointerObject(array_right))
    {
        return AspRunResult_UnexpectedType;
    }

    int16_t appType_top = 0;
    int16_t appType_bottom = 0;
    asp_array_t *linalg_array_left = NULL;
    asp_array_t *linalg_array_right = NULL;
    asp_array_t *array_copy = NULL;
    if (!AspAppPointerObjectValues(engine, array_left, &appType_top, (void **)&linalg_array_left) ||
        !AspAppPointerObjectValues(engine, array_right, &appType_bottom, (void **)&linalg_array_right) ||
        appType_top != TYPE_ARRAY || appType_bottom != TYPE_ARRAY)
    {
        return AspRunResult_UnexpectedType;
    }

    /* Arrays must have the same number of rows. */
    if (linalg_array_left->row_count <= 0 || linalg_array_left->row_count != linalg_array_right->row_count)
    {
        return AspRunResult_Application;
    }

    int columns_left = linalg_array_left->column_count;
    int columns_right = linalg_array_right->column_count;
    if (columns_left <= 0)
    {
        /* 1D array, use 1 column.*/
        columns_left = 1;
    }
    if (columns_right <= 0)
    {
        /* 1D array, use 1 column.*/
        columns_right = 1;
    }

    /* Always produces a 2D array. */
    array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + linalg_array_left->row_count*(columns_left + columns_right)*sizeof(complex_t));
    if (array_copy == NULL)
    {
        return AspRunResult_Application;
    }
    array_copy->row_count = linalg_array_left->row_count;
    array_copy->column_count = columns_left + columns_right;
    /* Copy all array data. */
    for (int row = 0; row < array_copy->row_count; row++)
    {
        /* copy left values*/
        for (int col = 0; col < linalg_array_left->column_count; col++)
        {
            array_copy->data[(row*array_copy->column_count) + col] = linalg_array_left->data[(row*linalg_array_left->column_count) + col];
        }

        /* copy right values*/
        for (int col = 0; col < linalg_array_left->column_count; col++)
        {
            array_copy->data[(row*array_copy->column_count) + linalg_array_left->column_count + col] = linalg_array_right->data[(row*linalg_array_left->column_count) + col];
        }
    }

    *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
    if (*return_value == NULL)
    {
        myfree(array_copy);
        return AspRunResult_OutOfDataMemory;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_reshape
    (AspEngine *engine,
     AspDataEntry *array,
     AspDataEntry *new_shape,
     AspDataEntry **return_value)
{
    if (!AspIsAppPointerObject(array))
    {
        return AspRunResult_UnexpectedType;
    }

    int16_t appType = 0;
    asp_array_t *linalg_array = NULL;
    asp_array_t *array_reshaped = NULL;
    if (!AspAppPointerObjectValues(engine, array, &appType, (void **)&linalg_array) ||
        appType != TYPE_ARRAY || linalg_array->row_count <= 0)
    {
        return AspRunResult_UnexpectedType;
    }

    int new_rows = 0;
    int new_columns = 0;
    int old_rows = linalg_array->row_count;
    int old_columns = linalg_array->column_count;
    if (old_columns <= 0)
    {
        /* For the sake of traversing the array, if it is a 1D array, set the column count to 1. */
        old_columns = 1;
    }

    if (AspIsInteger(new_shape))
    {
        /* Our new array should be a 1D array. Ensure it is a valid value which is the same number of elements as is in the old array.*/
        if (!AspIntegerValue(new_shape, &new_rows))
        {
            return AspRunResult_Application;
        }

        if (new_rows < 0)
        {
            /* If the value is negative, set it to be the needed value. */
            new_rows = old_rows*old_columns;
        }
        else if (new_rows != old_rows*old_columns)
        {
            return AspRunResult_Application;
        }
    }
    else if (AspIsTuple(new_shape))
    {
        int num_tuple_values = 0;
        AspCount(engine, new_shape, &num_tuple_values);

        if (num_tuple_values == 2)
        {
            /* Extract row and column index to update. */
            if (!AspIsInteger(AspElement(engine,new_shape,0)) || !AspIsInteger(AspElement(engine,new_shape,1)) )
            {
                return AspRunResult_Application;
            }

            if (!AspIntegerValue(AspElement(engine,new_shape,0), &new_rows) ||
                !AspIntegerValue(AspElement(engine,new_shape,1), &new_columns) ||
                new_rows == 0)
            {
                return AspRunResult_Application;
            }
        }
        else if (num_tuple_values == 1)
        {
            /* Extract row and column index to update. */
            if (!AspIsInteger(AspElement(engine,new_shape,0)) )
            {
                return AspRunResult_Application;
            }

            if (!AspIntegerValue(AspElement(engine,new_shape,0), &new_rows) || new_rows == 0)
            {
                return AspRunResult_Application;
            }
            new_columns = 0;
        }
        else
        {
            return AspRunResult_Application;
        }

        //Note that numpy doesn't raise an error if the new shape is not valid, it returns a copy of the original array. Not sure if we want to mimic that behaviour.
        /* If one of the values is negative, set it to be the needed value if able.*/
        if (new_columns == 0)
        {
            if (new_rows < 0)
            {
                new_rows = old_rows*old_columns;
            }
            else if (new_rows != old_rows*old_columns)
            {
                return AspRunResult_Application;
            }
        }
        else if (new_rows < 0 && new_columns > 0)
        {
            /* Set the number of rows to the value needed by the given number of columns. */
            if ((old_rows*old_columns)%new_columns != 0)
            {
                return AspRunResult_Application;
            }
            new_rows = (old_rows*old_columns)/new_columns;
        }
        else if (new_rows > 0 && new_columns < 0)
        {
            /* Set the number of columns to the value needed by the given number of rows. */
            if ((old_rows*old_columns)%new_rows != 0)
            {
                return AspRunResult_Application;
            }
            new_columns = (old_rows*old_columns)/new_rows;
        }
        else if (new_rows <= 0 || new_rows*new_columns != old_rows*old_columns)
        {
            return AspRunResult_Application;
        }

        /* Check if the new shape is valid. If one parameter is negative, make this value whatever value is necessary to fit the number of parameters.*/

    }
    else
    {
        return AspRunResult_UnexpectedType;
    }

    array_reshaped = (asp_array_t *)mymalloc(sizeof(asp_array_t) + old_rows*old_columns*sizeof(complex_t));
    if (array_reshaped == NULL)
    {
        return AspRunResult_Application;
    }

    /* Copy all data. */
    memcpy(array_reshaped->data,linalg_array->data, old_rows*old_columns*sizeof(complex_t));
    array_reshaped->row_count = new_rows;
    array_reshaped->column_count = new_columns;

    *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_reshaped, linalg_destructor);
    if (*return_value == NULL)
    {
        myfree(array_reshaped);
        return AspRunResult_OutOfDataMemory;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_zeroes
    (AspEngine *engine,
     AspDataEntry *shape,
     AspDataEntry **return_value)
{
    if (!AspIsTuple(shape))
    {
        return AspRunResult_UnexpectedType;
    }

    int num_shape_values = 0;

    AspCount(engine, shape, &num_shape_values);

    asp_array_t *new_array = NULL;

    if (num_shape_values == 2)
    {
        /* Create a 2D array. */
        int rows = 0;
        int columns = 0;
        if (!AspIsInteger(AspElement(engine, shape, 0)) || !AspIsInteger(AspElement(engine, shape, 1)) ||
            !AspIntegerValue(AspElement(engine, shape, 0), &rows) || !AspIntegerValue(AspElement(engine, shape, 1), &columns) ||
            rows <= 0 || columns <= 0)
        {
            return AspRunResult_Application;
        }

        /* Create new array which is memset to all zeroes. */
        new_array = (asp_array_t *)mymalloc(sizeof(asp_array_t) + rows*columns*sizeof(complex_t));
        if (new_array == NULL)
        {
            return AspRunResult_Application;
        }
        memset(new_array,0,sizeof(asp_array_t) + rows*columns*sizeof(complex_t));
        new_array->row_count = rows;
        new_array->column_count = columns;
    }
    else if (num_shape_values == 1)
    {
        /* Create a 1D array. */
        int rows = 0;
        if (!AspIsInteger(AspElement(engine, shape, 0)) ||
            !AspIntegerValue(AspElement(engine, shape, 0), &rows) ||
            rows <= 0 )
        {
            return AspRunResult_Application;
        }

        /* Create new array which is memset to all zeroes. */
        new_array = (asp_array_t *)mymalloc(sizeof(asp_array_t) + rows*sizeof(complex_t));
        if (new_array == NULL)
        {
            return AspRunResult_Application;
        }
        memset(new_array,0,sizeof(asp_array_t) + rows*sizeof(complex_t));
        new_array->row_count = rows;
    }
    else
    {
        return AspRunResult_Application;
    }

    *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, new_array, linalg_destructor);
    if (*return_value == NULL)
    {
        myfree(new_array);
        return AspRunResult_OutOfDataMemory;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_subtract
    (AspEngine *engine,
     AspDataEntry *x,
     AspDataEntry *y,
     AspDataEntry **return_value)
{
    /* Performs x - y. */
    if (AspIsAppPointerObject(x) && AspIsAppPointerObject(y))
    {
        /* If both are arrays, process directl.
           If the arrays are not the same shape, error.
         */
        int16_t appType = 0;
        asp_array_t *linalg_array = NULL;
        int16_t appTypeY = 0;
        asp_array_t *linalg_array_y = NULL;
        if (!AspAppPointerObjectValues(engine, x, &appType, (void **)&linalg_array) ||
            !AspAppPointerObjectValues(engine, y, &appTypeY, (void **)&linalg_array_y) ||
            appType != TYPE_ARRAY)
        {
            return AspRunResult_UnexpectedType;
        }

        if (linalg_array->row_count <= 0 ||
            linalg_array->row_count != linalg_array_y->row_count ||
            linalg_array->column_count != linalg_array_y->column_count)
        { //This is an invalid matrix, or they can't be broadcast together
            return AspRunResult_Application;
        }

        /* Create a new array of the same dimensions. */
        int rows = linalg_array->row_count;
        int columns = linalg_array->column_count;
        if (columns <= 0)
        {
            /* 1D array, use 1 column.*/
            columns = 1;
        }

        asp_array_t *array_copy = NULL;
        if (!asp_array_subtract(linalg_array, linalg_array_y, &array_copy))
        {
            if (array_copy != NULL)
            {
                myfree(array_copy);
            }
            return AspRunResult_Application;
        }

        *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
        if (*return_value == NULL)
        {
            myfree(array_copy);
            return AspRunResult_OutOfDataMemory;
        }
    }
    else if (AspIsAppPointerObject(x) && (AspIsTuple(y) || AspIsNumeric(y)))
    {
        /* Apply constant y to every element in x. */
        complex_t y_value = {0.0f, 0.0f};
        AspRunResult parse_inputs = get_complex_from_input(engine, y, &y_value);
        if (parse_inputs != AspRunResult_OK)
        {
            return parse_inputs;
        }

        int16_t appType = 0;
        asp_array_t *linalg_array = NULL;
        if (!AspAppPointerObjectValues(engine, x, &appType, (void **)&linalg_array) ||
            appType != TYPE_ARRAY)
        {
            return AspRunResult_UnexpectedType;
        }

        if (linalg_array->row_count <= 0)
        { //This is an invalid matrix
            return AspRunResult_Application;
        }

        /* Create a new array of the same dimensions. */
        int rows = linalg_array->row_count;
        int columns = linalg_array->column_count;
        if (columns <= 0)
        {
            /* 1D array, use 1 column.*/
            columns = 1;
        }

        asp_array_t *array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + rows*columns*sizeof(complex_t));
        if (array_copy == NULL)
        {
            return AspRunResult_Application;
        }
        array_copy->row_count = linalg_array->row_count;
        array_copy->column_count = linalg_array->column_count;
        for (int row = 0; row < rows; row++)
        {
            for (int column = 0; column < columns; column++)
            {
                array_copy->data[(row*columns) + column] = complex_subtract(linalg_array->data[(row*columns) + column], y_value);
            }
        }

        *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
        if (*return_value == NULL)
        {
            myfree(array_copy);
            return AspRunResult_OutOfDataMemory;
        }
    }
    else if ((AspIsTuple(x) || AspIsNumeric(x)) && AspIsAppPointerObject(y))
    {
        /* Apply constant x to every element in y. */
        complex_t x_value = {0.0f, 0.0f};
        AspRunResult parse_inputs = get_complex_from_input(engine, x, &x_value);
        if (parse_inputs != AspRunResult_OK)
        {
            return parse_inputs;
        }

        int16_t appType = 0;
        asp_array_t *linalg_array = NULL;
        if (!AspAppPointerObjectValues(engine, y, &appType, (void **)&linalg_array) ||
            appType != TYPE_ARRAY)
        {
            return AspRunResult_UnexpectedType;
        }

        if (linalg_array->row_count <= 0)
        { //This is an invalid matrix
            return AspRunResult_Application;
        }

        /* Create a new array of the same dimensions. */
        int rows = linalg_array->row_count;
        int columns = linalg_array->column_count;
        if (columns <= 0)
        {
            /* 1D array, use 1 column.*/
            columns = 1;
        }

        asp_array_t *array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + rows*columns*sizeof(complex_t));
        if (array_copy == NULL)
        {
            return AspRunResult_Application;
        }
        array_copy->row_count = linalg_array->row_count;
        array_copy->column_count = linalg_array->column_count;
        for (int row = 0; row < rows; row++)
        {
            for (int column = 0; column < columns; column++)
            {
                array_copy->data[(row*columns) + column] = complex_subtract(x_value,linalg_array->data[(row*columns) + column]);
            }
        }

        *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
        if (*return_value == NULL)
        {
            myfree(array_copy);
            return AspRunResult_OutOfDataMemory;
        }
    }
    else if ((AspIsTuple(x) || AspIsNumeric(x)) && (AspIsTuple(y) || AspIsNumeric(y)))
    {
        /* These are both single values, compute and return a single value. */
        complex_t x_value = {0.0f, 0.0f};
        complex_t y_value = {0.0f, 0.0f};
        AspRunResult parse_inputs = get_complex_from_input(engine, x, &x_value);
        if (parse_inputs != AspRunResult_OK)
        {
            return parse_inputs;
        }
        parse_inputs = get_complex_from_input(engine, y, &y_value);
        if (parse_inputs != AspRunResult_OK)
        {
            return parse_inputs;
        }
        complex_t result = complex_subtract(x_value, y_value);
        AspRunResult set_return_value = complex_to_data_entry(engine, result, return_value);
        if (set_return_value != AspRunResult_OK)
        {
            return set_return_value;
        }
    }
    else
    {
        return AspRunResult_UnexpectedType;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_matmul
    (AspEngine *engine,
     AspDataEntry *array_1,
     AspDataEntry *array_2,
     AspDataEntry **return_value)
{
    /* Check that inputs are arrays. */
    if (!AspIsAppPointerObject(array_1) || !AspIsAppPointerObject(array_2))
    {
        return AspRunResult_UnexpectedType;
    }

    int16_t appType_array1 = 0;
    int16_t appType_array2 = 0;
    asp_array_t *linalg_array_1 = NULL;
    asp_array_t *linalg_array_2 = NULL;
    if (!AspAppPointerObjectValues(engine, array_1, &appType_array1, (void **)&linalg_array_1) ||
        !AspAppPointerObjectValues(engine, array_2, &appType_array2, (void **)&linalg_array_2) ||
        appType_array1 != TYPE_ARRAY || appType_array2 != TYPE_ARRAY)
    {
        return AspRunResult_UnexpectedType;
    }

    asp_array_t *array_prod = NULL;

    if (!asp_array_multiply(linalg_array_1, linalg_array_2, &array_prod))
    {
        if (array_prod != NULL)
        {
            myfree(array_prod);
        }
        return AspRunResult_Application;
    }

    *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_prod, linalg_destructor);
    if (*return_value == NULL)
    {
        myfree(array_prod);
        return AspRunResult_OutOfDataMemory;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_norm
    (AspEngine *engine,
     AspDataEntry *array,
     AspDataEntry **return_value)
{
    if (!AspIsAppPointerObject(array))
    {
        return AspRunResult_UnexpectedType;
    }

    int16_t appType = 0;
    asp_array_t *linalg_array = NULL;
    if (!AspAppPointerObjectValues(engine, array, &appType, (void **)&linalg_array) ||
        appType != TYPE_ARRAY)
    {
        return AspRunResult_UnexpectedType;
    }

    /* Compute the norm*/
    double normal = asp_array_norm(linalg_array);

    *return_value = AspNewFloat(engine, normal);
    if (*return_value == NULL)
    {
        return AspRunResult_OutOfDataMemory;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_trace
    (AspEngine *engine,
     AspDataEntry *array,
     AspDataEntry **return_value)
{
    if (!AspIsAppPointerObject(array))
    {
        return AspRunResult_UnexpectedType;
    }

    int16_t appType = 0;
    asp_array_t *linalg_array = NULL;
    if (!AspAppPointerObjectValues(engine, array, &appType, (void **)&linalg_array) ||
        appType != TYPE_ARRAY)
    {
        return AspRunResult_UnexpectedType;
    }

    /* Compute the trace */
    complex_t trace = asp_array_trace(linalg_array);

    return complex_to_data_entry(engine, trace, return_value);
}

ASP_LIB_API AspRunResult AspLib_transpose
    (AspEngine *engine,
     AspDataEntry *array,
     AspDataEntry *conjugate,
     AspDataEntry **return_value)
{
    /* Check that inputs are arrays. */
    if (!AspIsAppPointerObject(array))
    {
        return AspRunResult_UnexpectedType;
    }

    int16_t appType = 0;
    asp_array_t *linalg_array = NULL;
    asp_array_t *transpose_array = NULL;
    bool should_conjugate = false;
    if (!AspAppPointerObjectValues(engine, array, &appType, (void **)&linalg_array) ||
        appType != TYPE_ARRAY)
    {
        return AspRunResult_UnexpectedType;
    }

    /* As an optional argument, allow conjugating the transpose. */
    if (AspIsBoolean(conjugate))
    {
        should_conjugate = AspIsTrue(engine, conjugate);
    }

    if (!asp_array_transpose(linalg_array, should_conjugate, &transpose_array))
    {
        if (transpose_array != NULL)
        {
            myfree(transpose_array);
        }
        return AspRunResult_Application;
    }

    *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, transpose_array, linalg_destructor);
    if (*return_value == NULL)
    {
        myfree(transpose_array);
        return AspRunResult_OutOfDataMemory;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_row_echelon_form
    (AspEngine *engine,
     AspDataEntry *array,
     AspDataEntry **return_value)
{
    /* Check that inputs are arrays. */
    if (!AspIsAppPointerObject(array))
    {
        return AspRunResult_UnexpectedType;
    }

    int16_t appType = 0;
    asp_array_t *linalg_array = NULL;
    asp_array_t *row_echelon_array = NULL;
    if (!AspAppPointerObjectValues(engine, array, &appType, (void **)&linalg_array) ||
        appType != TYPE_ARRAY)
    {
        return AspRunResult_UnexpectedType;
    }

    complex_t determinant = {1.0f, 0.0f};

    if (!asp_array_to_row_echelon(linalg_array, &row_echelon_array, &determinant))
    {
        if (row_echelon_array != NULL)
        {
            myfree(row_echelon_array);
        }
        return AspRunResult_Application;
    }

    AspDataEntry *row_echelon_entry = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, row_echelon_array, linalg_destructor);
    if (row_echelon_entry == NULL)
    {
        myfree(row_echelon_array);
        return AspRunResult_OutOfDataMemory;
    }

    *return_value = AspNewTuple(engine);
    AspDataEntry *determinant_entry = NULL;
    AspRunResult determinant_result = complex_to_data_entry(engine, determinant, &determinant_entry);
    if (determinant_result != AspRunResult_OK)
    {
        return determinant_result;
    }


    if (*return_value == NULL || determinant_entry == NULL || row_echelon_entry == NULL ||
        !AspTupleAppend(engine, *return_value, row_echelon_entry, true) ||
        !AspTupleAppend(engine, *return_value, determinant_entry, true))
    {
        return AspRunResult_OutOfDataMemory;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_solve_linear
    (AspEngine *engine,
     AspDataEntry *matrix_A,
     AspDataEntry *vector_b,
     AspDataEntry **return_value)
{
    /* Check that inputs are arrays. */
    if (!AspIsAppPointerObject(matrix_A) || !AspIsAppPointerObject(vector_b))
    {
        return AspRunResult_UnexpectedType;
    }

    int16_t appType_matrix_A = 0;
    int16_t appType_vector_b = 0;
    asp_array_t *linalg_matrix_A = NULL;
    asp_array_t *linalg_vector_b = NULL;
    asp_array_t *vector_x = NULL;
    if (!AspAppPointerObjectValues(engine, matrix_A, &appType_matrix_A, (void **)&linalg_matrix_A) ||
        !AspAppPointerObjectValues(engine, vector_b, &appType_vector_b, (void **)&linalg_vector_b) ||
        appType_matrix_A != TYPE_ARRAY ||
        appType_vector_b != TYPE_ARRAY)
    {
        return AspRunResult_UnexpectedType;
    }


    if (!asp_solve_linear(linalg_matrix_A, linalg_vector_b, &vector_x))
    {
        if (vector_x != NULL)
        {
            myfree(vector_x);
        }
        return AspRunResult_Application;
    }

    *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, vector_x, linalg_destructor);
    if (*return_value == NULL)
    {
        myfree(vector_x);
        return AspRunResult_OutOfDataMemory;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_solve_lstsq
    (AspEngine *engine,
     AspDataEntry *matrix_A,
     AspDataEntry *vector_b,
     AspDataEntry **return_value)
{
    /* Check that inputs are arrays. */
    if (!AspIsAppPointerObject(matrix_A) || !AspIsAppPointerObject(vector_b))
    {
        return AspRunResult_UnexpectedType;
    }

    int16_t appType_matrix_A = 0;
    int16_t appType_vector_b = 0;
    asp_array_t *linalg_matrix_A = NULL;
    asp_array_t *linalg_vector_b = NULL;
    asp_array_t *vector_x = NULL;
    if (!AspAppPointerObjectValues(engine, matrix_A, &appType_matrix_A, (void **)&linalg_matrix_A) ||
        !AspAppPointerObjectValues(engine, vector_b, &appType_vector_b, (void **)&linalg_vector_b) ||
        appType_matrix_A != TYPE_ARRAY ||
        appType_vector_b != TYPE_ARRAY)
    {
        return AspRunResult_UnexpectedType;
    }


    if (!asp_solve_lstsq(linalg_matrix_A, linalg_vector_b, &vector_x))
    {
        if (vector_x != NULL)
        {
            myfree(vector_x);
        }
        return AspRunResult_Application;
    }

    *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, vector_x, linalg_destructor);
    if (*return_value == NULL)
    {
        myfree(vector_x);
        return AspRunResult_OutOfDataMemory;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_dot
    (AspEngine *engine,
     AspDataEntry *vector_a,
     AspDataEntry *vector_b,
     AspDataEntry *conjugate_bool,
     AspDataEntry **return_value)
{
    /* Check that inputs are arrays. */
    if (!AspIsAppPointerObject(vector_a) || !AspIsAppPointerObject(vector_b))
    {
        return AspRunResult_UnexpectedType;
    }

    bool should_conjugate = false;
    int16_t appType_vector_a = 0;
    int16_t appType_vector_b = 0;
    asp_array_t *linalg_vector_a = NULL;
    asp_array_t *linalg_vector_b = NULL;
    if (!AspAppPointerObjectValues(engine, vector_a, &appType_vector_a, (void **)&linalg_vector_a) ||
        !AspAppPointerObjectValues(engine, vector_b, &appType_vector_b, (void **)&linalg_vector_b) ||
        appType_vector_a != TYPE_ARRAY ||
        appType_vector_b != TYPE_ARRAY)
    {
        return AspRunResult_UnexpectedType;
    }

    //Optional argument to specify whether or not to conjugate the reslut
    if (AspIsBoolean(conjugate_bool))
    {
        should_conjugate = AspIsTrue(engine, conjugate_bool);
    }

    complex_t dot_product = {0.0f, 0.0f};
    if (!asp_array_dot(linalg_vector_a, linalg_vector_b, should_conjugate, &dot_product))
    {
        return AspRunResult_Application;
    }

    AspRunResult output_result = complex_to_data_entry(engine, dot_product, return_value);

    if (output_result != AspRunResult_OK)
    {
        return output_result;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_cross
    (AspEngine *engine,
     AspDataEntry *vector_a,
     AspDataEntry *vector_b,
     AspDataEntry **return_value)
{
    /* Check that inputs are arrays. */
    if (!AspIsAppPointerObject(vector_a) || !AspIsAppPointerObject(vector_b))
    {
        return AspRunResult_UnexpectedType;
    }

    int16_t appType_vector_a = 0;
    int16_t appType_vector_b = 0;
    asp_array_t *linalg_vector_a = NULL;
    asp_array_t *linalg_vector_b = NULL;
    asp_array_t *vector_x = NULL;
    if (!AspAppPointerObjectValues(engine, vector_a, &appType_vector_a, (void **)&linalg_vector_a) ||
        !AspAppPointerObjectValues(engine, vector_b, &appType_vector_b, (void **)&linalg_vector_b) ||
        appType_vector_a != TYPE_ARRAY ||
        appType_vector_b != TYPE_ARRAY)
    {
        return AspRunResult_UnexpectedType;
    }


    if (!asp_array_cross(linalg_vector_a, linalg_vector_b, &vector_x))
    {
        if (vector_x != NULL)
        {
            myfree(vector_x);
        }
        return AspRunResult_Application;
    }

    *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, vector_x, linalg_destructor);
    if (*return_value == NULL)
    {
        myfree(vector_x);
        return AspRunResult_OutOfDataMemory;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_qr_factorization
    (AspEngine *engine,
     AspDataEntry *matrix_A,
     AspDataEntry **return_value)
{
    /* Check that inputs are arrays. */
    if (!AspIsAppPointerObject(matrix_A))
    {
        return AspRunResult_UnexpectedType;
    }

    int16_t appType = 0;
    asp_array_t *linalg_matrix = NULL;
    asp_array_t *matrix_Q = NULL;
    asp_array_t *matrix_R = NULL;
    if (!AspAppPointerObjectValues(engine, matrix_A, &appType, (void **)&linalg_matrix) ||
        appType != TYPE_ARRAY)
    {
        return AspRunResult_UnexpectedType;
    }

    if (!qr_factorization(linalg_matrix, &matrix_Q, &matrix_R))
    {
        if (matrix_Q != NULL)
        {
            myfree(matrix_Q);
        }
        if (matrix_R != NULL)
        {
            myfree(matrix_R);
        }
        return AspRunResult_Application;
    }

    *return_value = AspNewTuple(engine);
    AspDataEntry *Q_return = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, matrix_Q, linalg_destructor);
    AspDataEntry *R_return = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, matrix_R, linalg_destructor);

    if (*return_value == NULL || Q_return == NULL || R_return == NULL ||
        !AspTupleAppend(engine, *return_value, Q_return, true) ||
        !AspTupleAppend(engine, *return_value, R_return, true))
    {
        myfree(matrix_Q);
        myfree(matrix_R);
        return AspRunResult_OutOfDataMemory;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_inv
    (AspEngine *engine,
     AspDataEntry *matrix_A,
     AspDataEntry **return_value)
{
    /* Check that inputs are arrays. */
    if (!AspIsAppPointerObject(matrix_A))
    {
        return AspRunResult_UnexpectedType;
    }

    int16_t appType = 0;
    asp_array_t *linalg_matrix = NULL;
    asp_array_t *matrix_inv = NULL;
    if (!AspAppPointerObjectValues(engine, matrix_A, &appType, (void **)&linalg_matrix) ||
        appType != TYPE_ARRAY)
    {
        return AspRunResult_UnexpectedType;
    }

    if (!asp_array_inverse(linalg_matrix, &matrix_inv))
    {
        if (matrix_inv != NULL)
        {
            myfree(matrix_inv);
        }
        return AspRunResult_Application;
    }

    /* If the inverse does not exist, this will just return None. */
    if (matrix_inv == NULL)
    {
        return AspRunResult_OK;
    }

    *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, matrix_inv, linalg_destructor);

    if (*return_value == NULL)
    {
        myfree(matrix_inv);
        return AspRunResult_OutOfDataMemory;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_eig
    (AspEngine *engine,
     AspDataEntry *matrix_A,
     AspDataEntry **return_value)
{
    /* Check that inputs are arrays. */
    if (!AspIsAppPointerObject(matrix_A))
    {
        return AspRunResult_UnexpectedType;
    }

    int16_t appType = 0;
    asp_array_t *linalg_matrix = NULL;
    if (!AspAppPointerObjectValues(engine, matrix_A, &appType, (void **)&linalg_matrix) ||
        appType != TYPE_ARRAY)
    {
        return AspRunResult_UnexpectedType;
    }

    if (linalg_matrix->row_count <= 0)
    {
        return AspRunResult_Application;
    }

    complex_t eigen_values[linalg_matrix->row_count];
    asp_array_t *eigen_vectors = NULL;
    if (!compute_eigen_values(linalg_matrix, eigen_values, &eigen_vectors))
    {
        if (eigen_vectors != NULL)
        {
            myfree(eigen_vectors);
        }
        return AspRunResult_Application;
    }

    /* Return a tuple containing (eigen_values, eigen_vectors)*/
    *return_value = AspNewTuple(engine);
    if ((*return_value) == NULL)
    {
        if (eigen_vectors != NULL)
        {
            myfree(eigen_vectors);
        }
        return AspRunResult_OutOfDataMemory;
    }

    AspDataEntry *eig_vals_list = AspNewList(engine);
    if (eig_vals_list == NULL)
    {
        if (eigen_vectors != NULL)
        {
            myfree(eigen_vectors);
        }
        return AspRunResult_OutOfDataMemory;
    }

    AspDataEntry *eig_vecs = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, eigen_vectors, linalg_destructor);
    if (eig_vecs == NULL)
    {
        myfree(eigen_vectors);
        return AspRunResult_OutOfDataMemory;
    }

    for (int i = 0; i < linalg_matrix->row_count; i++)
    {
        AspDataEntry *eig_val = NULL;
        AspRunResult eig_to_data_result = complex_to_data_entry(engine, eigen_values[i], &eig_val);
        if (eig_to_data_result != AspRunResult_OK)
        {
            return eig_to_data_result;
        }

        if (!AspListAppend(engine, eig_vals_list, eig_val, true))
        {
            return AspRunResult_OutOfDataMemory;
        }
    }

    if (!AspTupleAppend(engine, *return_value, eig_vals_list, true) ||
        !AspTupleAppend(engine, *return_value, eig_vecs, true))
    {
        return AspRunResult_OutOfDataMemory;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_svd
    (AspEngine *engine,
     AspDataEntry *matrix_A,
     AspDataEntry **return_value)
{
    /* Check that inputs are arrays. */
    if (!AspIsAppPointerObject(matrix_A))
    {
        return AspRunResult_UnexpectedType;
    }

    int16_t appType = 0;
    asp_array_t *linalg_matrix = NULL;
    if (!AspAppPointerObjectValues(engine, matrix_A, &appType, (void **)&linalg_matrix) ||
        appType != TYPE_ARRAY)
    {
        return AspRunResult_UnexpectedType;
    }

    if (linalg_matrix->row_count <= 0)
    {
        return AspRunResult_Application;
    }

    asp_array_t *matrix_U = NULL;
    asp_array_t *matrix_S = NULL;
    asp_array_t *matrix_V = NULL;
    if (!singular_value_decomposition(linalg_matrix, &matrix_U, &matrix_S, &matrix_V))
    {
        if (matrix_U != NULL)
        {
            myfree(matrix_U);
        }
        if (matrix_S != NULL)
        {
            myfree(matrix_S);
        }
        if (matrix_V != NULL)
        {
            myfree(matrix_V);
        }
        return AspRunResult_Application;
    }

    /* Return a tuple containing (eigen_values, eigen_vectors)*/
    *return_value = AspNewTuple(engine);
    if ((*return_value) == NULL)
    {
        myfree(matrix_U);
        myfree(matrix_S);
        myfree(matrix_V);
        return AspRunResult_OutOfDataMemory;
    }

    AspDataEntry *U_entry = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, matrix_U, linalg_destructor);
    if (U_entry == NULL)
    {
        myfree(matrix_U);
        myfree(matrix_S);
        myfree(matrix_V);
        return AspRunResult_OutOfDataMemory;
    }

    AspDataEntry *S_entry = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, matrix_S, linalg_destructor);
    if (S_entry == NULL)
    {
        myfree(matrix_S);
        myfree(matrix_V);
        return AspRunResult_OutOfDataMemory;
    }

    AspDataEntry *V_entry = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, matrix_V, linalg_destructor);
    if (V_entry == NULL)
    {
        myfree(matrix_V);
        return AspRunResult_OutOfDataMemory;
    }

    if (!AspTupleAppend(engine, *return_value, U_entry, true) ||
        !AspTupleAppend(engine, *return_value, S_entry, true) ||
        !AspTupleAppend(engine, *return_value, V_entry, true))
    {
        return AspRunResult_OutOfDataMemory;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_sqrt
    (AspEngine *engine,
     AspDataEntry *value,
     AspDataEntry **return_value)
{
    /* The value can be either a numeric value, or an array.
       If it is an array, compute the sqrt of each element.
    */
    if (AspIsAppPointerObject(value))
    {
        /* If this is a valid array, create a new array of the same dimensions and populate it with the square roots of each corresponding value. */
        int16_t appType = 0;
        asp_array_t *linalg_array = NULL;
        if (!AspAppPointerObjectValues(engine, value, &appType, (void **)&linalg_array) ||
            appType != TYPE_ARRAY)
        {
            return AspRunResult_UnexpectedType;
        }

        if (linalg_array->row_count <= 0)
        { //This is an invalid matrix
            return AspRunResult_Application;
        }

            /* Create a new array of the same dimensions. */
        int rows = linalg_array->row_count;
        int columns = linalg_array->column_count;
        if (columns <= 0)
        {
            /* 1D array, use 1 column.*/
            columns = 1;
        }

        asp_array_t *array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + rows*columns*sizeof(complex_t));
        if (array_copy == NULL)
        {
            return AspRunResult_Application;
        }
        array_copy->row_count = linalg_array->row_count;
        array_copy->column_count = linalg_array->column_count;
        for (int row = 0; row < rows; row++)
        {
            for (int column = 0; column < columns; column++)
            {
                array_copy->data[(row*columns) + column] = complex_sqrt(linalg_array->data[(row*columns) + column]);
            }
        }

        *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
        if (*return_value == NULL)
        {
            myfree(array_copy);
            return AspRunResult_OutOfDataMemory;
        }
    }
    else if (AspIsTuple(value) || AspIsNumeric(value))
    {
        /* If this is a valid single number or complex pair, process it and return the result as a single value. */
        complex_t argument = {0.0f, 0.0f};
        complex_t result = {0.0f, 0.0f};
        AspRunResult parse_argument = get_complex_from_input(engine, value, &argument);
        if (parse_argument != AspRunResult_OK)
        {
            return parse_argument;
        }
        result = complex_sqrt(argument);
        AspRunResult set_return_value = complex_to_data_entry(engine, result, return_value);
        if (set_return_value != AspRunResult_OK)
        {
            return set_return_value;
        }
    }
    else
    {
        return AspRunResult_UnexpectedType;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_sin
    (AspEngine *engine,
     AspDataEntry *value,
     AspDataEntry **return_value)
{
    /* The value can be either a numeric value, or an array.
       If it is an array, compute each element.
    */
    if (AspIsAppPointerObject(value))
    {
        /* If this is a valid array, create a new array of the same dimensions and populate it with the square roots of each corresponding value. */
        int16_t appType = 0;
        asp_array_t *linalg_array = NULL;
        if (!AspAppPointerObjectValues(engine, value, &appType, (void **)&linalg_array) ||
            appType != TYPE_ARRAY)
        {
            return AspRunResult_UnexpectedType;
        }

        if (linalg_array->row_count <= 0)
        { //This is an invalid matrix
            return AspRunResult_Application;
        }

            /* Create a new array of the same dimensions. */
        int rows = linalg_array->row_count;
        int columns = linalg_array->column_count;
        if (columns <= 0)
        {
            /* 1D array, use 1 column.*/
            columns = 1;
        }

        asp_array_t *array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + rows*columns*sizeof(complex_t));
        if (array_copy == NULL)
        {
            return AspRunResult_Application;
        }
        array_copy->row_count = linalg_array->row_count;
        array_copy->column_count = linalg_array->column_count;
        for (int row = 0; row < rows; row++)
        {
            for (int column = 0; column < columns; column++)
            {
                array_copy->data[(row*columns) + column] = complex_sin(linalg_array->data[(row*columns) + column]);
            }
        }

        *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
        if (*return_value == NULL)
        {
            myfree(array_copy);
            return AspRunResult_OutOfDataMemory;
        }
    }
    else if (AspIsTuple(value) || AspIsNumeric(value))
    {
        /* If this is a valid single number or complex pair, process it and return the result as a single value. */
        complex_t argument = {0.0f, 0.0f};
        complex_t result = {0.0f, 0.0f};
        AspRunResult parse_argument = get_complex_from_input(engine, value, &argument);
        if (parse_argument != AspRunResult_OK)
        {
            return parse_argument;
        }
        result = complex_sin(argument);
        AspRunResult set_return_value = complex_to_data_entry(engine, result, return_value);
        if (set_return_value != AspRunResult_OK)
        {
            return set_return_value;
        }
    }
    else
    {
        return AspRunResult_UnexpectedType;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_cos
    (AspEngine *engine,
     AspDataEntry *value,
     AspDataEntry **return_value)
{
    /* The value can be either a numeric value, or an array.
       If it is an array, compute each element.
    */
    if (AspIsAppPointerObject(value))
    {
        /* If this is a valid array, create a new array of the same dimensions and populate it with the square roots of each corresponding value. */
        int16_t appType = 0;
        asp_array_t *linalg_array = NULL;
        if (!AspAppPointerObjectValues(engine, value, &appType, (void **)&linalg_array) ||
            appType != TYPE_ARRAY)
        {
            return AspRunResult_UnexpectedType;
        }

        if (linalg_array->row_count <= 0)
        { //This is an invalid matrix
            return AspRunResult_Application;
        }

            /* Create a new array of the same dimensions. */
        int rows = linalg_array->row_count;
        int columns = linalg_array->column_count;
        if (columns <= 0)
        {
            /* 1D array, use 1 column.*/
            columns = 1;
        }

        asp_array_t *array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + rows*columns*sizeof(complex_t));
        if (array_copy == NULL)
        {
            return AspRunResult_Application;
        }
        array_copy->row_count = linalg_array->row_count;
        array_copy->column_count = linalg_array->column_count;
        for (int row = 0; row < rows; row++)
        {
            for (int column = 0; column < columns; column++)
            {
                array_copy->data[(row*columns) + column] = complex_cos(linalg_array->data[(row*columns) + column]);
            }
        }

        *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
        if (*return_value == NULL)
        {
            myfree(array_copy);
            return AspRunResult_OutOfDataMemory;
        }
    }
    else if (AspIsTuple(value) || AspIsNumeric(value))
    {
        /* If this is a valid single number or complex pair, process it and return the result as a single value. */
        complex_t argument = {0.0f, 0.0f};
        complex_t result = {0.0f, 0.0f};
        AspRunResult parse_argument = get_complex_from_input(engine, value, &argument);
        if (parse_argument != AspRunResult_OK)
        {
            return parse_argument;
        }
        result = complex_cos(argument);
        AspRunResult set_return_value = complex_to_data_entry(engine, result, return_value);
        if (set_return_value != AspRunResult_OK)
        {
            return set_return_value;
        }
    }
    else
    {
        return AspRunResult_UnexpectedType;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_tan
    (AspEngine *engine,
     AspDataEntry *value,
     AspDataEntry **return_value)
{
    /* The value can be either a numeric value, or an array.
       If it is an array, compute each element.
    */
    if (AspIsAppPointerObject(value))
    {
        /* If this is a valid array, create a new array of the same dimensions and populate it with the square roots of each corresponding value. */
        int16_t appType = 0;
        asp_array_t *linalg_array = NULL;
        if (!AspAppPointerObjectValues(engine, value, &appType, (void **)&linalg_array) ||
            appType != TYPE_ARRAY)
        {
            return AspRunResult_UnexpectedType;
        }

        if (linalg_array->row_count <= 0)
        { //This is an invalid matrix
            return AspRunResult_Application;
        }

            /* Create a new array of the same dimensions. */
        int rows = linalg_array->row_count;
        int columns = linalg_array->column_count;
        if (columns <= 0)
        {
            /* 1D array, use 1 column.*/
            columns = 1;
        }

        asp_array_t *array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + rows*columns*sizeof(complex_t));
        if (array_copy == NULL)
        {
            return AspRunResult_Application;
        }
        array_copy->row_count = linalg_array->row_count;
        array_copy->column_count = linalg_array->column_count;
        for (int row = 0; row < rows; row++)
        {
            for (int column = 0; column < columns; column++)
            {
                array_copy->data[(row*columns) + column] = complex_tan(linalg_array->data[(row*columns) + column]);
            }
        }

        *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
        if (*return_value == NULL)
        {
            myfree(array_copy);
            return AspRunResult_OutOfDataMemory;
        }
    }
    else if (AspIsTuple(value) || AspIsNumeric(value))
    {
        /* If this is a valid single number or complex pair, process it and return the result as a single value. */
        complex_t argument = {0.0f, 0.0f};
        complex_t result = {0.0f, 0.0f};
        AspRunResult parse_argument = get_complex_from_input(engine, value, &argument);
        if (parse_argument != AspRunResult_OK)
        {
            return parse_argument;
        }
        result = complex_tan(argument);
        AspRunResult set_return_value = complex_to_data_entry(engine, result, return_value);
        if (set_return_value != AspRunResult_OK)
        {
            return set_return_value;
        }
    }
    else
    {
        return AspRunResult_UnexpectedType;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_asin
    (AspEngine *engine,
     AspDataEntry *value,
     AspDataEntry **return_value)
{
    /* The value can be either a numeric value, or an array.
       If it is an array, compute each element.
    */
    if (AspIsAppPointerObject(value))
    {
        /* If this is a valid array, create a new array of the same dimensions and populate it with the square roots of each corresponding value. */
        int16_t appType = 0;
        asp_array_t *linalg_array = NULL;
        if (!AspAppPointerObjectValues(engine, value, &appType, (void **)&linalg_array) ||
            appType != TYPE_ARRAY)
        {
            return AspRunResult_UnexpectedType;
        }

        if (linalg_array->row_count <= 0)
        { //This is an invalid matrix
            return AspRunResult_Application;
        }

            /* Create a new array of the same dimensions. */
        int rows = linalg_array->row_count;
        int columns = linalg_array->column_count;
        if (columns <= 0)
        {
            /* 1D array, use 1 column.*/
            columns = 1;
        }

        asp_array_t *array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + rows*columns*sizeof(complex_t));
        if (array_copy == NULL)
        {
            return AspRunResult_Application;
        }
        array_copy->row_count = linalg_array->row_count;
        array_copy->column_count = linalg_array->column_count;
        for (int row = 0; row < rows; row++)
        {
            for (int column = 0; column < columns; column++)
            {
                array_copy->data[(row*columns) + column] = complex_asin(linalg_array->data[(row*columns) + column]);
            }
        }

        *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
        if (*return_value == NULL)
        {
            myfree(array_copy);
            return AspRunResult_OutOfDataMemory;
        }
    }
    else if (AspIsTuple(value) || AspIsNumeric(value))
    {
        /* If this is a valid single number or complex pair, process it and return the result as a single value. */
        complex_t argument = {0.0f, 0.0f};
        complex_t result = {0.0f, 0.0f};
        AspRunResult parse_argument = get_complex_from_input(engine, value, &argument);
        if (parse_argument != AspRunResult_OK)
        {
            return parse_argument;
        }
        result = complex_asin(argument);
        AspRunResult set_return_value = complex_to_data_entry(engine, result, return_value);
        if (set_return_value != AspRunResult_OK)
        {
            return set_return_value;
        }
    }
    else
    {
        return AspRunResult_UnexpectedType;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_acos
    (AspEngine *engine,
     AspDataEntry *value,
     AspDataEntry **return_value)
{
    /* The value can be either a numeric value, or an array.
       If it is an array, compute each element.
    */
    if (AspIsAppPointerObject(value))
    {
        /* If this is a valid array, create a new array of the same dimensions and populate it with the square roots of each corresponding value. */
        int16_t appType = 0;
        asp_array_t *linalg_array = NULL;
        if (!AspAppPointerObjectValues(engine, value, &appType, (void **)&linalg_array) ||
            appType != TYPE_ARRAY)
        {
            return AspRunResult_UnexpectedType;
        }

        if (linalg_array->row_count <= 0)
        { //This is an invalid matrix
            return AspRunResult_Application;
        }

            /* Create a new array of the same dimensions. */
        int rows = linalg_array->row_count;
        int columns = linalg_array->column_count;
        if (columns <= 0)
        {
            /* 1D array, use 1 column.*/
            columns = 1;
        }

        asp_array_t *array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + rows*columns*sizeof(complex_t));
        if (array_copy == NULL)
        {
            return AspRunResult_Application;
        }
        array_copy->row_count = linalg_array->row_count;
        array_copy->column_count = linalg_array->column_count;
        for (int row = 0; row < rows; row++)
        {
            for (int column = 0; column < columns; column++)
            {
                array_copy->data[(row*columns) + column] = complex_acos(linalg_array->data[(row*columns) + column]);
            }
        }

        *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
        if (*return_value == NULL)
        {
            myfree(array_copy);
            return AspRunResult_OutOfDataMemory;
        }
    }
    else if (AspIsTuple(value) || AspIsNumeric(value))
    {
        /* If this is a valid single number or complex pair, process it and return the result as a single value. */
        complex_t argument = {0.0f, 0.0f};
        complex_t result = {0.0f, 0.0f};
        AspRunResult parse_argument = get_complex_from_input(engine, value, &argument);
        if (parse_argument != AspRunResult_OK)
        {
            return parse_argument;
        }
        result = complex_acos(argument);
        AspRunResult set_return_value = complex_to_data_entry(engine, result, return_value);
        if (set_return_value != AspRunResult_OK)
        {
            return set_return_value;
        }
    }
    else
    {
        return AspRunResult_UnexpectedType;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_atan
    (AspEngine *engine,
     AspDataEntry *value,
     AspDataEntry **return_value)
{
    /* The value can be either a numeric value, or an array.
       If it is an array, compute each element.
    */
    if (AspIsAppPointerObject(value))
    {
        /* If this is a valid array, create a new array of the same dimensions and populate it with the square roots of each corresponding value. */
        int16_t appType = 0;
        asp_array_t *linalg_array = NULL;
        if (!AspAppPointerObjectValues(engine, value, &appType, (void **)&linalg_array) ||
            appType != TYPE_ARRAY)
        {
            return AspRunResult_UnexpectedType;
        }

        if (linalg_array->row_count <= 0)
        { //This is an invalid matrix
            return AspRunResult_Application;
        }

            /* Create a new array of the same dimensions. */
        int rows = linalg_array->row_count;
        int columns = linalg_array->column_count;
        if (columns <= 0)
        {
            /* 1D array, use 1 column.*/
            columns = 1;
        }

        asp_array_t *array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + rows*columns*sizeof(complex_t));
        if (array_copy == NULL)
        {
            return AspRunResult_Application;
        }
        array_copy->row_count = linalg_array->row_count;
        array_copy->column_count = linalg_array->column_count;
        for (int row = 0; row < rows; row++)
        {
            for (int column = 0; column < columns; column++)
            {
                array_copy->data[(row*columns) + column] = complex_atan(linalg_array->data[(row*columns) + column]);
            }
        }

        *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
        if (*return_value == NULL)
        {
            myfree(array_copy);
            return AspRunResult_OutOfDataMemory;
        }
    }
    else if (AspIsTuple(value) || AspIsNumeric(value))
    {
        /* If this is a valid single number or complex pair, process it and return the result as a single value. */
        complex_t argument = {0.0f, 0.0f};
        complex_t result = {0.0f, 0.0f};
        AspRunResult parse_argument = get_complex_from_input(engine, value, &argument);
        if (parse_argument != AspRunResult_OK)
        {
            return parse_argument;
        }
        result = complex_atan(argument);
        AspRunResult set_return_value = complex_to_data_entry(engine, result, return_value);
        if (set_return_value != AspRunResult_OK)
        {
            return set_return_value;
        }
    }
    else
    {
        return AspRunResult_UnexpectedType;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_sinh
    (AspEngine *engine,
     AspDataEntry *value,
     AspDataEntry **return_value)
{
    /* The value can be either a numeric value, or an array.
       If it is an array, compute each element.
    */
    if (AspIsAppPointerObject(value))
    {
        /* If this is a valid array, create a new array of the same dimensions and populate it with the square roots of each corresponding value. */
        int16_t appType = 0;
        asp_array_t *linalg_array = NULL;
        if (!AspAppPointerObjectValues(engine, value, &appType, (void **)&linalg_array) ||
            appType != TYPE_ARRAY)
        {
            return AspRunResult_UnexpectedType;
        }

        if (linalg_array->row_count <= 0)
        { //This is an invalid matrix
            return AspRunResult_Application;
        }

            /* Create a new array of the same dimensions. */
        int rows = linalg_array->row_count;
        int columns = linalg_array->column_count;
        if (columns <= 0)
        {
            /* 1D array, use 1 column.*/
            columns = 1;
        }

        asp_array_t *array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + rows*columns*sizeof(complex_t));
        if (array_copy == NULL)
        {
            return AspRunResult_Application;
        }
        array_copy->row_count = linalg_array->row_count;
        array_copy->column_count = linalg_array->column_count;
        for (int row = 0; row < rows; row++)
        {
            for (int column = 0; column < columns; column++)
            {
                array_copy->data[(row*columns) + column] = complex_sinh(linalg_array->data[(row*columns) + column]);
            }
        }

        *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
        if (*return_value == NULL)
        {
            myfree(array_copy);
            return AspRunResult_OutOfDataMemory;
        }
    }
    else if (AspIsTuple(value) || AspIsNumeric(value))
    {
        /* If this is a valid single number or complex pair, process it and return the result as a single value. */
        complex_t argument = {0.0f, 0.0f};
        complex_t result = {0.0f, 0.0f};
        AspRunResult parse_argument = get_complex_from_input(engine, value, &argument);
        if (parse_argument != AspRunResult_OK)
        {
            return parse_argument;
        }
        result = complex_sinh(argument);
        AspRunResult set_return_value = complex_to_data_entry(engine, result, return_value);
        if (set_return_value != AspRunResult_OK)
        {
            return set_return_value;
        }
    }
    else
    {
        return AspRunResult_UnexpectedType;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_cosh
    (AspEngine *engine,
     AspDataEntry *value,
     AspDataEntry **return_value)
{
    /* The value can be either a numeric value, or an array.
       If it is an array, compute each element.
    */
    if (AspIsAppPointerObject(value))
    {
        /* If this is a valid array, create a new array of the same dimensions and populate it with the square roots of each corresponding value. */
        int16_t appType = 0;
        asp_array_t *linalg_array = NULL;
        if (!AspAppPointerObjectValues(engine, value, &appType, (void **)&linalg_array) ||
            appType != TYPE_ARRAY)
        {
            return AspRunResult_UnexpectedType;
        }

        if (linalg_array->row_count <= 0)
        { //This is an invalid matrix
            return AspRunResult_Application;
        }

            /* Create a new array of the same dimensions. */
        int rows = linalg_array->row_count;
        int columns = linalg_array->column_count;
        if (columns <= 0)
        {
            /* 1D array, use 1 column.*/
            columns = 1;
        }

        asp_array_t *array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + rows*columns*sizeof(complex_t));
        if (array_copy == NULL)
        {
            return AspRunResult_Application;
        }
        array_copy->row_count = linalg_array->row_count;
        array_copy->column_count = linalg_array->column_count;
        for (int row = 0; row < rows; row++)
        {
            for (int column = 0; column < columns; column++)
            {
                array_copy->data[(row*columns) + column] = complex_cosh(linalg_array->data[(row*columns) + column]);
            }
        }

        *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
        if (*return_value == NULL)
        {
            myfree(array_copy);
            return AspRunResult_OutOfDataMemory;
        }
    }
    else if (AspIsTuple(value) || AspIsNumeric(value))
    {
        /* If this is a valid single number or complex pair, process it and return the result as a single value. */
        complex_t argument = {0.0f, 0.0f};
        complex_t result = {0.0f, 0.0f};
        AspRunResult parse_argument = get_complex_from_input(engine, value, &argument);
        if (parse_argument != AspRunResult_OK)
        {
            return parse_argument;
        }
        result = complex_cosh(argument);
        AspRunResult set_return_value = complex_to_data_entry(engine, result, return_value);
        if (set_return_value != AspRunResult_OK)
        {
            return set_return_value;
        }
    }
    else
    {
        return AspRunResult_UnexpectedType;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_tanh
    (AspEngine *engine,
     AspDataEntry *value,
     AspDataEntry **return_value)
{
    /* The value can be either a numeric value, or an array.
       If it is an array, compute each element.
    */
    if (AspIsAppPointerObject(value))
    {
        /* If this is a valid array, create a new array of the same dimensions and populate it with the square roots of each corresponding value. */
        int16_t appType = 0;
        asp_array_t *linalg_array = NULL;
        if (!AspAppPointerObjectValues(engine, value, &appType, (void **)&linalg_array) ||
            appType != TYPE_ARRAY)
        {
            return AspRunResult_UnexpectedType;
        }

        if (linalg_array->row_count <= 0)
        { //This is an invalid matrix
            return AspRunResult_Application;
        }

            /* Create a new array of the same dimensions. */
        int rows = linalg_array->row_count;
        int columns = linalg_array->column_count;
        if (columns <= 0)
        {
            /* 1D array, use 1 column.*/
            columns = 1;
        }

        asp_array_t *array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + rows*columns*sizeof(complex_t));
        if (array_copy == NULL)
        {
            return AspRunResult_Application;
        }
        array_copy->row_count = linalg_array->row_count;
        array_copy->column_count = linalg_array->column_count;
        for (int row = 0; row < rows; row++)
        {
            for (int column = 0; column < columns; column++)
            {
                array_copy->data[(row*columns) + column] = complex_tanh(linalg_array->data[(row*columns) + column]);
            }
        }

        *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
        if (*return_value == NULL)
        {
            myfree(array_copy);
            return AspRunResult_OutOfDataMemory;
        }
    }
    else if (AspIsTuple(value) || AspIsNumeric(value))
    {
        /* If this is a valid single number or complex pair, process it and return the result as a single value. */
        complex_t argument = {0.0f, 0.0f};
        complex_t result = {0.0f, 0.0f};
        AspRunResult parse_argument = get_complex_from_input(engine, value, &argument);
        if (parse_argument != AspRunResult_OK)
        {
            return parse_argument;
        }
        result = complex_tanh(argument);
        AspRunResult set_return_value = complex_to_data_entry(engine, result, return_value);
        if (set_return_value != AspRunResult_OK)
        {
            return set_return_value;
        }
    }
    else
    {
        return AspRunResult_UnexpectedType;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_asinh
    (AspEngine *engine,
     AspDataEntry *value,
     AspDataEntry **return_value)
{
    /* The value can be either a numeric value, or an array.
       If it is an array, compute each element.
    */
    if (AspIsAppPointerObject(value))
    {
        /* If this is a valid array, create a new array of the same dimensions and populate it with the square roots of each corresponding value. */
        int16_t appType = 0;
        asp_array_t *linalg_array = NULL;
        if (!AspAppPointerObjectValues(engine, value, &appType, (void **)&linalg_array) ||
            appType != TYPE_ARRAY)
        {
            return AspRunResult_UnexpectedType;
        }

        if (linalg_array->row_count <= 0)
        { //This is an invalid matrix
            return AspRunResult_Application;
        }

            /* Create a new array of the same dimensions. */
        int rows = linalg_array->row_count;
        int columns = linalg_array->column_count;
        if (columns <= 0)
        {
            /* 1D array, use 1 column.*/
            columns = 1;
        }

        asp_array_t *array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + rows*columns*sizeof(complex_t));
        if (array_copy == NULL)
        {
            return AspRunResult_Application;
        }
        array_copy->row_count = linalg_array->row_count;
        array_copy->column_count = linalg_array->column_count;
        for (int row = 0; row < rows; row++)
        {
            for (int column = 0; column < columns; column++)
            {
                array_copy->data[(row*columns) + column] = complex_asinh(linalg_array->data[(row*columns) + column]);
            }
        }

        *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
        if (*return_value == NULL)
        {
            myfree(array_copy);
            return AspRunResult_OutOfDataMemory;
        }
    }
    else if (AspIsTuple(value) || AspIsNumeric(value))
    {
        /* If this is a valid single number or complex pair, process it and return the result as a single value. */
        complex_t argument = {0.0f, 0.0f};
        complex_t result = {0.0f, 0.0f};
        AspRunResult parse_argument = get_complex_from_input(engine, value, &argument);
        if (parse_argument != AspRunResult_OK)
        {
            return parse_argument;
        }
        result = complex_asinh(argument);
        AspRunResult set_return_value = complex_to_data_entry(engine, result, return_value);
        if (set_return_value != AspRunResult_OK)
        {
            return set_return_value;
        }
    }
    else
    {
        return AspRunResult_UnexpectedType;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_acosh
    (AspEngine *engine,
     AspDataEntry *value,
     AspDataEntry **return_value)
{
    /* The value can be either a numeric value, or an array.
       If it is an array, compute each element.
    */
    if (AspIsAppPointerObject(value))
    {
        /* If this is a valid array, create a new array of the same dimensions and populate it with the square roots of each corresponding value. */
        int16_t appType = 0;
        asp_array_t *linalg_array = NULL;
        if (!AspAppPointerObjectValues(engine, value, &appType, (void **)&linalg_array) ||
            appType != TYPE_ARRAY)
        {
            return AspRunResult_UnexpectedType;
        }

        if (linalg_array->row_count <= 0)
        { //This is an invalid matrix
            return AspRunResult_Application;
        }

            /* Create a new array of the same dimensions. */
        int rows = linalg_array->row_count;
        int columns = linalg_array->column_count;
        if (columns <= 0)
        {
            /* 1D array, use 1 column.*/
            columns = 1;
        }

        asp_array_t *array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + rows*columns*sizeof(complex_t));
        if (array_copy == NULL)
        {
            return AspRunResult_Application;
        }
        array_copy->row_count = linalg_array->row_count;
        array_copy->column_count = linalg_array->column_count;
        for (int row = 0; row < rows; row++)
        {
            for (int column = 0; column < columns; column++)
            {
                array_copy->data[(row*columns) + column] = complex_acosh(linalg_array->data[(row*columns) + column]);
            }
        }

        *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
        if (*return_value == NULL)
        {
            myfree(array_copy);
            return AspRunResult_OutOfDataMemory;
        }
    }
    else if (AspIsTuple(value) || AspIsNumeric(value))
    {
        /* If this is a valid single number or complex pair, process it and return the result as a single value. */
        complex_t argument = {0.0f, 0.0f};
        complex_t result = {0.0f, 0.0f};
        AspRunResult parse_argument = get_complex_from_input(engine, value, &argument);
        if (parse_argument != AspRunResult_OK)
        {
            return parse_argument;
        }
        result = complex_acosh(argument);
        AspRunResult set_return_value = complex_to_data_entry(engine, result, return_value);
        if (set_return_value != AspRunResult_OK)
        {
            return set_return_value;
        }
    }
    else
    {
        return AspRunResult_UnexpectedType;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_atanh
    (AspEngine *engine,
     AspDataEntry *value,
     AspDataEntry **return_value)
{
    /* The value can be either a numeric value, or an array.
       If it is an array, compute each element.
    */
    if (AspIsAppPointerObject(value))
    {
        /* If this is a valid array, create a new array of the same dimensions and populate it with the square roots of each corresponding value. */
        int16_t appType = 0;
        asp_array_t *linalg_array = NULL;
        if (!AspAppPointerObjectValues(engine, value, &appType, (void **)&linalg_array) ||
            appType != TYPE_ARRAY)
        {
            return AspRunResult_UnexpectedType;
        }

        if (linalg_array->row_count <= 0)
        { //This is an invalid matrix
            return AspRunResult_Application;
        }

            /* Create a new array of the same dimensions. */
        int rows = linalg_array->row_count;
        int columns = linalg_array->column_count;
        if (columns <= 0)
        {
            /* 1D array, use 1 column.*/
            columns = 1;
        }

        asp_array_t *array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + rows*columns*sizeof(complex_t));
        if (array_copy == NULL)
        {
            return AspRunResult_Application;
        }
        array_copy->row_count = linalg_array->row_count;
        array_copy->column_count = linalg_array->column_count;
        for (int row = 0; row < rows; row++)
        {
            for (int column = 0; column < columns; column++)
            {
                array_copy->data[(row*columns) + column] = complex_atanh(linalg_array->data[(row*columns) + column]);
            }
        }

        *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
        if (*return_value == NULL)
        {
            myfree(array_copy);
            return AspRunResult_OutOfDataMemory;
        }
    }
    else if (AspIsTuple(value) || AspIsNumeric(value))
    {
        /* If this is a valid single number or complex pair, process it and return the result as a single value. */
        complex_t argument = {0.0f, 0.0f};
        complex_t result = {0.0f, 0.0f};
        AspRunResult parse_argument = get_complex_from_input(engine, value, &argument);
        if (parse_argument != AspRunResult_OK)
        {
            return parse_argument;
        }
        result = complex_atanh(argument);
        AspRunResult set_return_value = complex_to_data_entry(engine, result, return_value);
        if (set_return_value != AspRunResult_OK)
        {
            return set_return_value;
        }
    }
    else
    {
        return AspRunResult_UnexpectedType;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_conjugate
    (AspEngine *engine,
     AspDataEntry *value,
     AspDataEntry **return_value)
{
    /* The value can be either a numeric value, or an array.
       If it is an array, compute each element.
    */
    if (AspIsAppPointerObject(value))
    {
        /* If this is a valid array, create a new array of the same dimensions and populate it with the square roots of each corresponding value. */
        int16_t appType = 0;
        asp_array_t *linalg_array = NULL;
        if (!AspAppPointerObjectValues(engine, value, &appType, (void **)&linalg_array) ||
            appType != TYPE_ARRAY)
        {
            return AspRunResult_UnexpectedType;
        }

        if (linalg_array->row_count <= 0)
        { //This is an invalid matrix
            return AspRunResult_Application;
        }

            /* Create a new array of the same dimensions. */
        int rows = linalg_array->row_count;
        int columns = linalg_array->column_count;
        if (columns <= 0)
        {
            /* 1D array, use 1 column.*/
            columns = 1;
        }

        asp_array_t *array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + rows*columns*sizeof(complex_t));
        if (array_copy == NULL)
        {
            return AspRunResult_Application;
        }
        array_copy->row_count = linalg_array->row_count;
        array_copy->column_count = linalg_array->column_count;
        for (int row = 0; row < rows; row++)
        {
            for (int column = 0; column < columns; column++)
            {
                array_copy->data[(row*columns) + column] = complex_conjugate(linalg_array->data[(row*columns) + column]);
            }
        }

        *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
        if (*return_value == NULL)
        {
            myfree(array_copy);
            return AspRunResult_OutOfDataMemory;
        }
    }
    else if (AspIsTuple(value) || AspIsNumeric(value))
    {
        /* If this is a valid single number or complex pair, process it and return the result as a single value. */
        complex_t argument = {0.0f, 0.0f};
        complex_t result = {0.0f, 0.0f};
        AspRunResult parse_argument = get_complex_from_input(engine, value, &argument);
        if (parse_argument != AspRunResult_OK)
        {
            return parse_argument;
        }
        result = complex_conjugate(argument);
        AspRunResult set_return_value = complex_to_data_entry(engine, result, return_value);
        if (set_return_value != AspRunResult_OK)
        {
            return set_return_value;
        }
    }
    else
    {
        return AspRunResult_UnexpectedType;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_complex_magnitude
    (AspEngine *engine,
     AspDataEntry *value,
     AspDataEntry **return_value)
{
    /* The value can be either a numeric value, or an array.
       If it is an array, compute each element.
    */
    if (AspIsAppPointerObject(value))
    {
        /* If this is a valid array, create a new array of the same dimensions and populate it with the square roots of each corresponding value. */
        int16_t appType = 0;
        asp_array_t *linalg_array = NULL;
        if (!AspAppPointerObjectValues(engine, value, &appType, (void **)&linalg_array) ||
            appType != TYPE_ARRAY)
        {
            return AspRunResult_UnexpectedType;
        }

        if (linalg_array->row_count <= 0)
        { //This is an invalid matrix
            return AspRunResult_Application;
        }

            /* Create a new array of the same dimensions. */
        int rows = linalg_array->row_count;
        int columns = linalg_array->column_count;
        if (columns <= 0)
        {
            /* 1D array, use 1 column.*/
            columns = 1;
        }

        asp_array_t *array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + rows*columns*sizeof(complex_t));
        if (array_copy == NULL)
        {
            return AspRunResult_Application;
        }
        array_copy->row_count = linalg_array->row_count;
        array_copy->column_count = linalg_array->column_count;
        for (int row = 0; row < rows; row++)
        {
            for (int column = 0; column < columns; column++)
            {
                array_copy->data[(row*columns) + column].real = complex_magnitude(linalg_array->data[(row*columns) + column]);
                array_copy->data[(row*columns) + column].imaginary = 0.0f;
            }
        }

        *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
        if (*return_value == NULL)
        {
            myfree(array_copy);
            return AspRunResult_OutOfDataMemory;
        }
    }
    else if (AspIsTuple(value) || AspIsNumeric(value))
    {
        /* If this is a valid single number or complex pair, process it and return the result as a single value. */
        complex_t argument = {0.0f, 0.0f};
        complex_t result = {0.0f, 0.0f};
        AspRunResult parse_argument = get_complex_from_input(engine, value, &argument);
        if (parse_argument != AspRunResult_OK)
        {
            return parse_argument;
        }
        result.real = complex_magnitude(argument);
        AspRunResult set_return_value = complex_to_data_entry(engine, result, return_value);
        if (set_return_value != AspRunResult_OK)
        {
            return set_return_value;
        }
    }
    else
    {
        return AspRunResult_UnexpectedType;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_divide
    (AspEngine *engine,
     AspDataEntry *dividend,
     AspDataEntry *divisor,
     AspDataEntry **return_value)
{
    /* Performs dividend/divisor. */
    if (AspIsAppPointerObject(dividend) && AspIsAppPointerObject(divisor))
    {
        /* If both are arrays, process as direct division (ie. quotient[0] = dividend[0]/divisor[0]).
           If the arrays are not the same shape, error.
         */
        int16_t appType = 0;
        asp_array_t *linalg_array = NULL;
        int16_t appTypeDivisor = 0;
        asp_array_t *linalg_array_divisor = NULL;
        if (!AspAppPointerObjectValues(engine, dividend, &appType, (void **)&linalg_array) ||
            !AspAppPointerObjectValues(engine, divisor, &appTypeDivisor, (void **)&linalg_array_divisor) ||
            appType != TYPE_ARRAY)
        {
            return AspRunResult_UnexpectedType;
        }

        if (linalg_array->row_count <= 0 ||
            linalg_array->row_count != linalg_array_divisor->row_count ||
            linalg_array->column_count != linalg_array_divisor->column_count)
        { //This is an invalid matrix, or they can't be broadcast together
            return AspRunResult_Application;
        }

        /* Create a new array of the same dimensions. */
        int rows = linalg_array->row_count;
        int columns = linalg_array->column_count;
        if (columns <= 0)
        {
            /* 1D array, use 1 column.*/
            columns = 1;
        }

        asp_array_t *array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + rows*columns*sizeof(complex_t));
        if (array_copy == NULL)
        {
            return AspRunResult_Application;
        }
        array_copy->row_count = linalg_array->row_count;
        array_copy->column_count = linalg_array->column_count;
        for (int row = 0; row < rows; row++)
        {
            for (int column = 0; column < columns; column++)
            {
                array_copy->data[(row*columns) + column] = complex_divide(linalg_array->data[(row*columns) + column],linalg_array_divisor->data[(row*columns) + column]);
            }
        }

        *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
        if (*return_value == NULL)
        {
            myfree(array_copy);
            return AspRunResult_OutOfDataMemory;
        }
    }
    else if (AspIsAppPointerObject(dividend) && (AspIsTuple(divisor) || AspIsNumeric(divisor)))
    {
        /* Divide every element in the dividend array by the divisor. */
        complex_t divisor_value = {0.0f, 0.0f};
        AspRunResult parse_inputs = get_complex_from_input(engine, divisor, &divisor_value);
        if (parse_inputs != AspRunResult_OK)
        {
            return parse_inputs;
        }

        int16_t appType = 0;
        asp_array_t *linalg_array = NULL;
        if (!AspAppPointerObjectValues(engine, dividend, &appType, (void **)&linalg_array) ||
            appType != TYPE_ARRAY)
        {
            return AspRunResult_UnexpectedType;
        }

        if (linalg_array->row_count <= 0)
        { //This is an invalid matrix
            return AspRunResult_Application;
        }

        /* Create a new array of the same dimensions. */
        int rows = linalg_array->row_count;
        int columns = linalg_array->column_count;
        if (columns <= 0)
        {
            /* 1D array, use 1 column.*/
            columns = 1;
        }

        asp_array_t *array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + rows*columns*sizeof(complex_t));
        if (array_copy == NULL)
        {
            return AspRunResult_Application;
        }
        array_copy->row_count = linalg_array->row_count;
        array_copy->column_count = linalg_array->column_count;
        for (int row = 0; row < rows; row++)
        {
            for (int column = 0; column < columns; column++)
            {
                array_copy->data[(row*columns) + column] = complex_divide(linalg_array->data[(row*columns) + column], divisor_value);
            }
        }

        *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
        if (*return_value == NULL)
        {
            myfree(array_copy);
            return AspRunResult_OutOfDataMemory;
        }
    }
    else if ((AspIsTuple(dividend) || AspIsNumeric(dividend)) && AspIsAppPointerObject(divisor))
    {
        /* Divide the dividend by every divisor value for the output array. */
        complex_t dividend_value = {0.0f, 0.0f};
        AspRunResult parse_inputs = get_complex_from_input(engine, dividend, &dividend_value);
        if (parse_inputs != AspRunResult_OK)
        {
            return parse_inputs;
        }

        int16_t appType = 0;
        asp_array_t *linalg_array = NULL;
        if (!AspAppPointerObjectValues(engine, divisor, &appType, (void **)&linalg_array) ||
            appType != TYPE_ARRAY)
        {
            return AspRunResult_UnexpectedType;
        }

        if (linalg_array->row_count <= 0)
        { //This is an invalid matrix
            return AspRunResult_Application;
        }

        /* Create a new array of the same dimensions. */
        int rows = linalg_array->row_count;
        int columns = linalg_array->column_count;
        if (columns <= 0)
        {
            /* 1D array, use 1 column.*/
            columns = 1;
        }

        asp_array_t *array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + rows*columns*sizeof(complex_t));
        if (array_copy == NULL)
        {
            return AspRunResult_Application;
        }
        array_copy->row_count = linalg_array->row_count;
        array_copy->column_count = linalg_array->column_count;
        for (int row = 0; row < rows; row++)
        {
            for (int column = 0; column < columns; column++)
            {
                array_copy->data[(row*columns) + column] = complex_divide(dividend_value,linalg_array->data[(row*columns) + column]);
            }
        }

        *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
        if (*return_value == NULL)
        {
            myfree(array_copy);
            return AspRunResult_OutOfDataMemory;
        }
    }
    else if ((AspIsTuple(dividend) || AspIsNumeric(dividend)) && (AspIsTuple(divisor) || AspIsNumeric(divisor)))
    {
        /* These are both single values, compute the division and return just the number or complex tuple. */
        complex_t dividend_value = {0.0f, 0.0f};
        complex_t divisor_value = {0.0f, 0.0f};
        AspRunResult parse_inputs = get_complex_from_input(engine, dividend, &dividend_value);
        if (parse_inputs != AspRunResult_OK)
        {
            return parse_inputs;
        }
        parse_inputs = get_complex_from_input(engine, divisor, &divisor_value);
        if (parse_inputs != AspRunResult_OK)
        {
            return parse_inputs;
        }
        complex_t result = complex_divide(dividend_value, divisor_value);
        AspRunResult set_return_value = complex_to_data_entry(engine, result, return_value);
        if (set_return_value != AspRunResult_OK)
        {
            return set_return_value;
        }
    }
    else
    {
        return AspRunResult_UnexpectedType;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_multiply
    (AspEngine *engine,
     AspDataEntry *x,
     AspDataEntry *y,
     AspDataEntry **return_value)
{
    /* Performs x * y. */
    if (AspIsAppPointerObject(x) && AspIsAppPointerObject(y))
    {
        /* If both are arrays, process directl.
           If the arrays are not the same shape, error.
         */
        int16_t appType = 0;
        asp_array_t *linalg_array = NULL;
        int16_t appTypeY = 0;
        asp_array_t *linalg_array_y = NULL;
        if (!AspAppPointerObjectValues(engine, x, &appType, (void **)&linalg_array) ||
            !AspAppPointerObjectValues(engine, y, &appTypeY, (void **)&linalg_array_y) ||
            appType != TYPE_ARRAY)
        {
            return AspRunResult_UnexpectedType;
        }

        if (linalg_array->row_count <= 0 ||
            linalg_array->row_count != linalg_array_y->row_count ||
            linalg_array->column_count != linalg_array_y->column_count)
        { //This is an invalid matrix, or they can't be broadcast together
            return AspRunResult_Application;
        }

        /* Create a new array of the same dimensions. */
        int rows = linalg_array->row_count;
        int columns = linalg_array->column_count;
        if (columns <= 0)
        {
            /* 1D array, use 1 column.*/
            columns = 1;
        }

        asp_array_t *array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + rows*columns*sizeof(complex_t));
        if (array_copy == NULL)
        {
            return AspRunResult_Application;
        }
        array_copy->row_count = linalg_array->row_count;
        array_copy->column_count = linalg_array->column_count;
        for (int row = 0; row < rows; row++)
        {
            for (int column = 0; column < columns; column++)
            {
                array_copy->data[(row*columns) + column] = complex_multiply(linalg_array->data[(row*columns) + column], linalg_array_y->data[(row*columns) + column]);
            }
        }

        *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
        if (*return_value == NULL)
        {
            myfree(array_copy);
            return AspRunResult_OutOfDataMemory;
        }
    }
    else if (AspIsAppPointerObject(x) && (AspIsTuple(y) || AspIsNumeric(y)))
    {
        /* Apply constant y to every element in x. */
        complex_t y_value = {0.0f, 0.0f};
        AspRunResult parse_inputs = get_complex_from_input(engine, y, &y_value);
        if (parse_inputs != AspRunResult_OK)
        {
            return parse_inputs;
        }

        int16_t appType = 0;
        asp_array_t *linalg_array = NULL;
        if (!AspAppPointerObjectValues(engine, x, &appType, (void **)&linalg_array) ||
            appType != TYPE_ARRAY)
        {
            return AspRunResult_UnexpectedType;
        }

        if (linalg_array->row_count <= 0)
        { //This is an invalid matrix
            return AspRunResult_Application;
        }

        /* Create a new array of the same dimensions. */
        int rows = linalg_array->row_count;
        int columns = linalg_array->column_count;
        if (columns <= 0)
        {
            /* 1D array, use 1 column.*/
            columns = 1;
        }

        asp_array_t *array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + rows*columns*sizeof(complex_t));
        if (array_copy == NULL)
        {
            return AspRunResult_Application;
        }
        array_copy->row_count = linalg_array->row_count;
        array_copy->column_count = linalg_array->column_count;
        for (int row = 0; row < rows; row++)
        {
            for (int column = 0; column < columns; column++)
            {
                array_copy->data[(row*columns) + column] = complex_multiply(linalg_array->data[(row*columns) + column], y_value);
            }
        }

        *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
        if (*return_value == NULL)
        {
            myfree(array_copy);
            return AspRunResult_OutOfDataMemory;
        }
    }
    else if ((AspIsTuple(x) || AspIsNumeric(x)) && AspIsAppPointerObject(y))
    {
        /* Apply constant x to every element in y. */
        complex_t x_value = {0.0f, 0.0f};
        AspRunResult parse_inputs = get_complex_from_input(engine, x, &x_value);
        if (parse_inputs != AspRunResult_OK)
        {
            return parse_inputs;
        }

        int16_t appType = 0;
        asp_array_t *linalg_array = NULL;
        if (!AspAppPointerObjectValues(engine, y, &appType, (void **)&linalg_array) ||
            appType != TYPE_ARRAY)
        {
            return AspRunResult_UnexpectedType;
        }

        if (linalg_array->row_count <= 0)
        { //This is an invalid matrix
            return AspRunResult_Application;
        }

        /* Create a new array of the same dimensions. */
        int rows = linalg_array->row_count;
        int columns = linalg_array->column_count;
        if (columns <= 0)
        {
            /* 1D array, use 1 column.*/
            columns = 1;
        }

        asp_array_t *array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + rows*columns*sizeof(complex_t));
        if (array_copy == NULL)
        {
            return AspRunResult_Application;
        }
        array_copy->row_count = linalg_array->row_count;
        array_copy->column_count = linalg_array->column_count;
        for (int row = 0; row < rows; row++)
        {
            for (int column = 0; column < columns; column++)
            {
                array_copy->data[(row*columns) + column] = complex_multiply(x_value,linalg_array->data[(row*columns) + column]);
            }
        }

        *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
        if (*return_value == NULL)
        {
            myfree(array_copy);
            return AspRunResult_OutOfDataMemory;
        }
    }
    else if ((AspIsTuple(x) || AspIsNumeric(x)) && (AspIsTuple(y) || AspIsNumeric(y)))
    {
        /* These are both single values, compute and return a single value. */
        complex_t x_value = {0.0f, 0.0f};
        complex_t y_value = {0.0f, 0.0f};
        AspRunResult parse_inputs = get_complex_from_input(engine, x, &x_value);
        if (parse_inputs != AspRunResult_OK)
        {
            return parse_inputs;
        }
        parse_inputs = get_complex_from_input(engine, y, &y_value);
        if (parse_inputs != AspRunResult_OK)
        {
            return parse_inputs;
        }
        complex_t result = complex_multiply(x_value, y_value);
        AspRunResult set_return_value = complex_to_data_entry(engine, result, return_value);
        if (set_return_value != AspRunResult_OK)
        {
            return set_return_value;
        }
    }
    else
    {
        return AspRunResult_UnexpectedType;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_exp
    (AspEngine *engine,
     AspDataEntry *value,
     AspDataEntry *base,
     AspDataEntry **return_value)
{
    /* Performs base ^ value. If base is None, performs e^value*/
    complex_t base_value = {0.0f, 0.0f};
    bool natural = false;
    if (AspIsNone(base))
    {
        natural = true;
    }
    else if (AspIsTuple(base) || AspIsNumeric(base))
    {
        AspRunResult parse_inputs = get_complex_from_input(engine, base, &base_value);
        if (parse_inputs != AspRunResult_OK)
        {
            return parse_inputs;
        }
    }
    else
    {
        return AspRunResult_UnexpectedType;
    }

    if (AspIsAppPointerObject(value))
    {
        /* If this is a valid array, create a new array of the same dimensions and populate it with the square roots of each corresponding value. */
        int16_t appType = 0;
        asp_array_t *linalg_array = NULL;
        if (!AspAppPointerObjectValues(engine, value, &appType, (void **)&linalg_array) ||
            appType != TYPE_ARRAY)
        {
            return AspRunResult_UnexpectedType;
        }

        if (linalg_array->row_count <= 0)
        { //This is an invalid matrix
            return AspRunResult_Application;
        }

            /* Create a new array of the same dimensions. */
        int rows = linalg_array->row_count;
        int columns = linalg_array->column_count;
        if (columns <= 0)
        {
            /* 1D array, use 1 column.*/
            columns = 1;
        }

        asp_array_t *array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + rows*columns*sizeof(complex_t));
        if (array_copy == NULL)
        {
            return AspRunResult_Application;
        }
        array_copy->row_count = linalg_array->row_count;
        array_copy->column_count = linalg_array->column_count;
        for (int row = 0; row < rows; row++)
        {
            for (int column = 0; column < columns; column++)
            {
                array_copy->data[(row*columns) + column] = complex_exp(natural, base_value, linalg_array->data[(row*columns) + column]);
            }
        }

        *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
        if (*return_value == NULL)
        {
            myfree(array_copy);
            return AspRunResult_OutOfDataMemory;
        }
    }
    else if (AspIsTuple(value) || AspIsNumeric(value))
    {
        /* If this is a valid single number or complex pair, process it and return the result as a single value. */
        complex_t argument = {0.0f, 0.0f};
        complex_t result = {0.0f, 0.0f};
        AspRunResult parse_argument = get_complex_from_input(engine, value, &argument);
        if (parse_argument != AspRunResult_OK)
        {
            return parse_argument;
        }
        result = complex_exp(natural, base_value, argument);
        AspRunResult set_return_value = complex_to_data_entry(engine, result, return_value);
        if (set_return_value != AspRunResult_OK)
        {
            return set_return_value;
        }
    }
    else
    {
        return AspRunResult_UnexpectedType;
    }

    return AspRunResult_OK;
}

ASP_LIB_API AspRunResult AspLib_log
    (AspEngine *engine,
     AspDataEntry *value,
     AspDataEntry *base,
     AspDataEntry **return_value)
{
    /* Performs log_base_(value). If base is None, performs ln(value)*/
    complex_t base_value = {0.0f, 0.0f};
    bool natural = false;
    if (AspIsNone(base))
    {
        natural = true;
    }
    else if (AspIsTuple(base) || AspIsNumeric(base))
    {
        AspRunResult parse_inputs = get_complex_from_input(engine, base, &base_value);
        if (parse_inputs != AspRunResult_OK)
        {
            return parse_inputs;
        }
    }
    else
    {
        return AspRunResult_UnexpectedType;
    }

    if (AspIsAppPointerObject(value))
    {
        /* If this is a valid array, create a new array of the same dimensions and populate it with the square roots of each corresponding value. */
        int16_t appType = 0;
        asp_array_t *linalg_array = NULL;
        if (!AspAppPointerObjectValues(engine, value, &appType, (void **)&linalg_array) ||
            appType != TYPE_ARRAY)
        {
            return AspRunResult_UnexpectedType;
        }

        if (linalg_array->row_count <= 0)
        { //This is an invalid matrix
            return AspRunResult_Application;
        }

            /* Create a new array of the same dimensions. */
        int rows = linalg_array->row_count;
        int columns = linalg_array->column_count;
        if (columns <= 0)
        {
            /* 1D array, use 1 column.*/
            columns = 1;
        }

        asp_array_t *array_copy = (asp_array_t *)mymalloc(sizeof(asp_array_t) + rows*columns*sizeof(complex_t));
        if (array_copy == NULL)
        {
            return AspRunResult_Application;
        }
        array_copy->row_count = linalg_array->row_count;
        array_copy->column_count = linalg_array->column_count;
        for (int row = 0; row < rows; row++)
        {
            for (int column = 0; column < columns; column++)
            {
                array_copy->data[(row*columns) + column] = complex_log(natural, base_value, linalg_array->data[(row*columns) + column]);
            }
        }

        *return_value = AspNewAppPointerObject(engine, (int16_t)TYPE_ARRAY, array_copy, linalg_destructor);
        if (*return_value == NULL)
        {
            myfree(array_copy);
            return AspRunResult_OutOfDataMemory;
        }
    }
    else if (AspIsTuple(value) || AspIsNumeric(value))
    {
        /* If this is a valid single number or complex pair, process it and return the result as a single value. */
        complex_t argument = {0.0f, 0.0f};
        complex_t result = {0.0f, 0.0f};
        AspRunResult parse_argument = get_complex_from_input(engine, value, &argument);
        if (parse_argument != AspRunResult_OK)
        {
            return parse_argument;
        }
        result = complex_log(natural, base_value, argument);
        AspRunResult set_return_value = complex_to_data_entry(engine, result, return_value);
        if (set_return_value != AspRunResult_OK)
        {
            return set_return_value;
        }
    }
    else
    {
        return AspRunResult_UnexpectedType;
    }

    return AspRunResult_OK;
}

static AspRunResult get_complex_from_input(AspEngine *engine, AspDataEntry *data_entry, complex_t *complex_value)
{
    complex_value->real = 0.0f;
    complex_value->imaginary = 0.0f;
    if (AspIsNumeric(data_entry))
    {
        if (!AspFloatValue(data_entry, &complex_value->real))
        {
            return AspRunResult_UnexpectedType;
        }
    }
    else if (AspIsTuple(data_entry))
    {
        /* This is provided as a complex number */
        int number_of_values = 0;
        AspCount(engine, data_entry, &number_of_values);
        if (number_of_values == 1)
        {
            if (!AspIsNumeric(AspElement(engine,data_entry,0)))
            {
                return AspRunResult_UnexpectedType;
            }
            if (!AspFloatValue(AspElement(engine,data_entry,0), &complex_value->real))
            {
                return AspRunResult_UnexpectedType;
            }
        }
        else if (number_of_values == 2)
        {
            if (!AspIsNumeric(AspElement(engine,data_entry,0)) ||
                !AspIsNumeric(AspElement(engine,data_entry,1)))
            {
                return AspRunResult_UnexpectedType;
            }
            if (!AspFloatValue(AspElement(engine,data_entry,0), &complex_value->real) ||
                !AspFloatValue(AspElement(engine,data_entry,1), &complex_value->imaginary))
            {
                return AspRunResult_UnexpectedType;
            }
        }
        else
        {
            return AspRunResult_UnexpectedType;
        }
    }
    else
    {
        return AspRunResult_UnexpectedType;
    }

    return AspRunResult_OK;
}

static AspRunResult complex_to_data_entry(AspEngine *engine, complex_t complex_value, AspDataEntry **data_entry)
{
    if (complex_value.imaginary == 0.0f)
    {
        *data_entry = AspNewFloat(engine, complex_value.real);
        if (*data_entry == NULL)
        {
            return AspRunResult_OutOfDataMemory;
        }
    }
    else
    {
        *data_entry = AspNewTuple(engine);
        AspDataEntry *r_component = AspNewFloat(engine, complex_value.real);
        AspDataEntry *i_component = AspNewFloat(engine, complex_value.imaginary);
        if (*data_entry == NULL || r_component == NULL || i_component == NULL ||
            !AspTupleAppend(engine, *data_entry, r_component, true) ||
            !AspTupleAppend(engine, *data_entry, i_component, true))
        {
            return AspRunResult_OutOfDataMemory;
        }
    }

    return AspRunResult_OK;
}

static void linalg_destructor(AspEngine *engine, int16_t appType, void * value)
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
