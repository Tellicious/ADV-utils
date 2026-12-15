/* BEGIN Header */
/**
 ******************************************************************************
 * \file            matrix.h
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef ADVUTILS_MATRIX_H
#define ADVUTILS_MATRIX_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/

#include <stdint.h>
#include <string.h>
#include "commonTypes.h"

/**
 * \defgroup matrix Matrix
 * \brief Matrix manipulation
 * @{
 */

/* Macros --------------------------------------------------------------------*/

/** \brief Access element (i,j) of a matrix via pointer \hideinitializer */
#define ELEMP(m, i, j) ((m)->data[((uint8_t)(i) * (uint8_t)(m)->cols) + (uint8_t)(j)])
/** \brief Access element (i,j) of a matrix value \hideinitializer */
#define ELEM(m, i, j)  ((m).data[((uint8_t)(i) * (uint8_t)(m).cols) + (uint8_t)(j)])

/* Typedefs ------------------------------------------------------------------*/

/**
 * \brief           Dense row-major matrix
 */
typedef struct {
    float* data;  /**< Row-major element storage */
    uint8_t rows; /**< Number of rows */
    uint8_t cols; /**< Number of columns */
} matrix_t;

/**
 * \brief           Linear scratch buffer used to sub-allocate working matrices
 *
 *                  A solver allocates one buffer - heap-backed for the dynamic API, a VLA for the
 *                  static API - and carves its scratch matrices from it with matrixInitInBuffer().
 */
typedef struct {
    float* base;   /**< Backing storage */
    uint32_t size; /**< Capacity in floats */
    uint32_t used; /**< Floats handed out so far */
} matrixBuffer_t;

/* Function prototypes -------------------------------------------------------*/

#ifdef ADVUTILS_USE_DYNAMIC_ALLOCATION
/**
 * \brief           Create a new matrix with dynamic memory allocation
 *
 * \param[in]       matrix: pointer to matrix object
 * \param[in]       rows: number of rows
 * \param[in]       cols: number of columns
 *
 * \retval          UTILS_STATUS_SUCCESS matrix was initialized
 * \retval          UTILS_STATUS_ERROR data was not allocated correctly
 */
utilsStatus_t matrixInit(matrix_t* matrix, uint8_t rows, uint8_t cols);
#endif /* ADVUTILS_USE_DYNAMIC_ALLOCATION */

#ifdef ADVUTILS_USE_STATIC_ALLOCATION
/**
 * \brief           Create a new matrix with static data
 *
 * \param[in]       matrix: pointer to matrix object
 * \param[in]       data: pointer to data array of size rows * cols
 * \param[in]       rows: number of rows
 * \param[in]       cols: number of columns
 */
void matrixInitStatic(matrix_t* matrix, float* data, uint8_t rows, uint8_t cols);
#endif /* ADVUTILS_USE_STATIC_ALLOCATION */

#ifdef ADVUTILS_USE_DYNAMIC_ALLOCATION
/**
 * \brief           Create a scratch matrix backed by the next free region of a matrixBuffer
 *
 * \param[out]      buf: pointer to matrixBuffer object
 * \param[in]       words: dimension of the scratch buffer to be allocated
 * 
 * \retval          UTILS_STATUS_SUCCESS if buffer is allocated succesfully
 * \retval          UTILS_STATUS_ERROR if the buffer cannot be allocated
 */
utilsStatus_t matrixBufferAllocate(matrixBuffer_t* buf, uint32_t words);
#endif /* ADVUTILS_USE_DYNAMIC_ALLOCATION */

/**
 * \brief           Create a scratch matrix backed by the next free region of a matrixBuffer
 *
 * \param[in]       matrix: pointer to matrix object
 * \param[in]       buf: pointer to the backing scratch buffer
 * \param[in]       rows: number of rows
 * \param[in]       cols: number of columns
 */
void matrixInitInBuffer(matrix_t* matrix, matrixBuffer_t* buf, uint8_t rows, uint8_t cols);

/**
 * \brief           Set the matrix as an identity matrix
 *
 * \param[in]       matrix: pointer to matrix object
 */
void matrixIdentity(matrix_t* matrix);

/**
 * \brief           Fill the matrix with zero
 *
 * \param[in]       matrix: pointer to matrix object
 */
