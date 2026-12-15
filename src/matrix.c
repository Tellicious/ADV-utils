/* BEGIN Header */
/**
 ******************************************************************************
 * \file            matrix.c
 * \author          Andrea Vivani
 * \brief           Implementation of matrix manipulation functions
 ******************************************************************************
 * \copyright
 *
 * Copyright 2016 Andrea Vivani
 * 
 * Permission is hereby granted, free of charge, to any person obtaining a copy 
 * of this software and associated documentation files (the “Software”), to 
 * deal in the Software without restriction, including without limitation the 
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or 
 * sell copies of the Software, and to permit persons to whom the Software is 
 * furnished to do so, subject to the following conditions:
 * 
 * The above copyright notice and this permission notice shall be included in 
 * all copies or substantial portions of the Software.
 * 
 * THE SOFTWARE IS PROVIDED “AS IS”, WITHOUT WARRANTY OF ANY KIND, EXPRESS OR 
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, 
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE 
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER 
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING 
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 *
 ******************************************************************************
 */
/* END Header */

/* Configuration check -------------------------------------------------------*/
#if !defined(ADVUTILS_USE_DYNAMIC_ALLOCATION) && !defined(ADVUTILS_USE_STATIC_ALLOCATION)
#error Either ADVUTILS_USE_DYNAMIC_ALLOCATION or ADVUTILS_USE_STATIC_ALLOCATION must be set for ADVUtils to work
#endif

/* Includes ------------------------------------------------------------------*/

#include "matrix.h"
#include <math.h>
#include "ADVUtilsAssert.h"
#include "ADVUtilsMemory.h"
#include "basicMath.h"
#include "numMethods.h"

/* Private Typedefs ----------------------------------------------------------*/
typedef utilsStatus_t (*s_factor3_fn)(const matrix_t*, matrix_t*, matrix_t*);
typedef int8_t (*s_lupFactor_fn)(const matrix_t*, matrix_t*, matrix_t*, matrix_t*);
typedef utilsStatus_t (*s_linSolve_fn)(const matrix_t*, const matrix_t*, matrix_t*);

/* Private Function Prototypes -----------------------------------------------*/
static uint32_t s_matrixInversed_scratchWords(const matrix_t* lhs);
static uint32_t s_matrixPseudoInv_scratchWords(const matrix_t* lhs);
static uint32_t s_matrixDet_scratchWords(const matrix_t* matrix);
static utilsStatus_t s_matrixInversed_impl(const matrix_t* lhs, matrix_t* result, matrixBuffer_t* buf, s_linSolve_fn solve);
static uint8_t s_matrixIsFinite(const matrix_t* m);
static utilsStatus_t s_matrixPseudoInv_impl(matrix_t* lhs, matrix_t* result, matrixBuffer_t* buf, s_linSolve_fn solve);
static float s_matrixDet_impl(const matrix_t* matrix, matrixBuffer_t* buf, s_factor3_fn factor_lu, s_lupFactor_fn factor_lup);

/* ==========================================Assignment============================================= */

#ifdef ADVUTILS_USE_DYNAMIC_ALLOCATION
/* -----------------------Constructor----------------------- */
utilsStatus_t matrixInit(matrix_t* matrix, uint8_t rows, uint8_t cols) {
    matrix->rows = rows;
    matrix->cols = cols;
    /* cppcheck-suppress misra-c2012-11.5 ; deviation: generic container returns typed pointer from void* storage */
    matrix->data = ADVUTILS_CALLOC(rows * cols, sizeof(float));
    ADVUTILS_ASSERT(matrix->data != NULL);
    if (matrix->data == NULL) {
        return UTILS_STATUS_ERROR;
    }

    return UTILS_STATUS_SUCCESS;
}

#endif /* ADVUTILS_USE_DYNAMIC_ALLOCATION */

#ifdef ADVUTILS_USE_STATIC_ALLOCATION

/* --------------------Static Constructor------------------- */
void matrixInitStatic(matrix_t* matrix, float* data, uint8_t rows, uint8_t cols) {
    matrix->rows = rows;
    matrix->cols = cols;
    matrix->data = data;
    return;
}

#endif /* ADVUTILS_USE_STATIC_ALLOCATION */

#ifdef ADVUTILS_USE_DYNAMIC_ALLOCATION

