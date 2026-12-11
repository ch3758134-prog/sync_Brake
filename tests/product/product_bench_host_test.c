/**
 * @file product_bench_host_test.c
 * @brief 集成入口回归：真实路径状态、RAM参数、模拟场景隔离。
 */

#include "product_bench.h"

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
    assert(ProductBench_Init());
    Acceleration_State acceleration = {0};
    acceleration.quality = ACCELERATION_VALID;
    acceleration.filtered_mg[0] = 123;
    acceleration.read_ms = 10U;
    ProductBench_Run(&acceleration, false, true, 10U);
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
    ProductBench_RunStorage(20U, false);
    assert(ProductBench_Model().parameter_pending);
    ProductBench_RunStorage(20U, true);
    assert(strstr(last_log, "AUTO SAVE OK") != NULL);
    assert(!ProductBench_Model().parameter_pending);
    request.type = LCD_UI_REQUEST_LEVEL;
    request.value = 8U;
    assert(ProductBench_Apply(&request, 21U));
    assert(ProductBench_Model().level == 8U);
    ProductBench_RunStorage(520U, true);
    assert(ProductBench_Model().parameter_pending);
    ProductBench_RunStorage(521U, true);
    assert(!ProductBench_Model().parameter_pending);

    ProductBench_TestScenario();
    assert(strstr(last_log, "[SIM ONLY] PASS") != NULL);
    assert(ProductBench_Model().weight_index == 2U);
    ProductBench_SelectAxis(0U, -1);
    ProductBench_Run(&acceleration, false, true, 30U);
    ProductBench_Report();
    assert(strstr(last_log, "REQ=00000 AX=-X PROJ=-00123") != NULL);

    acceleration.quality = ACCELERATION_FAULT;
    ProductBench_Run(&acceleration, true, true, 40U);
    assert(ProductBench_Model().status == LCD_UI_FAULT);
    assert(!ProductBench_Apply(&request, 40U));
    ProductBench_Report();
    assert(strstr(last_log, "STATE=5 F=08 REQ=00000 AX=-X PROJ=------") != NULL);

    assert(ProductBench_Init());
    assert(ProductBench_Model().status == LCD_UI_UNCONFIGURED);
    assert(!ProductBench_Model().parameter_pending);
    puts("PASS: product bench integration");
    return 0;
}
