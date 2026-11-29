/* lib/include/lib/err.h */

#ifndef LIB_ERR_H
#define LIB_ERR_H

/* Returned negated: -ERR_INVAL. */

#define ERR_INVAL   1
#define ERR_BUSY    2
#define ERR_TIMEOUT 3
#define ERR_NODEV   4
#define ERR_IO      5
#define ERR_NOSYS   6

/* Called by BSP_ASSERT() on a programmer error; records file and line, then halts. */
__attribute__((noreturn)) void bsp_assert_fail(const char *file, int line);

#ifdef CONFIG_ASSERT
#define BSP_ASSERT(cond)                         \
    do                                           \
    {                                            \
        if (!(cond))                             \
        {                                        \
            bsp_assert_fail(__FILE__, __LINE__); \
        }                                        \
    } while (0)
#else
#define BSP_ASSERT(cond) ((void)0)
#endif

#endif /* LIB_ERR_H */
