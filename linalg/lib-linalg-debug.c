
#include "lib-linalg-debug.h"

#ifdef ASP_LINALG_DEBUG

#include <stdio.h>

void print_matrix(const asp_array_t *matrix)
{
    if (matrix == NULL)
    {
        return;
    }
    printf("[\n");
    for (int row = 0; row < matrix->row_count; row++)
    {
        printf("[");
        for (int col = 0; col < matrix->column_count; col++)
        {
            printf("(%lf + %lf i), ",matrix->data[(row*matrix->column_count) + col].real,matrix->data[(row*matrix->column_count) + col].imaginary);
        }
        printf("]\n");
    }
    printf("]\n");
    return;
}

#endif