/* ------------------matrixBuffer Allocator----------------- */
utilsStatus_t matrixBufferAllocate(matrixBuffer_t* buf, uint32_t words) {
    /* cppcheck-suppress misra-c2012-11.5 ; deviation: generic container returns typed pointer from void* storage */
    buf->base = ADVUTILS_MALLOC(words * sizeof(float));
    if (buf->base == NULL) {
        return UTILS_STATUS_ERROR;
    }
    buf->size = words;
    buf->used = 0;
    return UTILS_STATUS_SUCCESS;
}

#endif /* ADVUTILS_USE_DYNAMIC_ALLOCATION */

/* ----------Constructor with pre-allocated buffer---------- */
void matrixInitInBuffer(matrix_t* matrix, matrixBuffer_t* buf, uint8_t rows, uint8_t cols) {
    uint16_t n = (uint16_t)rows * (uint16_t)cols;
    ADVUTILS_ASSERT((buf->used + n) <= buf->size);
    matrix->data = &buf->base[buf->used];
    matrix->rows = rows;
    matrix->cols = cols;
    buf->used += n;
}

/* ---------------------Identity Matrix---------------------- */
void matrixIdentity(matrix_t* matrix) {
    matrixZeros(matrix);
    for (uint16_t i = 0; i < ((matrix->cols < matrix->rows) ? matrix->cols : matrix->rows); i++) {
        ELEMP(matrix, i, i) = 1.0f;
    }
    return;
}

/* ==========================================Operations============================================= */
/* --------------------matrix_t addition---------------------- */
void matrixAdd(const matrix_t* lhs, const matrix_t* rhs, matrix_t* result) {
    ADVUTILS_ASSERT(lhs->cols == rhs->cols);
    ADVUTILS_ASSERT(lhs->rows == rhs->rows);
    ADVUTILS_ASSERT(result->rows == lhs->rows);
    ADVUTILS_ASSERT(result->cols == lhs->cols);
    for (uint16_t i = 0; i < (lhs->cols * lhs->rows); i++) {
        result->data[i] = lhs->data[i] + rhs->data[i];
    }
    return;
}

/* --------------------Scalar addition---------------------- */
void matrixAddScalar(const matrix_t* lhs, float sc, matrix_t* result) {
    ADVUTILS_ASSERT(result->rows == lhs->rows);
    ADVUTILS_ASSERT(result->cols == lhs->cols);
    for (uint16_t i = 0; i < (lhs->cols * lhs->rows); i++) {
        result->data[i] = lhs->data[i] + sc;
    }
    return;
}

/* ------------------matrix_t subtraction-------------------- */
void matrixSub(const matrix_t* lhs, const matrix_t* rhs, matrix_t* result) {
    ADVUTILS_ASSERT(lhs->cols == rhs->cols);
    ADVUTILS_ASSERT(lhs->rows == rhs->rows);
    ADVUTILS_ASSERT(result->rows == lhs->rows);
    ADVUTILS_ASSERT(result->cols == lhs->cols);
    for (uint16_t i = 0; i < (lhs->cols * lhs->rows); i++) {
        result->data[i] = lhs->data[i] - rhs->data[i];
    }
    return;
}

