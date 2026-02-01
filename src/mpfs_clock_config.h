/**
 * @file mpfs_clock_config.h
 * @brief MPFS250T 时钟配置头文件
 * 
 * 本文件提供 PolarFire SoC 时钟配置相关的定义和函数声明
 */

#ifndef MPFS_CLOCK_CONFIG_H
#define MPFS_CLOCK_CONFIG_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*------------------------------------------------------------------------------
 * 系统寄存器基地址定义
 */
#define MSS_SYSREG_BASE             0x20002000UL
#define MSS_SCB_BASE                0x37020000UL

/*------------------------------------------------------------------------------
 * 时钟配置寄存器偏移
 */
#define SYSREG_CLOCK_CONFIG_CR      (MSS_SYSREG_BASE + 0x08)
#define SYSREG_RTC_CLOCK_CR         (MSS_SYSREG_BASE + 0x0C)
#define SYSREG_SOFT_RESET_CR        (MSS_SYSREG_BASE + 0x10)
#define SYSREG_SUBBLK_CLOCK_CR      (MSS_SYSREG_BASE + 0x14)

/*------------------------------------------------------------------------------
 * PLL 状态位定义
 */
#define MSS_PLL_LOCKED              (1U << 0)
#define MSS_PLL_LOCK_LOST           (1U << 1)

/*------------------------------------------------------------------------------
 * 时钟类型枚举
 */
typedef enum {
    MSS_CLK_CPU = 0,        /**< CPU 核心时钟 */
    MSS_CLK_AXI,            /**< AXI 总线时钟 */
    MSS_CLK_AHB,            /**< AHB 总线时钟 */
    MSS_CLK_APB,            /**< APB 总线时钟 */
    MSS_CLK_RTC,            /**< RTC 时钟 */
    MSS_CLK_ENVM,           /**< eNVM 时钟 */
    MSS_CLK_MAC,            /**< 以太网 MAC 时钟 */
    MSS_CLK_COUNT
} mss_clk_type_t;

/*------------------------------------------------------------------------------
 * 时钟模式枚举（用于预定义的频率配置）
 */
typedef enum {
    CLK_MODE_LOW_POWER = 0, /**< 低功耗模式 */
    CLK_MODE_NORMAL,        /**< 正常模式 */
    CLK_MODE_HIGH_PERF      /**< 高性能模式 */
} clk_mode_t;

/*------------------------------------------------------------------------------
 * PLL 配置结构体
 */
typedef struct {
    uint32_t refclk_freq;   /**< 参考时钟频率 (Hz) */
    uint32_t pll_mult;      /**< PLL 乘法因子 */
    uint32_t pll_div;       /**< PLL 除法因子 */
    uint32_t output_freq;   /**< 目标输出频率 (Hz) */
} pll_config_t;

/*------------------------------------------------------------------------------
 * 默认时钟配置（由 Libero 生成）
 * 这些值应该与 hw_platform.h 中的定义匹配
 */
#ifndef LIBERO_SETTING_MSS_COREPLEX_CPU_CLK
#define LIBERO_SETTING_MSS_COREPLEX_CPU_CLK     600000000UL  /* 600 MHz */
#endif

#ifndef LIBERO_SETTING_MSS_SYSTEM_CLK
#define LIBERO_SETTING_MSS_SYSTEM_CLK           300000000UL  /* 300 MHz */
#endif

#ifndef LIBERO_SETTING_MSS_RTC_TOGGLE_CLK
#define LIBERO_SETTING_MSS_RTC_TOGGLE_CLK       1000000UL    /* 1 MHz */
#endif

#ifndef LIBERO_SETTING_MSS_AHB_APB_CLK
#define LIBERO_SETTING_MSS_AHB_APB_CLK          150000000UL  /* 150 MHz */
#endif

/*------------------------------------------------------------------------------
 * 函数声明
 */

/**
 * @brief 获取指定类型的时钟频率
 * @param clk_type 时钟类型
 * @return 时钟频率 (Hz)，失败返回 0
 */
uint64_t mss_get_clk_freq(mss_clk_type_t clk_type);

/**
 * @brief 检查 MSS PLL 是否已锁定
 * @return 1 表示已锁定，0 表示未锁定
 */
uint8_t mss_pll_is_locked(void);

/**
 * @brief 设置时钟模式（切换预定义的频率配置）
 * @param mode 目标时钟模式
 * @return 0 表示成功，非 0 表示失败
 * @note 此函数通过时钟 MUX 和分频器工作，不直接修改 PLL
 */
int32_t mss_set_clock_mode(clk_mode_t mode);

/**
 * @brief 获取当前时钟模式
 * @return 当前时钟模式
 */
clk_mode_t mss_get_clock_mode(void);

/**
 * @brief 初始化时钟子系统
 * @return 0 表示成功，非 0 表示失败
 */
int32_t mss_clock_init(void);

/**
 * @brief 使能指定外设的时钟
 * @param peripheral_mask 外设掩码
 */
void mss_clock_enable_peripheral(uint32_t peripheral_mask);

/**
 * @brief 禁用指定外设的时钟
 * @param peripheral_mask 外设掩码
 */
void mss_clock_disable_peripheral(uint32_t peripheral_mask);

#ifdef __cplusplus
}
#endif

#endif /* MPFS_CLOCK_CONFIG_H */
