/**
 * @file sim_host_main.c
 * @brief 主机端同协议C算法进程；stdin/stdout仅二进制帧。
 */

#include "sim_link.h"

#include <stdio.h>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

int main(void)
{
#ifdef _WIN32
    (void)_setmode(_fileno(stdin), _O_BINARY);
    (void)_setmode(_fileno(stdout), _O_BINARY);
#endif

    SimLink_State state;
    SimLink_Reset(&state);
    uint8_t input[SIM_INPUT_BYTES];
    uint8_t output[SIM_OUTPUT_BYTES];

    while (fread(input, 1U, sizeof(input), stdin) == sizeof(input))
    {
        SimLink_Process(&state, input, output);

        if ((fwrite(output, 1U, sizeof(output), stdout) != sizeof(output)) || (fflush(stdout) != 0))
        {
            return 1;
        }
    }

    return ferror(stdin) ? 1 : 0;
}