/* ---------------matrix_t multiplication------------------ */
void matrixMult(const matrix_t* lhs, const matrix_t* rhs, const matrix_t* result) {
    ADVUTILS_ASSERT(lhs->cols == rhs->rows);
    ADVUTILS_ASSERT(result->rows == lhs->rows);
    ADVUTILS_ASSERT(result->cols == rhs->cols);
    /* 	uint8_t i, j, k; */
    /* 	matrixZeros(result); */
    /* 	for (i = 0; i < lhs->rows; i++) */
    /* 		for (j = 0; j < rhs->cols; j++) */
    /* 			for (k = 0; k < lhs->cols; k++) */
    /* 				ELEMP(result, i, j) += ELEMP(lhs, i, k) * ELEMP(rhs, k, j); */
    float* pIn1;                /* input data matrix pointer A */
    float* pInA = lhs->data;    /* input data matrix pointer A  */
    float* pInB = rhs->data;    /* input data matrix pointer B */
    float* pOut = result->data; /* output data matrix pointer */

    /* Run the below code for Cortex-M4 and Cortex-M3 */

    uint16_t i = 0U;
    uint16_t row = lhs->rows;
    /* The following loop performs the dot-product of each row in lhs with each column in rhs */
    /* row loop */
    do {
        /* Output pointer is set to starting address of the row being processed */
        /* cppcheck-suppress misra-c2012-18.4 ; deviation: pointer walk in performance-critical kernel (advisory) */
        float* px = pOut + i;

        /* For every row wise process, the column loop counter is to be initiated */
        uint16_t col = rhs->cols;

        /* For every row wise process, the pIn2 pointer is set
             * to the starting address of the rhs data */
        float* pIn2 = pInB;

        uint16_t j = 0U;

        /* column loop */
        do {
            /* Set the variable sum, that acts as accumulator, to zero */
            float sum = 0.0f;

            /* Initiate the pointer pIn1 to point to the starting address of the column being processed */
            pIn1 = pInA;

            /* Apply loop unrolling and compute 4 MACs simultaneously. */
            uint16_t colCnt = lhs->cols >> 2U;

            /* matrix multiplication        */
            while (colCnt > 0U) {
                /* c(m,n) = a(1,1)*b(1,1) + a(1,2) * b(2,1) + .... + a(m,p)*b(p,n) */
                float in3 = *pIn2;
                /* cppcheck-suppress misra-c2012-18.4 ; deviation: pointer walk in performance-critical kernel (advisory) */
                pIn2 += rhs->cols;
                float in1 = pIn1[0];
                float in2 = pIn1[1];
                sum += in1 * in3;
                float in4 = *pIn2;
                /* cppcheck-suppress misra-c2012-18.4 ; deviation: pointer walk in performance-critical kernel (advisory) */
                pIn2 += rhs->cols;
                sum += in2 * in4;

                in3 = *pIn2;
                /* cppcheck-suppress misra-c2012-18.4 ; deviation: pointer walk in performance-critical kernel (advisory) */
                pIn2 += rhs->cols;
                in1 = pIn1[2];
                in2 = pIn1[3];
                sum += in1 * in3;
                in4 = *pIn2;
                /* cppcheck-suppress misra-c2012-18.4 ; deviation: pointer walk in performance-critical kernel (advisory) */
                pIn2 += rhs->cols;
                sum += in2 * in4;
                /* cppcheck-suppress[misra-c2012-18.4,misra-c2012-10.3] ; deviation: pointer walk in performance-critical kernel (advisory); pointer increment in matrix kernel (advisory) */
                pIn1 += 4U;

                /* Decrement the loop count */
                colCnt--;
            }

            /* If the columns of lhs is not a multiple of 4, compute any remaining MACs here.
                 * No loop unrolling is used. */
            colCnt = lhs->cols % 0x4u;

            while (colCnt > 0U) {
                /* c(m,n) = a(1,1)*b(1,1) + a(1,2) * b(2,1) + .... + a(m,p)*b(p,n) */
                sum += *pIn1++ * (*pIn2);
                /* cppcheck-suppress misra-c2012-18.4 ; deviation: pointer walk in performance-critical kernel (advisory) */
                pIn2 += rhs->cols;

                /* Decrement the loop counter */
                colCnt--;
            }

            /* Store the result in the destination buffer */
            /* cppcheck-suppress misra-c2012-13.3 ; deviation: pointer post-increment in matrix kernel (advisory) */
            *px++ = sum;

            /* Update the pointer pIn2 to point to the  starting address of the next column */
            j++;
            /* cppcheck-suppress misra-c2012-18.4 ; deviation: pointer walk in performance-critical kernel (advisory) */
            pIn2 = rhs->data + j;

            /* Decrement the column loop counter */
            col--;

        } while (col > 0U);
        /* Update the pointer pInA to point to the  starting address of the next row */
        i = i + rhs->cols;
        /* cppcheck-suppress misra-c2012-18.4 ; deviation: pointer walk in performance-critical kernel (advisory) */
        pInA = pInA + lhs->cols;

        /* Decrement the row loop counter */
        row--;

    } while (row > 0U);
    return;
}

/* ------matrix_t multiplication with lhs transposed------ */
void matrixMult_lhsT(const matrix_t* lhs, const matrix_t* rhs, matrix_t* result) {
    ADVUTILS_ASSERT(lhs->rows == rhs->rows);
    ADVUTILS_ASSERT(result->rows == lhs->cols);
    ADVUTILS_ASSERT(result->cols == rhs->cols);
    matrixZeros(result);
    for (uint8_t i = 0; i < lhs->cols; i++) {
        for (uint8_t j = 0; j < rhs->cols; j++) {
            for (uint8_t k = 0; k < lhs->rows; k++) {
                ELEMP(result, i, j) += ELEMP(lhs, k, i) * ELEMP(rhs, k, j);
            }
        }
    }
    return;
}