static inline void matrixZeros(matrix_t* matrix) { (void)memset(matrix->data, 0x00, matrix->cols * matrix->rows * sizeof(float)); }

/**
 * \brief           Copy data from input matrix to output matrix
 *
 * \param[in]       input: pointer to input matrix object
 * \param[out]      output: pointer to output matrix object
 */
static inline void matrixCopy(const matrix_t* input, matrix_t* output) { (void)memcpy(output->data, input->data, output->cols * output->rows * sizeof(float)); }

/**
 * \brief           Matrix addition
 *
 * \param[in]       lhs: pointer to left-hand side matrix object
 * \param[in]       rhs: pointer to right-hand side matrix object
 * \param[out]      result: pointer to result matrix object (can be the same as lhs)
 */
void matrixAdd(const matrix_t* lhs, const matrix_t* rhs, matrix_t* result);

/**
 * \brief           Matrix addition with scalar
 *
 * \param[in]       lhs: pointer to left-hand side matrix object
 * \param[in]       sc: scalar value
 * \param[out]      result: pointer to result matrix object (can be the same as lhs)
 */
void matrixAddScalar(const matrix_t* lhs, float sc, matrix_t* result);

/**
 * \brief           Matrix subtraction
 *
 * \param[in]       lhs: pointer to left-hand side matrix object
 * \param[in]       rhs: pointer to right-hand side matrix object
 * \param[out]      result: pointer to result matrix object (can be the same as lhs)
 */
void matrixSub(const matrix_t* lhs, const matrix_t* rhs, matrix_t* result);

/**
 * \brief           Matrix multiplication
 *
 * \param[in]       lhs: pointer to left-hand side matrix object
 * \param[in]       rhs: pointer to right-hand side matrix object
 * \param[out]      result: pointer to result matrix object
 */
void matrixMult(const matrix_t* lhs, const matrix_t* rhs, const matrix_t* result);

/**
 * \brief           Matrix multiplication with transposed left-hand side matrix
 *
 * \param[in]       lhs: pointer to left-hand side matrix object
 * \param[in]       rhs: pointer to right-hand side matrix object
 * \param[out]      result: pointer to result matrix object
 */
void matrixMult_lhsT(const matrix_t* lhs, const matrix_t* rhs, matrix_t* result);

/**
 * \brief           Matrix multiplication with transposed right-hand side matrix
 *
 * \param[in]       lhs: pointer to left-hand side matrix object
 * \param[in]       rhs: pointer to right-hand side matrix object
 * \param[out]      result: pointer to result matrix object
 */
void matrixMult_rhsT(const matrix_t* lhs, const matrix_t* rhs, matrix_t* result);

/**
 * \brief           Matrix multiplication with scalar
 *
 * \param[in]       lhs: pointer to left-hand side matrix object
 * \param[in]       sc: scalar value
 * \param[out]      result: pointer to result matrix object (can be the same as lhs)
 */
void matrixMultScalar(const matrix_t* lhs, float sc, matrix_t* result);

#ifdef ADVUTILS_USE_DYNAMIC_ALLOCATION
/**
 * \brief           Matrix inversion
 *
 * \param[in]       lhs: pointer to left-hand side matrix object
 * \param[out]      result: pointer to result matrix object
 *
 * \retval          UTILS_STATUS_SUCCESS if the inverse is computed
 * \retval          UTILS_STATUS_ERROR if the matrix is singular, or if the computed inverse is non-finite (NaN/Inf)
 */
utilsStatus_t matrixInversed(const matrix_t* lhs, matrix_t* result);

/**
 * \brief           Robust matrix inversion performed with LUP decomposition
 *
 * \param[in]       lhs: pointer to left-hand side matrix object
 * \param[out]      result: pointer to result matrix object
 *
 * \retval          UTILS_STATUS_SUCCESS if the inverse is computed
 * \retval          UTILS_STATUS_ERROR if the matrix is singular, or if the computed inverse is non-finite (NaN/Inf)
 */
utilsStatus_t matrixInversed_rob(const matrix_t* lhs, matrix_t* result);

