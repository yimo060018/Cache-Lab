/*
 * mul.c - Matrix multiply C = A * B
 *
 * Each multiply function must have a prototype of the form:
 * void mul(int M, int N, int A[N][M], int B[M][N], int C[N][N]);
 *
 * A multiply function is evaluated by counting the number of misses
 * on a 1KB direct mapped cache with a block size of 32 bytes.
 */
#include <stdio.h>
#include "cachelab.h"

int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N]);

/*
 * mul_submit - This is the solution multiply function that you will be
 *     graded on for Part C of the assignment. Do not change the
 *     description string "Multiply submission", as the driver searches
 *     for that string to identify the multiply function to be graded.
 *     C starts out holding garbage, so every element of C must be written.
 */
char mul_submit_desc[] = "Multiply submission";
void mul_submit(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int ii, jj, kk, i, j, k, m;
    int b[8];
    int a, tmp;

    /*
     * Compute D = C^T = B^T * A^T first, then transpose C in place.
     * Writing D[j][i] instead of C[i][j] moves the output tile to the
     * set indexed by the i block. A, B and D then live in three
     * different set groups, so an 8x8x8 tile needs only 24 lines and
     * fits the 32-set direct-mapped cache without conflict misses.
     */
    for (j = 0; j < N; j++)
        for (i = 0; i < N; i++)
            C[j][i] = 0;

    for (ii = 0; ii < N; ii += 8) {
        for (jj = 0; jj < N; jj += 8) {
            for (kk = 3; kk >= 0; kk--) {
                for (k = kk * 8; k < kk * 8 + 8; k++) {
                    for (m = 0; m < 8; m++)
                        b[m] = B[k][jj + m];
                    for (i = ii; i < ii + 8; i++) {
                        a = A[i][k];
                        for (m = 0; m < 8; m++)
                            C[jj + m][i] += a * b[m];
                    }
                }
            }
        }
    }

    /* In-place transpose of the 32x32 result, one 8x8 block at a time. */
    for (i = 0; i < N; i += 8) {
        for (j = i; j < N; j += 8) {
            if (i == j) {
                for (k = 0; k < 8; k++) {
                    for (m = k + 1; m < 8; m++) {
                        tmp = C[i + k][i + m];
                        C[i + k][i + m] = C[i + m][i + k];
                        C[i + m][i + k] = tmp;
                    }
                }
            } else {
                for (k = 0; k < 8; k++) {
                    for (m = 0; m < 8; m++) {
                        tmp = C[i + k][j + m];
                        C[i + k][j + m] = C[j + m][i + k];
                        C[j + m][i + k] = tmp;
                    }
                }
            }
        }
    }
}

/*
 * mul - A simple baseline multiply function, not optimized for the cache.
 */
char mul_desc[] = "Simple i-j-k multiply";
void mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, tmp;

    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            tmp = 0;
            for (k = 0; k < M; k++)
                tmp += A[i][k] * B[k][j];
            C[i][j] = tmp;
        }
    }
}

/*
 * registerFunctions - This function registers your multiply functions
 *     with the driver. At runtime, the driver will evaluate each of the
 *     registered functions and summarize their performance. This is a
 *     handy way to experiment with different multiply strategies.
 */
void registerFunctions()
{
    /* Register your solution function */
    registerMulFunction(mul_submit, mul_submit_desc);

    /* Register any additional multiply functions */
    registerMulFunction(mul, mul_desc);
}

/*
 * is_mul - This helper function checks if C is the product of A and B.
 *     You can check the correctness of your multiply by calling it
 *     before returning from the multiply function.
 */
int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, num;

    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            num = 0;
            for (k = 0; k < M; k++)
                num += A[i][k] * B[k][j];
            if (num != C[i][j])
                return 0;
        }
    }
    return 1;
}
