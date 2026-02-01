/**
 * @file example_usage.c
 * @brief MPFS250T 时钟配置使用示例
 * 
 * 本文件展示如何在应用程序中配置和查询系统时钟
 */

#include <stdio.h>
#include "mpfs_clock_config.h"

/*------------------------------------------------------------------------------
 * 示例 1: 基本时钟信息查询
 */
void example_query_clock_info(void)
{
    printf("=== MPFS250T 时钟信息 ===\n");
    
    /* 获取各种时钟频率 */
    uint64_t cpu_freq = mss_get_clk_freq(MSS_CLK_CPU);
    uint64_t axi_freq = mss_get_clk_freq(MSS_CLK_AXI);
    uint64_t ahb_freq = mss_get_clk_freq(MSS_CLK_AHB);
    uint64_t rtc_freq = mss_get_clk_freq(MSS_CLK_RTC);
    
    printf("CPU 频率:  %lu MHz\n", (unsigned long)(cpu_freq / 1000000));
    printf("AXI 频率:  %lu MHz\n", (unsigned long)(axi_freq / 1000000));
    printf("AHB 频率:  %lu MHz\n", (unsigned long)(ahb_freq / 1000000));
    printf("RTC 频率:  %lu MHz\n", (unsigned long)(rtc_freq / 1000000));
    
    /* 检查 PLL 状态 */
    if (mss_pll_is_locked()) {
        printf("MSS PLL 状态: 已锁定\n");
    } else {
        printf("MSS PLL 状态: 未锁定 (警告!)\n");
    }
}

/*------------------------------------------------------------------------------
 * 示例 2: 时钟模式切换（低功耗 / 正常 / 高性能）
 */
void example_clock_mode_switching(void)
{
    printf("\n=== 时钟模式切换示例 ===\n");
    
    /* 查询当前模式 */
    clk_mode_t current_mode = mss_get_clock_mode();
    printf("当前时钟模式: %d\n", current_mode);
    
    /* 切换到低功耗模式 */
    printf("切换到低功耗模式...\n");
    if (mss_set_clock_mode(CLK_MODE_LOW_POWER) == 0) {
        printf("低功耗模式设置成功\n");
        printf("CPU 频率: %lu MHz\n", 
               (unsigned long)(mss_get_clk_freq(MSS_CLK_CPU) / 1000000));
    }
    
    /* 模拟低功耗运行一段时间 */
    /* ... 执行一些任务 ... */
    
    /* 切换回正常模式 */
    printf("切换到正常模式...\n");
    if (mss_set_clock_mode(CLK_MODE_NORMAL) == 0) {
        printf("正常模式设置成功\n");
        printf("CPU 频率: %lu MHz\n", 
               (unsigned long)(mss_get_clk_freq(MSS_CLK_CPU) / 1000000));
    }
}

/*------------------------------------------------------------------------------
 * 示例 3: Fabric PLL 动态重配置
 */
#ifdef ENABLE_FABRIC_PLL_RECONFIG
void example_fabric_pll_reconfig(void)
{
    printf("\n=== Fabric PLL 动态重配置示例 ===\n");
    
    pll_config_t config;
    
    /* 计算 PLL 参数：从 125MHz 参考时钟生成 200MHz 输出 */
    int32_t result = fabric_pll_calc_params(125000000, 200000000, &config);
    
    if (result == 0) {
        printf("计算的 PLL 参数:\n");
        printf("  参考时钟: %lu Hz\n", (unsigned long)config.refclk_freq);
        printf("  乘法因子: %lu\n", (unsigned long)config.pll_mult);
        printf("  除法因子: %lu\n", (unsigned long)config.pll_div);
        printf("  目标频率: %lu Hz\n", (unsigned long)config.output_freq);
        
        /* 应用配置 */
        printf("正在重配置 Fabric PLL...\n");
        result = fabric_pll_reconfigure(&config);
        
        if (result == 0) {
            printf("Fabric PLL 重配置成功!\n");
        } else {
            printf("Fabric PLL 重配置失败: %ld\n", (long)result);
        }
    } else {
        printf("无法计算有效的 PLL 参数\n");
    }
}
#endif

/*------------------------------------------------------------------------------
 * 示例 4: 外设时钟控制
 */

/* 外设时钟掩码定义（示例值，实际值参考 TRM） */
#define PERIPH_MASK_MMUART0     (1U << 0)
#define PERIPH_MASK_MMUART1     (1U << 1)
#define PERIPH_MASK_MMUART2     (1U << 2)
#define PERIPH_MASK_MMUART3     (1U << 3)
#define PERIPH_MASK_MMUART4     (1U << 4)
#define PERIPH_MASK_SPI0        (1U << 5)
#define PERIPH_MASK_SPI1        (1U << 6)
#define PERIPH_MASK_I2C0        (1U << 7)
#define PERIPH_MASK_I2C1        (1U << 8)
#define PERIPH_MASK_CAN0        (1U << 9)
#define PERIPH_MASK_CAN1        (1U << 10)
#define PERIPH_MASK_MAC0        (1U << 11)
#define PERIPH_MASK_MAC1        (1U << 12)
#define PERIPH_MASK_USB         (1U << 13)
#define PERIPH_MASK_MMC         (1U << 14)
#define PERIPH_MASK_GPIO0       (1U << 15)
#define PERIPH_MASK_GPIO1       (1U << 16)
#define PERIPH_MASK_GPIO2       (1U << 17)

void example_peripheral_clock_control(void)
{
    printf("\n=== 外设时钟控制示例 ===\n");
    
    /* 使能 UART0 和 SPI0 时钟 */
    printf("使能 UART0 和 SPI0 时钟...\n");
    mss_clock_enable_peripheral(PERIPH_MASK_MMUART0 | PERIPH_MASK_SPI0);
    
    /* 禁用未使用的外设时钟以节省功耗 */
    printf("禁用 CAN0/CAN1 时钟以节省功耗...\n");
    mss_clock_disable_peripheral(PERIPH_MASK_CAN0 | PERIPH_MASK_CAN1);
    
    printf("外设时钟配置完成\n");
}

/*------------------------------------------------------------------------------
 * 主函数
 */
int main(void)
{
    printf("MPFS250T 时钟配置示例程序\n");
    printf("============================\n\n");
    
    /* 初始化时钟子系统 */
    if (mss_clock_init() != 0) {
        printf("错误: 时钟初始化失败!\n");
        return -1;
    }
    
    /* 运行各个示例 */
    example_query_clock_info();
    example_clock_mode_switching();
    example_peripheral_clock_control();
    
#ifdef ENABLE_FABRIC_PLL_RECONFIG
    example_fabric_pll_reconfig();
#endif
    
    printf("\n示例程序执行完毕\n");
    return 0;
}