/**
 * \brief           Matrix inversion for symmetric positive-definite matrices, performed with Cholesky decomposition
 *
 * \param[in]       lhs: pointer to left-hand side matrix object (must be symmetric positive-definite)
 * \param[out]      result: pointer to result matrix object; set to zeros if lhs is not positive-definite
 *
 * \retval          UTILS_STATUS_SUCCESS if the inverse is computed
 * \retval          UTILS_STATUS_ERROR if the matrix is not positive-definite, or if the computed inverse is non-finite (NaN/Inf)
 */
utilsStatus_t matrixInversed_SPD(const matrix_t* lhs, matrix_t* result);
#endif /* ADVUTILS_USE_DYNAMIC_ALLOCATION */

#ifdef ADVUTILS_USE_STATIC_ALLOCATION
/**
 * \brief           Matrix inversion with static allocation
 *
 * \param[in]       lhs: pointer to left-hand side matrix object
 * \param[out]      result: pointer to result matrix object
 *
 * \retval          UTILS_STATUS_SUCCESS if the inverse is computed
 * \retval          UTILS_STATUS_ERROR if the matrix is singular, or if the computed inverse is non-finite (NaN/Inf)
 */
utilsStatus_t matrixInversedStatic(const matrix_t* lhs, matrix_t* result);

/**
 * \brief           Robust matrix inversion performed with LUP decomposition and static allocation
 *
 * \param[in]       lhs: pointer to left-hand side matrix object
 * \param[out]      result: pointer to result matrix object
 *
 * \retval          UTILS_STATUS_SUCCESS if the inverse is computed
 * \retval          UTILS_STATUS_ERROR if the matrix is singular, or if the computed inverse is non-finite (NaN/Inf)
 */
utilsStatus_t matrixInversedStatic_rob(const matrix_t* lhs, matrix_t* result);

/**
 * \brief           Matrix inversion for symmetric positive-definite matrices, performed with Cholesky decomposition and static allocation
 *
 * \param[in]       lhs: pointer to left-hand side matrix object (must be symmetric positive-definite)
 * \param[out]      result: pointer to result matrix object; set to zeros if lhs is not positive-definite
 *
 * \retval          UTILS_STATUS_SUCCESS if the inverse is computed
 * \retval          UTILS_STATUS_ERROR if the matrix is not positive-definite, or if the computed inverse is non-finite (NaN/Inf)
 */
utilsStatus_t matrixInversedStatic_SPD(const matrix_t* lhs, matrix_t* result);
#endif /* ADVUTILS_USE_STATIC_ALLOCATION */

/**
 * \brief           Closed-form inversion of a 2x2 symmetric positive-definite matrix
 *
 * \param[in]       lhs: pointer to left-hand side matrix object [2 x 2] (only the lower triangle is read)
 * \param[out]      result: pointer to result matrix object [2 x 2]; it can be the same object as lhs (in place). Set to zeros on error
 *
 * \attention       Same acceptance as matrixInversed_SPD(): all leading principal minors must be positive. No scratch memory and no
 *                  square root, so it is available with both dynamic and static allocation
 *
 * \retval          UTILS_STATUS_SUCCESS if the inverse is computed
 * \retval          UTILS_STATUS_ERROR if the matrix is not positive-definite (also for NaN inputs), or if the computed inverse is non-finite (NaN/Inf)
 */
utilsStatus_t matrixInversed_SPD2x2(const matrix_t* lhs, matrix_t* result);

/**
 * \brief           Closed-form inversion of a 3x3 symmetric positive-definite matrix (adjugate / determinant)
 *
 * \param[in]       lhs: pointer to left-hand side matrix object [3 x 3] (only the lower triangle is read)
 * \param[out]      result: pointer to result matrix object [3 x 3]; it can be the same object as lhs (in place). Set to zeros on error
 *
 * \attention       Same acceptance as matrixInversed_SPD(): all leading principal minors must be positive. No scratch memory and no
 *                  square root, so it is available with both dynamic and static allocation
 *
 * \retval          UTILS_STATUS_SUCCESS if the inverse is computed
 * \retval          UTILS_STATUS_ERROR if the matrix is not positive-definite (also for NaN inputs), or if the computed inverse is non-finite (NaN/Inf)
 */
utilsStatus_t matrixInversed_SPD3x3(const matrix_t* lhs, matrix_t* result);

/**
 * \brief           Matrix transposition
 *
 * \param[in]       lhs: pointer to left-hand side matrix object
 * \param[out]      result: pointer to result matrix object
 */
