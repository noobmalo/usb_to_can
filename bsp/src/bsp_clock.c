/*!
 * @file    bsp_clock.c
 * @brief   系统时钟配置源文件
 * @details 基于外部8MHz晶振，通过PREDV0 2分频后，再经PLL 30倍频将系统时钟配置为120MHz。
 *
 * @author  胡泽斐
 * @version V0.1.0
 * @date    2026-11-24
 */

#include "gd32c11x.h"
#include "bsp_clock.h"

void bsp_clock_init(void)
{
    /* 1. 使能外部高速晶振 HXTAL (8MHz) */
    rcu_osci_on(RCU_HXTAL);
    if (ERROR == rcu_osci_stab_wait(RCU_HXTAL)) {
        while (1) {}
    }

    /* 2. 配置 PREDV0：将 HXTAL (8MHz) 进行 2 分频，得到 4MHz */
    rcu_predv0_config(RCU_PREDV0SRC_HXTAL_IRC48M, RCU_PREDV0_DIV2);

    /* 3. 配置 PLL：选择 HXTAL 源，倍频系数设为 30 (4MHz * 30 = 120MHz) */
    rcu_pll_config(RCU_PLLSRC_HXTAL_IRC48M, RCU_PLL_MUL30);

    /* 4. 使能 PLL */
    rcu_osci_on(RCU_PLL_CK);
    if (ERROR == rcu_osci_stab_wait(RCU_PLL_CK)) {
        while (1) {}
    }

    /* 5. 配置 AHB / APB 总线分频 */
    rcu_ahb_clock_config(RCU_AHB_CKSYS_DIV1);      /* AHB 时钟 = 120MHz */
    rcu_apb2_clock_config(RCU_APB2_CKAHB_DIV1);    /* APB2 时钟 = 120MHz */
    
    /* ★ 修改点：APB1 最高频率 60MHz，必须二分频 ★ */
    rcu_apb1_clock_config(RCU_APB1_CKAHB_DIV2);    /* APB1 时钟 = 60MHz */

    /* 6. 切换系统时钟源为 PLL */
    rcu_system_clock_source_config(RCU_CKSYSSRC_PLL);
    while (RCU_SCSS_PLL != rcu_system_clock_source_get()) {}

    /* 7. 配置 USB 时钟分频：120MHz / 2.5 = 48MHz */
    rcu_usb_clock_config(RCU_CKUSB_CKPLL_DIV2_5);
		
    /* 8. 更新系统全局时钟变量 */
    SystemCoreClockUpdate();
}