/* ------matrix_t multiplication with rhs transposed------ */
void matrixMult_rhsT(const matrix_t* lhs, const matrix_t* rhs, matrix_t* result) {
    ADVUTILS_ASSERT(lhs->cols == rhs->cols);
    ADVUTILS_ASSERT(result->rows == lhs->rows);
    ADVUTILS_ASSERT(result->cols == rhs->rows);
    matrixZeros(result);
    for (uint8_t i = 0; i < lhs->rows; i++) {
        for (uint8_t j = 0; j < rhs->rows; j++) {
            for (uint8_t k = 0; k < lhs->cols; k++) {
                ELEMP(result, i, j) += ELEMP(lhs, i, k) * ELEMP(rhs, j, k);
            }
        }
    }
    return;
}

/* ---------------Scalar multiplication------------------ */
void matrixMultScalar(const matrix_t* lhs, float sc, matrix_t* result) {
    ADVUTILS_ASSERT(result->rows == lhs->rows);
    ADVUTILS_ASSERT(result->cols == lhs->cols);
    for (uint16_t i = 0; i < (lhs->cols * lhs->rows); i++) {
        result->data[i] = lhs->data[i] * sc;
    }
    return;
}

#ifdef ADVUTILS_USE_DYNAMIC_ALLOCATION

/* --------------------Inverse LU------------------------ */
utilsStatus_t matrixInversed(const matrix_t* lhs, matrix_t* result) {
    ADVUTILS_ASSERT(lhs->rows == lhs->cols);
    ADVUTILS_ASSERT(result->rows == lhs->rows);
    ADVUTILS_ASSERT(result->cols == lhs->cols);
    matrixBuffer_t buf;
    if (matrixBufferAllocate(&buf, s_matrixInversed_scratchWords(lhs)) == UTILS_STATUS_ERROR) {
        return UTILS_STATUS_ERROR;
    }
    utilsStatus_t retval = s_matrixInversed_impl(lhs, result, &buf, &LinSolveLU);
    ADVUTILS_FREE(buf.base);
    return retval;
}

/* -----------------Robust Inverse LUP------------------- */
utilsStatus_t matrixInversed_rob(const matrix_t* lhs, matrix_t* result) {
    ADVUTILS_ASSERT(lhs->rows == lhs->cols);
    ADVUTILS_ASSERT(result->rows == lhs->rows);
    ADVUTILS_ASSERT(result->cols == lhs->cols);
    matrixBuffer_t buf;
    if (matrixBufferAllocate(&buf, s_matrixInversed_scratchWords(lhs)) == UTILS_STATUS_ERROR) {
        return UTILS_STATUS_ERROR;
    }
    utilsStatus_t retval = s_matrixInversed_impl(lhs, result, &buf, &LinSolveLUP);
    ADVUTILS_FREE(buf.base);
    return retval;
}

/* ---------------------SPD Inverse---------------------- */
utilsStatus_t matrixInversed_SPD(const matrix_t* lhs, matrix_t* result) {
    ADVUTILS_ASSERT(lhs->rows == lhs->cols);
    ADVUTILS_ASSERT(result->rows == lhs->rows);
    ADVUTILS_ASSERT(result->cols == lhs->cols);
    matrixBuffer_t buf;
    if (matrixBufferAllocate(&buf, s_matrixInversed_scratchWords(lhs)) == UTILS_STATUS_ERROR) {
        return UTILS_STATUS_ERROR;
    }
    utilsStatus_t retval = s_matrixInversed_impl(lhs, result, &buf, &LinSolveCholesky);
    ADVUTILS_FREE(buf.base);
    return retval;
}

#endif /* ADVUTILS_USE_DYNAMIC_ALLOCATION */

#ifdef ADVUTILS_USE_STATIC_ALLOCATION

