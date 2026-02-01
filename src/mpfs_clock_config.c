/**
 * @file mpfs_clock_config.c
 * @brief MPFS250T 时钟配置实现
 * 
 * 本文件实现 PolarFire SoC 时钟配置相关函数
 */

#include "mpfs_clock_config.h"

/*------------------------------------------------------------------------------
 * 私有变量
 */
static clk_mode_t g_current_clk_mode = CLK_MODE_NORMAL;

/*------------------------------------------------------------------------------
 * 寄存器访问宏
 */
#define REG_READ(addr)          (*(volatile uint32_t *)(addr))
#define REG_WRITE(addr, val)    (*(volatile uint32_t *)(addr) = (val))

/*------------------------------------------------------------------------------
 * 预定义的时钟配置表
 * 
 * 注意：这些是通过时钟分频器实现的配置
 * MSS PLL 本身不在运行时修改
 */
static const uint32_t clk_dividers[3] = {
    4,  /* CLK_MODE_LOW_POWER: CPU_CLK / 4 */
    1,  /* CLK_MODE_NORMAL:    CPU_CLK / 1 */
    1   /* CLK_MODE_HIGH_PERF: CPU_CLK / 1 (需要在 Libero 中配置更高基频) */
};

/*------------------------------------------------------------------------------
 * 函数实现
 */

/**
 * @brief 获取指定类型的时钟频率
 */
uint64_t mss_get_clk_freq(mss_clk_type_t clk_type)
{
    uint64_t freq = 0;
    
    switch (clk_type) {
        case MSS_CLK_CPU:
            freq = LIBERO_SETTING_MSS_COREPLEX_CPU_CLK;
            break;
            
        case MSS_CLK_AXI:
            freq = LIBERO_SETTING_MSS_SYSTEM_CLK;
            break;
            
        case MSS_CLK_AHB:
        case MSS_CLK_APB:
            freq = LIBERO_SETTING_MSS_AHB_APB_CLK;
            break;
            
        case MSS_CLK_RTC:
            freq = LIBERO_SETTING_MSS_RTC_TOGGLE_CLK;
            break;
            
        case MSS_CLK_ENVM:
            /* eNVM 通常运行在 AHB 时钟 */
            freq = LIBERO_SETTING_MSS_AHB_APB_CLK;
            break;
            
        case MSS_CLK_MAC:
            /* MAC 时钟取决于配置，这里返回 125MHz 作为示例 */
            freq = 125000000UL;
            break;
            
        default:
            freq = 0;
            break;
    }
    
    /* 根据当前时钟模式调整频率（如果使用了分频器） */
    if (clk_type == MSS_CLK_CPU && g_current_clk_mode == CLK_MODE_LOW_POWER) {
        freq /= clk_dividers[CLK_MODE_LOW_POWER];
    }
    
    return freq;
}

/**
 * @brief 检查 MSS PLL 是否已锁定
 */
uint8_t mss_pll_is_locked(void)
{
    /* 
     * PLL 状态可以通过系统寄存器读取
     * 具体寄存器地址参考 PolarFire SoC Technical Reference Manual
     */
    volatile uint32_t *pll_status_reg = (volatile uint32_t *)(MSS_SYSREG_BASE + 0x04);
    uint32_t status = *pll_status_reg;
    
    return (status & MSS_PLL_LOCKED) ? 1 : 0;
}

/**
 * @brief 设置时钟模式
 * 
 * 这个函数通过配置时钟分频器来实现不同的运行模式
 * 而不是直接修改 PLL（这样更安全）
 */
int32_t mss_set_clock_mode(clk_mode_t mode)
{
    int32_t result = 0;
    
    if (mode >= CLK_MODE_LOW_POWER && mode <= CLK_MODE_HIGH_PERF) {
        /* 
         * 实际实现中，这里需要：
         * 1. 配置时钟分频器寄存器
         * 2. 或者切换时钟 MUX 选择器
         * 
         * 以下是概念性代码，具体实现取决于硬件设计
         */
        
        volatile uint32_t *clock_config = (volatile uint32_t *)SYSREG_CLOCK_CONFIG_CR;
        uint32_t config_val = *clock_config;
        
        /* 清除分频器位域 */
        config_val &= ~(0xF << 8);
        
        /* 设置新的分频因子 */
        config_val |= ((clk_dividers[mode] - 1) << 8);
        
        /* 写回配置 */
        *clock_config = config_val;
        
        /* 更新当前模式 */
        g_current_clk_mode = mode;
        
        result = 0;
    } else {
        result = -1; /* 无效模式 */
    }
    
    return result;
}

/**
 * @brief 获取当前时钟模式
 */
clk_mode_t mss_get_clock_mode(void)
{
    return g_current_clk_mode;
}

/**
 * @brief 初始化时钟子系统
 */
