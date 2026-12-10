/*
 * csim.c - Cache Lab Part A.
 *
 * Complete access_cache() so the simulator matches the supplied csim-ref.
 *     ./csim [-hv] -s <s> -E <E> -b <b> -t <tracefile>
 *
 * The cache has S = 2^s sets, E lines per set and B = 2^b byte blocks.
 * Replacement is LRU. Assume each access stays within one block.
 * The template parses arguments, allocates and frees the cache, and reads
 * the trace. Replay skips instruction loads (I) and treats a modify (M)
 * as two accesses to the same address. printSummary() prints the totals
 * and writes them to .csim_results.
 */

#include <errno.h>
#include <getopt.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "cachelab.h"

typedef struct {
    int valid;
    uint64_t tag;
    uint64_t last_used;   /* larger means more recently used */
} line_t;

static int s = -1, E = -1, b = -1, verbose = 0;
/* Set i occupies E consecutive lines starting at cache[(size_t)i * E]. */
static line_t *cache = NULL;
static uint64_t tick = 0;
static int hits = 0, misses = 0, evictions = 0;

/* usage - print the help message */
static void usage(const char *prog)
{
    printf("Usage: %s [-hv] -s <num> -E <num> -b <num> -t <file>\n", prog);
    printf("Options:\n");
    printf("  -h         Print this help message.\n");
    printf("  -v         Optional verbose flag.\n");
    printf("  -s <num>   Number of set index bits.\n");
    printf("  -E <num>   Number of lines per set.\n");
    printf("  -b <num>   Number of block offset bits.\n");
    printf("  -t <file>  Trace file.\n");
    printf("\nExamples:\n");
    printf("  linux>  %s -s 4 -E 1 -b 4 -t traces/yi.trace\n", prog);
    printf("  linux>  %s -v -s 8 -E 2 -b 4 -t traces/yi.trace\n", prog);
}

/*
 * TODO: Simulate one data access at addr.
 * Extract the set index and tag, then update the cache state and counters
 * for a hit, a miss, or a miss with an LRU eviction. An eviction also counts
 * as a miss. Handle s == 0 and s + b == 64 without shifting by 64 bits.
 * If verbose is set, append " hit", " miss", or " miss eviction" without
 * a newline. replay() prints the trace entry and the trailing newline.
 */
static void access_cache(uint64_t addr)
{
    uint64_t block = 0, setid, tag;
    line_t *set;
    int i, empty = -1, old = 0;

    // 分两步右移提取标记，避免 b + s 等于 64 时一次右移 64 位
    // b 等于 64 时所有地址都属于同一块，块号保持为 0
    if (b < 64)
        block = addr >> b;
    // 取块号的低 s 位作为组索引，s 等于 0 时组索引为 0
    setid = block & (((uint64_t)1 << s) - 1);
    tag = block >> s;
    set = cache + (size_t)setid * E;

    // 每次访存推进时间戳，值越大表示越近访问
    tick++;
    for (i = 0; i < E; i++)
    {
        // 有效行的标记相同即为命中，更新计数和最近访问时间后返回
        if (set[i].valid && set[i].tag == tag)
        {
            hits++;
            set[i].last_used = tick;
            if (verbose)
                printf(" hit");
            return;
        }
        // 记下第一个空行，并记录时间戳最小的候选替换行
        if (!set[i].valid && empty == -1)
            empty = i;
        if (set[i].last_used < set[old].last_used)
            old = i;
    }

    // 每次未命中都计一次缺失，只有组满时才替换并增加替换计数
    // 详细模式只追加带前导空格的状态，行末换行由 replay 输出
    misses++;
    if (empty != -1)
    {
        old = empty;
        if (verbose)
            printf(" miss");
    }
    else
    {
        evictions++;
        if (verbose)
            printf(" miss eviction");
    }

    // 将新块装入选中的行，设置有效位、标记和最近访问时间
    set[old].valid = 1;
    set[old].tag = tag;
    set[old].last_used = tick;
}

/* replay - run every data access in the trace through the cache */
static void replay(FILE *fp)
{
    char line[256];
    char op;
    unsigned long long addr;
    int size;

    while (fgets(line, sizeof(line), fp) != NULL) {
        if (sscanf(line, " %c %llx,%d", &op, &addr, &size) != 3)
            continue;
        if (op != 'L' && op != 'S' && op != 'M')
            continue;
        if (verbose)
            printf("%c %llx,%d", op, addr, size);
        access_cache((uint64_t)addr);
        if (op == 'M')
            access_cache((uint64_t)addr);
        if (verbose)
            printf("\n");
    }
}

static int parse_number(const char *text, int option, int minimum)
{
    char *end;
    errno = 0;
    long value = strtol(text, &end, 10);
    if (errno == ERANGE || end == text || *end != '\0' ||
        value < minimum || value > INT_MAX) {
        fprintf(stderr, "Invalid numeric argument for -%c: %s\n", option, text);
        exit(EXIT_FAILURE);
    }
    return (int)value;
}

int main(int argc, char *argv[])
{
    int opt;
    char *tracefile = NULL;
    FILE *fp;

    while ((opt = getopt(argc, argv, "hvs:E:b:t:")) != -1) {
        switch (opt) {
        case 'h':
            usage(argv[0]);
            return 0;
        case 'v':
            verbose = 1;
            break;
        case 's':
            s = parse_number(optarg, opt, 0);
            break;
        case 'E':
            E = parse_number(optarg, opt, 1);
            break;
        case 'b':
            b = parse_number(optarg, opt, 0);
            break;
        case 't':
            tracefile = optarg;
            break;
        default:
            usage(argv[0]);
            return 1;
        }
    }

    if (s < 0 || E <= 0 || b < 0 || tracefile == NULL) {
        printf("%s: Missing required command line argument\n", argv[0]);
        usage(argv[0]);
        return 1;
    }
    if (s > 30 || b > 64 - s) {
        printf("%s: Cache parameters out of range\n", argv[0]);
        return 1;
    }

    cache = calloc((size_t)1 << s, (size_t)E * sizeof(line_t));
    if (cache == NULL) {
        perror("calloc");
        return 1;
    }

    fp = fopen(tracefile, "r");
    if (fp == NULL) {
        perror(tracefile);
        free(cache);
        return 1;
    }
    replay(fp);
    int read_failed = ferror(fp);
    if (read_failed)
        perror(tracefile);
    fclose(fp);
    free(cache);
    if (read_failed)
        return 1;

    printSummary(hits, misses, evictions);
    return 0;
}
