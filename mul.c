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
    int c00, c01, c02, c03, c10, c11, c12, c13, c20, c21, c22, c23, a, b, c, v;

    // 固定三行输出，沿列方向依次计算四列宽的输出块
    for (int i = 0; i < N; i += 3)
        for (int j = 0; j < N; j += 4)
        {
            // 每个输出从零开始累加，避免读取 C 的随机初值
            c00 = c01 = c02 = c03 = c10 = c11 = c12 = c13 = c20 = c21 = c22 = c23 = 0;

            for (int k = 0; k < M; k++)
            {
                // 暂存同一 k 对应的三个 A 元素，供当前块的各列复用
                a = A[i][k];
                b = c = 0;
                if (i + 1 < N)
                    b = A[i + 1][k];
                if (i + 2 < N)
                    c = A[i + 2][k];

                // 每次读取一个 B 元素，立即累加到同一列的三个部分和
                v = B[k][j];
                c00 += a * v;
                c10 += b * v;
                c20 += c * v;
                if (j + 1 < N)
                {
                    v = B[k][j + 1];
                    c01 += a * v;
                    c11 += b * v;
                    c21 += c * v;
                }
                if (j + 2 < N)
                {
                    v = B[k][j + 2];
                    c02 += a * v;
                    c12 += b * v;
                    c22 += c * v;
                }
                if (j + 3 < N)
                {
                    v = B[k][j + 3];
                    c03 += a * v;
                    c13 += b * v;
                    c23 += c * v;
                }
            }

            // 完成整个 k 维度的累加后按行写回，只写入矩阵范围内的元素
            C[i][j] = c00;
            if (j + 1 < N)
                C[i][j + 1] = c01;
            if (j + 2 < N)
                C[i][j + 2] = c02;
            if (j + 3 < N)
                C[i][j + 3] = c03;
            if (i + 1 < N)
            {
                C[i + 1][j] = c10;
                if (j + 1 < N)
                    C[i + 1][j + 1] = c11;
                if (j + 2 < N)
                    C[i + 1][j + 2] = c12;
                if (j + 3 < N)
                    C[i + 1][j + 3] = c13;
            }
            if (i + 2 < N)
            {
                C[i + 2][j] = c20;
                if (j + 1 < N)
                    C[i + 2][j + 1] = c21;
                if (j + 2 < N)
                    C[i + 2][j + 2] = c22;
                if (j + 3 < N)
                    C[i + 2][j + 3] = c23;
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
