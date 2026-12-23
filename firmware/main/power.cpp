// C entry point for the Waveshare AXP2101 setup (C++ code in components/axpPower).
#include "axp_prot.h"
#include "i2c_bsp.h"

extern "C" void power_init(void)
{
    i2c_master_Init();
    axp_i2c_prot_init();
    axp_cmd_init();   // rails for the SD card and the panel, PWR button timings
}