/* -----------------Static Inverse LU-------------------- */
utilsStatus_t matrixInversedStatic(const matrix_t* lhs, matrix_t* result) {
    ADVUTILS_ASSERT(lhs->rows == lhs->cols);
    ADVUTILS_ASSERT(result->rows == lhs->rows);
    ADVUTILS_ASSERT(result->cols == lhs->cols);
    uint32_t words = s_matrixInversed_scratchWords(lhs);
    float base[words];
    matrixBuffer_t buf = {base, words, 0};
    return s_matrixInversed_impl(lhs, result, &buf, &LinSolveLUStatic);
}

/* --------------Static Robust Inverse LUP--------------- */
utilsStatus_t matrixInversedStatic_rob(const matrix_t* lhs, matrix_t* result) {
    ADVUTILS_ASSERT(lhs->rows == lhs->cols);
    ADVUTILS_ASSERT(result->rows == lhs->rows);
    ADVUTILS_ASSERT(result->cols == lhs->cols);
    uint32_t words = s_matrixInversed_scratchWords(lhs);
    float base[words];
    matrixBuffer_t buf = {base, words, 0};
    return s_matrixInversed_impl(lhs, result, &buf, &LinSolveLUPStatic);
}

/* ---------------------SPD Inverse---------------------- */
utilsStatus_t matrixInversedStatic_SPD(const matrix_t* lhs, matrix_t* result) {
    ADVUTILS_ASSERT(lhs->rows == lhs->cols);
    ADVUTILS_ASSERT(result->rows == lhs->rows);
    ADVUTILS_ASSERT(result->cols == lhs->cols);
    uint32_t words = s_matrixInversed_scratchWords(lhs);
    float base[words];
    matrixBuffer_t buf = {base, words, 0};
    return s_matrixInversed_impl(lhs, result, &buf, &LinSolveCholeskyStatic);
}

#endif /* ADVUTILS_USE_STATIC_ALLOCATION */

/* --------Closed-form SPD inverse 2x2 and 3x3---------- */
/* only the lower triangle of lhs is read; same acceptance as Cholesky(): all leading principal minors must be positive */
/* every element of lhs is read before result is written, so result can be the same object as lhs */

utilsStatus_t matrixInversed_SPD2x2(const matrix_t* lhs, matrix_t* result) {
    ADVUTILS_ASSERT(lhs->rows == 2U);
    ADVUTILS_ASSERT(lhs->cols == 2U);
    ADVUTILS_ASSERT(result->rows == 2U);
    ADVUTILS_ASSERT(result->cols == 2U);
    utilsStatus_t status = UTILS_STATUS_ERROR;
    const float a = lhs->data[(0U * 2U) + 0U]; /* lhs(0,0) [0] */
    const float b = lhs->data[(1U * 2U) + 0U]; /* lhs(1,0) [2] */
    const float d = lhs->data[(1U * 2U) + 1U]; /* lhs(1,1) [3] */
    const float det = (a * d) - (b * b);

    /* the comparisons are false also for NaN */
    if ((a > 0.0f) && (det > 0.0f)) {
        const float invDet = 1.0f / det;
        const float offDiag = -b * invDet;
        result->data[(0U * 2U) + 0U] = d * invDet; /* result(0,0) [0] */
        result->data[(0U * 2U) + 1U] = offDiag;    /* result(0,1) [1] */
        result->data[(1U * 2U) + 0U] = offDiag;    /* result(1,0) [2] */
        result->data[(1U * 2U) + 1U] = a * invDet; /* result(1,1) [3] */
        if (s_matrixIsFinite(result) != 0U) {
            status = UTILS_STATUS_SUCCESS;
        }
    }
    if (status != UTILS_STATUS_SUCCESS) {
        matrixZeros(result);
    }
    return status;
}