int32_t mss_clock_init(void)
{
    /* 等待 PLL 锁定 */
    uint32_t timeout = 1000000;
    while (!mss_pll_is_locked() && timeout > 0) {
        timeout--;
    }
    
    if (timeout == 0) {
        return -1; /* PLL 锁定超时 */
    }
    
    /* 设置默认时钟模式 */
    g_current_clk_mode = CLK_MODE_NORMAL;
    
    return 0;
}

/**
 * @brief 使能指定外设的时钟
 */
void mss_clock_enable_peripheral(uint32_t peripheral_mask)
{
    volatile uint32_t *subblk_clk = (volatile uint32_t *)SYSREG_SUBBLK_CLOCK_CR;
    *subblk_clk |= peripheral_mask;
}

/**
 * @brief 禁用指定外设的时钟
 */
void mss_clock_disable_peripheral(uint32_t peripheral_mask)
{
    volatile uint32_t *subblk_clk = (volatile uint32_t *)SYSREG_SUBBLK_CLOCK_CR;
    *subblk_clk &= ~peripheral_mask;
}

/*------------------------------------------------------------------------------
 * Fabric PLL 动态重配置示例
 * 
 * 注意：以下函数仅在 FPGA Fabric 中有 PLL IP 且启用了动态重配置时可用
 */

#ifdef ENABLE_FABRIC_PLL_RECONFIG

/* 假设的 Fabric PLL 寄存器地址 */
#define FABRIC_PLL_BASE     0x40000000UL
#define FABRIC_PLL_CTRL     (FABRIC_PLL_BASE + 0x00)
#define FABRIC_PLL_MULT     (FABRIC_PLL_BASE + 0x04)
#define FABRIC_PLL_DIV      (FABRIC_PLL_BASE + 0x08)
#define FABRIC_PLL_STATUS   (FABRIC_PLL_BASE + 0x0C)

#define FABRIC_PLL_ENABLE   (1U << 0)
#define FABRIC_PLL_LOCKED   (1U << 0)

/**
 * @brief 重配置 Fabric PLL
 * @param config PLL 配置参数
 * @return 0 表示成功，非 0 表示失败
 * 
 * 警告：此操作会导致 PLL 输出短暂中断
 */
int32_t fabric_pll_reconfigure(const pll_config_t *config)
{
    if (config == NULL) {
        return -1;
    }
    
    volatile uint32_t *ctrl_reg = (volatile uint32_t *)FABRIC_PLL_CTRL;
    volatile uint32_t *mult_reg = (volatile uint32_t *)FABRIC_PLL_MULT;
    volatile uint32_t *div_reg = (volatile uint32_t *)FABRIC_PLL_DIV;
    volatile uint32_t *status_reg = (volatile uint32_t *)FABRIC_PLL_STATUS;
    
    /* 1. 禁用 PLL */
    *ctrl_reg &= ~FABRIC_PLL_ENABLE;
    
    /* 2. 等待 PLL 解锁 */
    uint32_t timeout = 10000;
    while ((*status_reg & FABRIC_PLL_LOCKED) && timeout > 0) {
        timeout--;
    }
    
    /* 3. 配置新的 PLL 参数 */
    *mult_reg = config->pll_mult;
    *div_reg = config->pll_div;
    
    /* 4. 重新使能 PLL */
    *ctrl_reg |= FABRIC_PLL_ENABLE;
    
    /* 5. 等待 PLL 重新锁定 */
    timeout = 100000;
    while (!(*status_reg & FABRIC_PLL_LOCKED) && timeout > 0) {
        timeout--;
    }
    
    if (timeout == 0) {
        return -2; /* PLL 锁定超时 */
    }
    
    return 0;
}

/**
 * @brief 计算 PLL 参数
 * @param ref_freq 参考时钟频率
 * @param target_freq 目标输出频率
 * @param config 输出的 PLL 配置
 * @return 0 表示成功，非 0 表示无法找到有效配置
 */
int32_t fabric_pll_calc_params(uint32_t ref_freq, uint32_t target_freq, pll_config_t *config)
{
    if (config == NULL || ref_freq == 0 || target_freq == 0) {
        return -1;
    }
    
    /* 简化的参数计算 */
    /* 实际应用中需要考虑 VCO 频率范围、除法器限制等 */
    
    config->refclk_freq = ref_freq;
    config->output_freq = target_freq;
    
    /* 尝试找到合适的乘法和除法因子 */
    for (uint32_t mult = 8; mult <= 128; mult++) {
        for (uint32_t div = 1; div <= 32; div++) {
            uint32_t output = (ref_freq * mult) / div;
            /* 允许 1% 的误差 */
            if (output >= (target_freq * 99 / 100) && 
                output <= (target_freq * 101 / 100)) {
                config->pll_mult = mult;
                config->pll_div = div;
                return 0;
            }
        }
    }
    
    return -2; /* 无法找到有效配置 */
}

#endif /* ENABLE_FABRIC_PLL_RECONFIG */
