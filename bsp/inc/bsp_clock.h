/*!
 * @file    bsp_clock.h
 * @brief   系统时钟配置头文件
 * @details 声明系统时钟初始化接口。
 *
 * @author  胡泽斐
 * @version V0.1.0
 * @date    2026-11-24
 */

#ifndef BSP_CLOCK_H
#define BSP_CLOCK_H

/*!
 * @brief      初始化系统时钟
 * @details    将系统时钟源切换为外部8MHz晶振(HXTAL)，
 *             通过PLL倍频至120MHz，并配置AHB/APB总线分频。
 * @param[in]  none
 * @param[out] none
 * @return     无
 */
void bsp_clock_init(void);

#endif /* BSP_CLOCK_H */