utilsStatus_t matrixInversed_SPD3x3(const matrix_t* lhs, matrix_t* result) {
    ADVUTILS_ASSERT(lhs->rows == 3U);
    ADVUTILS_ASSERT(lhs->cols == 3U);
    ADVUTILS_ASSERT(result->rows == 3U);
    ADVUTILS_ASSERT(result->cols == 3U);
    utilsStatus_t status = UTILS_STATUS_ERROR;
    const float a = lhs->data[(0U * 3U) + 0U]; /* lhs(0,0) [0] */
    const float b = lhs->data[(1U * 3U) + 0U]; /* lhs(1,0) [3] */
    const float c = lhs->data[(2U * 3U) + 0U]; /* lhs(2,0) [6] */
    const float d = lhs->data[(1U * 3U) + 1U]; /* lhs(1,1) [4] */
    const float e = lhs->data[(2U * 3U) + 1U]; /* lhs(2,1) [7] */
    const float f = lhs->data[(2U * 3U) + 2U]; /* lhs(2,2) [8] */

    /* cofactors of the first row, 2nd leading principal minor and determinant */
    const float c00 = (d * f) - (e * e);
    const float c01 = (c * e) - (b * f);
    const float c02 = (b * e) - (c * d);
    const float minor2 = (a * d) - (b * b);
    const float det = (a * c00) + (b * c01) + (c * c02);

    /* the comparisons are false also for NaN */
    if ((a > 0.0f) && (minor2 > 0.0f) && (det > 0.0f)) {
        const float invDet = 1.0f / det;
        const float i01 = c01 * invDet;
        const float i02 = c02 * invDet;
        const float i12 = ((b * c) - (a * e)) * invDet;
        result->data[(0U * 3U) + 0U] = c00 * invDet;                 /* result(0,0) [0] */
        result->data[(0U * 3U) + 1U] = i01;                          /* result(0,1) [1] */
        result->data[(0U * 3U) + 2U] = i02;                          /* result(0,2) [2] */
        result->data[(1U * 3U) + 0U] = i01;                          /* result(1,0) [3] */
        result->data[(1U * 3U) + 1U] = ((a * f) - (c * c)) * invDet; /* result(1,1) [4] */
        result->data[(1U * 3U) + 2U] = i12;                          /* result(1,2) [5] */
        result->data[(2U * 3U) + 0U] = i02;                          /* result(2,0) [6] */
        result->data[(2U * 3U) + 1U] = i12;                          /* result(2,1) [7] */
        result->data[(2U * 3U) + 2U] = minor2 * invDet;              /* result(2,2) [8] */
        if (s_matrixIsFinite(result) != 0U) {
            status = UTILS_STATUS_SUCCESS;
        }
    }
    if (status != UTILS_STATUS_SUCCESS) {
        matrixZeros(result);
    }
    return status;
}

/* -----------------Transposed-------------------- */
void matrixTrans(matrix_t* lhs, matrix_t* result) {
    ADVUTILS_ASSERT(result->rows == lhs->cols);
    ADVUTILS_ASSERT(result->cols == lhs->rows);
    for (uint8_t i = 0; i < lhs->rows; i++) {
        for (uint8_t j = 0; j < lhs->cols; j++) {
            ELEMP(result, j, i) = ELEMP(lhs, i, j);
        }
    }
    return;
}

/* ------------------Symmetric-------------------- */
void matrixSymmetric(const matrix_t* lhs, matrix_t* result) {
    ADVUTILS_ASSERT(lhs->rows == lhs->cols); /* (m + m^T)/2 is only defined for a square matrix */
    ADVUTILS_ASSERT(result->rows == lhs->rows);
    ADVUTILS_ASSERT(result->cols == lhs->cols);
    for (uint16_t i = 0U; i < lhs->rows; i++) {
        /* Diagonal is unchanged ((d + d)/2 == d); written explicitly so it's also correct when result != lhs */
        ELEM(*result, i, i) = ELEM(*lhs, i, i);
        for (uint16_t j = i + 1U; j < lhs->cols; j++) {
            float tmp = (ELEM(*lhs, i, j) + ELEM(*lhs, j, i)) * 0.5f;
            ELEM(*result, i, j) = tmp;
            ELEM(*result, j, i) = tmp;
        }
    }
    return;
}

/* -----------------Normalized-------------------- */
void matrixNormalized(const matrix_t* lhs, matrix_t* result) {
    ADVUTILS_ASSERT(result->rows == lhs->rows);
    ADVUTILS_ASSERT(result->cols == lhs->cols);
    float k = 1.0f / matrixNorm(lhs);
    matrixMultScalar(lhs, k, result);
    return;
}

#ifdef ADVUTILS_USE_DYNAMIC_ALLOCATION

/* -------Moore-Penrose pseudo inverse--------- */
utilsStatus_t matrixPseudoInv(matrix_t* lhs, matrix_t* result) {
    ADVUTILS_ASSERT(result->rows == lhs->cols);
    ADVUTILS_ASSERT(result->cols == lhs->rows);
    matrixBuffer_t buf;
    if (matrixBufferAllocate(&buf, s_matrixPseudoInv_scratchWords(lhs)) == UTILS_STATUS_ERROR) {
        return UTILS_STATUS_ERROR;
    }
    utilsStatus_t retval = s_matrixPseudoInv_impl(lhs, result, &buf, &LinSolveLUP);
    ADVUTILS_FREE(buf.base);
    return retval;
}

