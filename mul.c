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
    int c00, c01, c02, c03, c10, c11, c12, c13;
    int c20, c21, c22, c23, c30, c31, c32, c33;

    // 每次计算 4×4 个输出，并将部分和保存在局部变量中
    for (int i = 0; i < N; i += 4)
        for (int j = 0; j < N; j += 4)
        {
            c00 = c01 = c02 = c03 = c10 = c11 = c12 = c13 = c20 = c21 = c22 = c23 = c30 = c31 = c32 = c33 = 0;

            // 遍历归约维度，让每组 A、B 数据参与多个乘积
            for (int k = 0; k < M; k++)
            {
                c00 += A[i][k] * B[k][j];
                c01 += A[i][k] * B[k][j + 1];
                c02 += A[i][k] * B[k][j + 2];
                c03 += A[i][k] * B[k][j + 3];
                c10 += A[i + 1][k] * B[k][j];
                c11 += A[i + 1][k] * B[k][j + 1];
                c12 += A[i + 1][k] * B[k][j + 2];
                c13 += A[i + 1][k] * B[k][j + 3];
                c20 += A[i + 2][k] * B[k][j];
                c21 += A[i + 2][k] * B[k][j + 1];
                c22 += A[i + 2][k] * B[k][j + 2];
                c23 += A[i + 2][k] * B[k][j + 3];
                c30 += A[i + 3][k] * B[k][j];
                c31 += A[i + 3][k] * B[k][j + 1];
                c32 += A[i + 3][k] * B[k][j + 2];
                c33 += A[i + 3][k] * B[k][j + 3];
            }

            // 完成归约后一次写回 4×4 输出块
            C[i][j] = c00;
            C[i][j + 1] = c01;
            C[i][j + 2] = c02;
            C[i][j + 3] = c03;
            C[i + 1][j] = c10;
            C[i + 1][j + 1] = c11;
            C[i + 1][j + 2] = c12;
            C[i + 1][j + 3] = c13;
            C[i + 2][j] = c20;
            C[i + 2][j + 1] = c21;
            C[i + 2][j + 2] = c22;
            C[i + 2][j + 3] = c23;
            C[i + 3][j] = c30;
            C[i + 3][j + 1] = c31;
            C[i + 3][j + 2] = c32;
            C[i + 3][j + 3] = c33;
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
