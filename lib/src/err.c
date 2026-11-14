/* lib/src/err.c */

#include "lib/err.h"

/* Kept in RAM so the debugger can show where the failed assertion is. */
static const char *volatile g_assert_file;
static volatile int g_assert_line;

void bsp_assert_fail(const char *file, int line)
{
    g_assert_file = file;
    g_assert_line = line;

    for (;;)
    {
    }
}