#endif /* ADVUTILS_USE_DYNAMIC_ALLOCATION */

#ifdef ADVUTILS_USE_STATIC_ALLOCATION

/* -------Moore-Penrose pseudo inverse--------- */
utilsStatus_t matrixPseudoInvStatic(matrix_t* lhs, matrix_t* result) {
    ADVUTILS_ASSERT(result->rows == lhs->cols);
    ADVUTILS_ASSERT(result->cols == lhs->rows);
    uint32_t words = s_matrixPseudoInv_scratchWords(lhs);
    float base[words];
    matrixBuffer_t buf = {base, words, 0};
    return s_matrixPseudoInv_impl(lhs, result, &buf, &LinSolveLUPStatic);
}

#endif /* ADVUTILS_USE_STATIC_ALLOCATION */

/* =======================================matrix_t Data========================================= */

#ifdef ADVUTILS_USE_DYNAMIC_ALLOCATION

/* -----------Returns the determinant---------- */
float matrixDet(const matrix_t* matrix) {
    matrixBuffer_t buf;
    if (matrixBufferAllocate(&buf, s_matrixDet_scratchWords(matrix)) == UTILS_STATUS_ERROR) {
        return 0;
    }
    float retval = s_matrixDet_impl(matrix, &buf, &LU_Cormen, &LUP_Cormen);
    ADVUTILS_FREE(buf.base);
    return retval;
}

#endif /* ADVUTILS_USE_DYNAMIC_ALLOCATION */

#ifdef ADVUTILS_USE_STATIC_ALLOCATION

/* -----------Returns the determinant---------- */
float matrixDetStatic(const matrix_t* matrix) {
    uint32_t words = s_matrixDet_scratchWords(matrix);
    float base[words];
    matrixBuffer_t buf = {base, words, 0};
    return s_matrixDet_impl(matrix, &buf, &LU_CormenStatic, &LUP_CormenStatic);
}

#endif /* ADVUTILS_USE_STATIC_ALLOCATION */

/* -------------Returns the norm-------------- */
float matrixNorm(const matrix_t* matrix) {
    float result = 0.0f;
    for (uint16_t i = 0; i < (matrix->rows * matrix->cols); i++) {
        result += matrix->data[i] * matrix->data[i];
    }
    result = SQRT(result);
    return result;
}

#ifdef ADVUTILS_USE_DYNAMIC_ALLOCATION

/* -------------Deletes the data-------------- */
utilsStatus_t matrixDelete(matrix_t* matrix) {
    if (matrix->data == NULL) {
        return UTILS_STATUS_ERROR;
    }

    ADVUTILS_FREE(matrix->data);
    matrix->data = NULL;

    return UTILS_STATUS_SUCCESS;
}

#endif /* ADVUTILS_USE_DYNAMIC_ALLOCATION */

/* Private Functions ---------------------------------------------------------*/

/* returns 1 if every element of the matrix is finite, 0 otherwise */
static uint8_t s_matrixIsFinite(const matrix_t* m) {
    uint16_t size = (uint16_t)((uint16_t)m->rows * (uint16_t)m->cols);
    for (uint16_t i = 0U; i < size; i++) {
        if (isfinite(m->data[i]) == 0) {
            return 0U;
        }
    }
    return 1U;
}

static uint32_t s_matrixInversed_scratchWords(const matrix_t* lhs) { return (uint32_t)(lhs->rows) * (lhs->cols); }

static uint32_t s_matrixPseudoInv_scratchWords(const matrix_t* lhs) {
    return ((uint32_t)(lhs->cols) * (uint32_t)(lhs->rows)) + ((uint32_t)(lhs->cols) * (uint32_t)(lhs->cols));
}

static uint32_t s_matrixDet_scratchWords(const matrix_t* matrix) {
    return (((uint32_t)(matrix->rows) * (uint32_t)(matrix->rows)) + ((uint32_t)(matrix->rows) * (uint32_t)(matrix->rows))) + (uint32_t)(matrix->rows);
}