void matrixTrans(matrix_t* lhs, matrix_t* result);

/**
 * \brief           Make a matrix symmetric
 *
 * \param[in]       lhs: pointer to left-hand side matrix object
 * \param[out]      result: pointer to result matrix object (can be the same as lhs)
 */
void matrixSymmetric(const matrix_t* lhs, matrix_t* result);

/**
 * \brief           Matrix normalization
 *
 * \param[in]       lhs: pointer to left-hand side matrix object
 * \param[out]      result: pointer to result matrix object (can be the same as lhs)
 */
void matrixNormalized(const matrix_t* lhs, matrix_t* result);

#ifdef ADVUTILS_USE_DYNAMIC_ALLOCATION
/**
 * \brief           Matrix Moore-Penrose pseudo-inverse
 *
 * \param[in]       lhs: pointer to left-hand side matrix object
 * \param[out]      result: pointer to result matrix object
 *
 * \retval          UTILS_STATUS_SUCCESS if the pseudo-inverse is computed
 * \retval          UTILS_STATUS_ERROR if the normal-equations system is singular, or if the computed pseudo-inverse is non-finite (NaN/Inf)
 */
utilsStatus_t matrixPseudoInv(matrix_t* lhs, matrix_t* result);
#endif /* ADVUTILS_USE_DYNAMIC_ALLOCATION */

#ifdef ADVUTILS_USE_STATIC_ALLOCATION
/**
 * \brief           Matrix Moore-Penrose pseudo-inverse with static allocation
 *
 * \param[in]       lhs: pointer to left-hand side matrix object
 * \param[out]      result: pointer to result matrix object
 *
 * \retval          UTILS_STATUS_SUCCESS if the pseudo-inverse is computed
 * \retval          UTILS_STATUS_ERROR if the normal-equations system is singular, or if the computed pseudo-inverse is non-finite (NaN/Inf)
 */
utilsStatus_t matrixPseudoInvStatic(matrix_t* lhs, matrix_t* result);
#endif /* ADVUTILS_USE_STATIC_ALLOCATION */

/**
 * \brief           Set a single element inside matrix
 *
 * \param[in]       matrix: pointer to matrix object
 * \param[in]       i: row
 * \param[in]       j: column
 * \param[in]       value: value
 */
static inline void matrixSet(matrix_t* matrix, uint8_t i, uint8_t j, float value) { ELEMP(matrix, i, j) = value; }

/**
 * \brief           Get a single element inside matrix
 *
 * \param[in]       matrix: pointer to matrix object
 * \param[in]       i: row
 * \param[in]       j: column
 *
 * \return          matrix element
 */
static inline float matrixGet(const matrix_t* matrix, uint8_t i, uint8_t j) { return ELEMP(matrix, i, j); }

#ifdef ADVUTILS_USE_DYNAMIC_ALLOCATION
/**
 * \brief           Calculate matrix determinant
 *
 * \param[in]       matrix: pointer to matrix object
 *
 * \return          determinant
 */
float matrixDet(const matrix_t* matrix);
#endif /* ADVUTILS_USE_DYNAMIC_ALLOCATION */

#ifdef ADVUTILS_USE_STATIC_ALLOCATION
/**
 * \brief           Calculate matrix determinant
 *
 * \param[in]       matrix: pointer to matrix object
 *
 * \return          determinant
 */
float matrixDetStatic(const matrix_t* matrix);
#endif /* ADVUTILS_USE_STATIC_ALLOCATION */

/**
 * \brief           Calculate matrix norm
 *
 * \param[in]       matrix: pointer to matrix object
 *
 * \return          norm
 */
float matrixNorm(const matrix_t* matrix);

#ifdef ADVUTILS_USE_DYNAMIC_ALLOCATION
/**
 * \brief           Delete matrix
 *
 * \param[in]       matrix: pointer to matrix object
 *
 * \retval          UTILS_STATUS_SUCCESS matrix data is deleted
 * \retval          UTILS_STATUS_ERROR data was already deleted
 */
utilsStatus_t matrixDelete(matrix_t* matrix);
#endif /* ADVUTILS_USE_DYNAMIC_ALLOCATION */

/** @} */

#ifdef __cplusplus
}
#endif

#endif /* ADVUTILS_MATRIX_H */
