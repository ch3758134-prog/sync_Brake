/**
 * @file motion_replay_host_test.c
 * @brief Host 与实板共用场景回归入口。
 */

#include "motion_replay.h"

#include <stdio.h>

int main(void)
{
    const uint32_t failures = MotionReplay_Run();

    if (failures != 0U)
    {
        printf("FAIL: motion replay mask=%lu\n", (unsigned long)failures);
        return 1;
    }

    puts("PASS: motion replay");
    return 0;
}