/**
 * \brief           Allocation-agnostic core shared by matrixInversed() and matrixInversedStatic().
 *
 *                  All working matrices are supplied already initialized; no allocation is done here.
 *
 * \param[in]       lhs: pointer to lhs matrix object
 * \param[out]      result: pointer to result matrix object
 * \param[in]       Eye: pre-initialized scratch matrix, size [lhs->rows x lhs->cols]
 * \param[in]       solve: pointer to the LinSolve routine (dynamic or static variant)
 *
 * \return          utilsStatus_t as returned by matrixInversed()
 */
static utilsStatus_t s_matrixInversed_impl(const matrix_t* lhs, matrix_t* result, matrixBuffer_t* buf, s_linSolve_fn solve) {
    matrix_t Eye;
    matrixInitInBuffer(&Eye, buf, lhs->rows, lhs->cols);

    matrixIdentity(&Eye);
    utilsStatus_t status = solve(lhs, &Eye, result);
    if (status == UTILS_STATUS_ERROR) {
        matrixZeros(result);
    }

    return status;
}

/**
 * \brief           Allocation-agnostic core shared by matrixPseudoInv() and matrixPseudoInvStatic().
 *
 *                  All working matrices are supplied already initialized; no allocation is done here.
 *
 * \param[out]      lhs: pointer to lhs matrix object
 * \param[out]      result: pointer to result matrix object
 * \param[in]       tran: pre-initialized scratch matrix, size [lhs->cols x lhs->rows]
 * \param[in]       mult1: pre-initialized scratch matrix, size [lhs->cols x lhs->cols]
 * \param[in]       solve: pointer to the LinSolve routine (dynamic or static variant)
 *
 * \return          utilsStatus_t as returned by matrixPseudoInv()
 */
static utilsStatus_t s_matrixPseudoInv_impl(matrix_t* lhs, matrix_t* result, matrixBuffer_t* buf, s_linSolve_fn solve) {
    matrix_t tran;
    matrix_t mult1;
    matrixInitInBuffer(&tran, buf, lhs->cols, lhs->rows);
    matrixInitInBuffer(&mult1, buf, lhs->cols, lhs->cols);

    matrixTrans(lhs, &tran);
    matrixMult(&tran, lhs, &mult1);
    utilsStatus_t status = solve(&mult1, &tran, result);
    return status;
}

/**
 * \brief           Allocation-agnostic core shared by matrixDet() and matrixDetStatic().
 *
 *                  All working matrices are supplied already initialized; no allocation is done here.
 *
 * \param[in]       matrix: pointer to matrix matrix object
 * \param[in]       L: pre-initialized scratch matrix, size [matrix->rows x matrix->rows]
 * \param[in]       U: pre-initialized scratch matrix, size [matrix->rows x matrix->rows]
 * \param[in]       P: pre-initialized scratch matrix, size [matrix->rows x 1]
 * \param[in]       factor_lu: pointer to the LU_Cormen routine (dynamic or static variant)
 * \param[in]       factor_lup: pointer to the LUP_Cormen routine (dynamic or static variant)
 *
 * \return          determinant value (0 on non-square input)
 */
/* cppcheck-suppress funcArgNamesDifferentUnnamed ; false positive: declaration and definition name every parameter identically; cppcheck misreads the second typedef'd function-pointer parameter */
static float s_matrixDet_impl(const matrix_t* matrix, matrixBuffer_t* buf, s_factor3_fn factor_lu, s_lupFactor_fn factor_lup) {
    matrix_t L;
    matrix_t U;
    matrix_t P;
    matrixInitInBuffer(&L, buf, matrix->rows, matrix->rows);
    matrixInitInBuffer(&U, buf, matrix->rows, matrix->rows);
    matrixInitInBuffer(&P, buf, matrix->rows, 1);

    if (matrix->rows != matrix->cols) {
        return 0.0f;
    }
    float determinant = 1.0f;

    if (factor_lu(matrix, &L, &U) == UTILS_STATUS_SUCCESS) {
        for (uint8_t i = 0; i < matrix->rows; i++) {
            determinant *= ELEM(U, i, i);
        }
    }

    else {
        int8_t det_f = factor_lup(matrix, &L, &U, &P);
        for (uint8_t i = 0; i < matrix->rows; i++) {
            determinant *= ELEM(U, i, i);
        }
        determinant *= (float)det_f;
    }
    return determinant;
}
