/**
 * @file product_bench_host_test.c
 * @brief 集成入口回归：真实路径状态、RAM参数、模拟场景隔离。
 */

#include "product_bench.h"
#include "candidate_bench.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static char last_log[160];

void Validation_Log(const char *text)
{
    const size_t size = strlen(text);
    assert(size < sizeof(last_log));
    memcpy(last_log, text, size + 1U);
}

int main(void)
{
    CandidateBench_State candidate = {0};
    for (uint8_t w = 1U; w <= 6U; ++w)
    {
        uint16_t previous = 0U;

        for (uint8_t l = 1U; l <= 10U; ++l)
        {
            const BrakeParameter_Value v = {w, l};
            assert(CandidateBench_Start(&candidate, v, false, 0U));
            assert(!CandidateBench_Start(&candidate, v, false, 0U));

            for (uint32_t tick = 10U; tick <= 7000U; tick += 10U)
            {
                CandidateBench_Run(&candidate, tick);
            }

            assert(candidate.status == CANDIDATE_BENCH_DONE && candidate.failures == 0U);
            assert(candidate.cycle.control.request == 0U && candidate.active_steps == 399U);
            assert(candidate.peak >= previous);
            previous = candidate.peak;
        }
    }

    const BrakeParameter_Value v = {3U, 5U};
    assert(CandidateBench_Start(&candidate, v, true, 0U));

    for (uint32_t tick = 10U; tick <= 7000U; tick += 10U)
    {
        CandidateBench_Run(&candidate, tick);
    }

    assert(candidate.status == CANDIDATE_BENCH_DONE && candidate.failures == 0U);
    assert(candidate.active_steps == 149U && candidate.fault_steps == 50U);
    assert(CandidateBench_Start(&candidate, v, false, 0U));
    CandidateBench_Run(&candidate, 50U);
    assert(candidate.status == CANDIDATE_BENCH_ABORTED && candidate.cycle.control.request == 0U);
    assert(CandidateBench_Start(&candidate, v, false, 0U));
    CandidateBench_Cancel(&candidate);
    assert(candidate.status == CANDIDATE_BENCH_ABORTED && candidate.cycle.control.request == 0U);

    assert(ProductBench_Init());
    Acceleration_State acceleration = {0};
    acceleration.quality = ACCELERATION_VALID;
    acceleration.filtered_mg[0] = 123;
    acceleration.read_ms = 10U;
    assert(ProductBench_Run(&acceleration, false, true, 10U));
    assert(!ProductBench_Run(&acceleration, false, true, 11U));
    assert(!ProductBench_StorageDue(11U));
    LcdUi_Model model = ProductBench_Model();
    assert(model.status == LCD_UI_UNCONFIGURED && model.level == 5U);
    ProductBench_Report();
    assert(strstr(last_log, "W=0 L=05 STATE=1 F=00 REQ=00000 AX=+X PROJ=+00123 BRK/I/V=NA") != NULL);

    LcdUi_Request request = {LCD_UI_REQUEST_WEIGHT, 2U};
    assert(ProductBench_Apply(&request, 10U));
    ProductBench_Run(&acceleration, false, true, 20U);
    model = ProductBench_Model();
    assert(model.status == LCD_UI_BENCH && model.weight_index == 2U);
    ProductBench_Report();
    assert(strstr(last_log, "W=3 L=05 STATE=2 F=00 REQ=00000") != NULL);

    assert(ProductBench_Model().parameter_pending);
    assert(ProductBench_StorageDue(20U));
    ProductBench_RunStorage(20U, false);
    assert(ProductBench_Model().parameter_pending);
    ProductBench_RunStorage(20U, true);
    assert(strstr(last_log, "AUTO SAVE OK") != NULL);
    assert(!ProductBench_Model().parameter_pending);
    request.type = LCD_UI_REQUEST_LEVEL;
    request.value = 8U;
    assert(ProductBench_Apply(&request, 21U));
    assert(ProductBench_Model().level == 8U);
    assert(!ProductBench_StorageDue(520U));
    assert(ProductBench_StorageDue(521U));
    ProductBench_RunStorage(520U, true);
    assert(ProductBench_Model().parameter_pending);
    ProductBench_RunStorage(521U, true);
    assert(!ProductBench_Model().parameter_pending && !ProductBench_StorageDue(521U));

    ProductBench_StartCandidate(false, 521U);
    assert(strstr(last_log, "[R08 SIM] START NORMAL") != NULL);
    ProductBench_StartCandidate(false, 521U);
    assert(strstr(last_log, "BUSY") != NULL);
    acceleration.read_ms = 531U;
    ProductBench_Run(&acceleration, false, true, 531U);
    assert(ProductBench_Model().level == 8U);
    ProductBench_Report();
    assert(strstr(last_log, "REQ=00000") != NULL);
    ProductBench_CancelCandidate();
    assert(strstr(last_log, "S=3") != NULL && strstr(last_log, "REQ=00000") != NULL);
    ProductBench_CancelCandidate();
    assert(strstr(last_log, "NOT RUNNING") != NULL);
    ProductBench_TestScenario();
    assert(strstr(last_log, "[SIM ONLY] PASS") != NULL);
    assert(ProductBench_Model().weight_index == 2U);
    ProductBench_SelectAxis(0U, -1);
    acceleration.read_ms = 541U;
    ProductBench_Run(&acceleration, false, true, 541U);
    ProductBench_Report();
    assert(strstr(last_log, "REQ=00000 AX=-X PROJ=-00123") != NULL);

    acceleration.quality = ACCELERATION_FAULT;
    ProductBench_Run(&acceleration, true, true, 551U);
    assert(ProductBench_Model().status == LCD_UI_FAULT);
    assert(!ProductBench_Apply(&request, 551U));
    ProductBench_Report();
    assert(strstr(last_log, "STATE=5 F=08 REQ=00000 AX=-X PROJ=------") != NULL);

    assert(ProductBench_Init());
    assert(ProductBench_Model().status == LCD_UI_UNCONFIGURED);
    assert(!ProductBench_Model().parameter_pending);
    puts("PASS: product bench integration");
    return 0;
}
