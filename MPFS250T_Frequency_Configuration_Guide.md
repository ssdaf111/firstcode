# MPFS250T CPU/系统频率配置指南

## 概述

MPFS250T 是 Microchip 的 PolarFire SoC FPGA，集成了 RISC-V 处理器子系统。系统频率的配置涉及多个层面：

1. **硬件配置阶段** - 通过 Libero SoC 设计工具
2. **软件运行时** - 通过 PLL 相关驱动函数

---

## 一、初始频率设置（Libero SoC 配置）

### 1.1 时钟架构

MPFS250T 的时钟系统包含：

- **外部参考时钟 (REFCLK)** - 通常 125MHz 或其他频率
- **MSS PLL (Microprocessor Subsystem PLL)** - 为 CPU 和外设生成时钟
- **SGMII PLL** - 用于高速串行接口
- **Fabric PLL** - 用于 FPGA fabric 逻辑

### 1.2 在 Libero SoC 中配置

在 Libero SoC Design Suite 中配置 MSS：

```
1. 打开 Libero SoC 项目
2. 双击 MSS Configurator
3. 进入 "Clock Configuration" 选项卡
4. 设置以下关键参数：
```

#### 关键时钟参数：

| 参数 | 典型值 | 说明 |
|------|--------|------|
| CPU_CLK | 600 MHz | E51/U54 处理器核心频率 |
| AXI_CLK | 300 MHz | AXI 总线时钟 |
| AHB_CLK | 150 MHz | AHB 总线时钟 |
| Reference Clock | 125 MHz | 外部参考时钟输入 |

### 1.3 MSS Configurator 配置步骤

```
步骤：
1. 在 MSS Configurator 中选择 "Clocks" 标签
2. 设置 Reference Clock Frequency (例如: 125 MHz)
3. 配置 MSS PLL 输出频率：
   - CPUCLK: 设置目标 CPU 频率
   - AXI_CLK: 通常为 CPU 频率的一半
   - AHB_CLK: 通常为 AXI 频率的一半
4. 生成配置并导出
```

---

## 二、运行时 PLL 修改（软件方式）

### 2.1 是否可以通过 PLL 函数修改频率？

**答案：有限制地可以**

PolarFire SoC 提供了底层寄存器访问能力，但有以下限制：

1. **MSS PLL 在启动时由 System Controller 配置**
2. **运行时修改需要谨慎处理，可能导致系统不稳定**
3. **官方推荐通过 Libero 重新配置而非运行时修改**

### 2.2 相关寄存器和 API

#### 系统寄存器基地址

```c
// MSS 系统寄存器基地址
#define MSS_SYSREG_BASE     0x20002000UL

// 时钟配置寄存器
#define CLOCK_CONFIG_CR     (MSS_SYSREG_BASE + 0x08)
#define MSS_PLL_STATUS      (MSS_SYSREG_BASE + 0x0C)
#define PLL_CONFIG_REG      (MSS_SYSREG_BASE + 0x10)
```

#### Bare Metal 库函数

Microchip 提供的 `mpfs-hal` 库包含时钟相关函数：

```c
#include "mss_pll.h"
#include "system_startup.h"

// 获取当前 CPU 频率
uint64_t get_cpu_freq(void) {
    return LIBERO_SETTING_MSS_COREPLEX_CPU_CLK;
}

// 获取 AXI 总线频率
uint64_t get_axi_freq(void) {
    return LIBERO_SETTING_MSS_SYSTEM_CLK;
}
```

### 2.3 运行时修改频率的方法

#### 方法 1：使用 SCB (System Controller Block) 服务

```c
#include "mss_sys_services.h"

// 注意：这是高级操作，需要谨慎使用
// System Controller 提供的服务
uint8_t status;

// 请求 PLL 重配置
// 这需要通过 System Controller mailbox 接口
status = MSS_SYS_pll_config(pll_config_data, sizeof(pll_config_data));

if (status != MSS_SYS_SUCCESS) {
    // 处理错误
}
```

#### 方法 2：直接寄存器访问（不推荐用于 MSS PLL）

```c
// 警告：直接修改 MSS PLL 可能导致系统崩溃
// 以下仅供参考，实际使用需要非常谨慎

// 读取当前 PLL 状态
volatile uint32_t *pll_status = (uint32_t *)MSS_PLL_STATUS;
uint32_t current_status = *pll_status;

// 检查 PLL 是否锁定
#define PLL_LOCKED_MASK     0x01
if (current_status & PLL_LOCKED_MASK) {
    // PLL 已锁定，正常运行
}
```

### 2.4 Fabric PLL 动态重配置

对于 FPGA Fabric 中的 PLL，可以更灵活地进行动态重配置：

```c
// Fabric PLL 可以通过以下方式动态配置
// 这需要在 Libero 中启用 PLL 动态重配置功能

#include "core_pll.h"

// 假设 Fabric PLL 配置为可动态重配置
void reconfigure_fabric_pll(uint32_t new_multiplier, uint32_t new_divider) {
    // 1. 禁用 PLL 输出
    FABRIC_PLL->CTRL &= ~PLL_ENABLE_MASK;
    
    // 2. 等待 PLL 解锁
    while (FABRIC_PLL->STATUS & PLL_LOCKED);
    
    // 3. 修改参数
    FABRIC_PLL->MULT = new_multiplier;
    FABRIC_PLL->DIV = new_divider;
    
    // 4. 重新使能 PLL
    FABRIC_PLL->CTRL |= PLL_ENABLE_MASK;
    
    // 5. 等待 PLL 重新锁定
    while (!(FABRIC_PLL->STATUS & PLL_LOCKED));
}
```

---

## 三、推荐的频率修改策略

### 3.1 设计时考虑多频率需求

如果你的应用需要动态切换频率，建议：

1. **使用 Fabric PLL** 而不是 MSS PLL 进行动态时钟生成
2. **在 Libero 中配置多个 PLL 输出**，通过 MUX 选择
3. **使用时钟分频器** 而非修改 PLL

### 3.2 时钟切换示例

```c
// 使用预定义的时钟配置
typedef enum {
    CLK_MODE_LOW_POWER = 0,   // 低功耗模式，较低频率
    CLK_MODE_NORMAL,          // 正常模式
    CLK_MODE_HIGH_PERF        // 高性能模式
} clk_mode_t;

void set_clock_mode(clk_mode_t mode) {
    switch (mode) {
        case CLK_MODE_LOW_POWER:
            // 选择低频率时钟源
            // 通过配置时钟 MUX 或分频器
            break;
        case CLK_MODE_NORMAL:
            // 标准频率
            break;
        case CLK_MODE_HIGH_PERF:
            // 最高频率
            break;
    }
}
```

---

## 四、频率配置流程总结

```
┌─────────────────────────────────────────────────────────────┐
│                    频率配置流程                              │
├─────────────────────────────────────────────────────────────┤
│                                                             │
│  1. Libero SoC 设计阶段                                     │
│     │                                                       │
│     ├── 配置参考时钟 (125MHz 典型)                          │
│     ├── 设置 MSS PLL 参数                                   │
│     ├── 配置 CPU_CLK, AXI_CLK, AHB_CLK                     │
│     └── 生成 MSS 配置文件                                   │
│                                                             │
│  2. 编译和烧录                                              │
│     │                                                       │
│     ├── 综合、布局布线                                      │
│     ├── 生成比特流                                          │
│     └── 通过 FlashPro 烧录                                  │
│                                                             │
│  3. 运行时（有限修改）                                      │
│     │                                                       │
│     ├── Fabric PLL: 可动态重配置                            │
│     ├── MSS PLL: 不建议运行时修改                           │
│     └── 使用时钟 MUX/分频器切换频率                         │
│                                                             │
└─────────────────────────────────────────────────────────────┘
```

---

## 五、常用 API 参考

### mpfs-hal 时钟相关宏定义

```c
// 这些定义由 Libero 生成，位于 hw_platform.h
#define LIBERO_SETTING_MSS_COREPLEX_CPU_CLK     600000000UL  // CPU 频率
#define LIBERO_SETTING_MSS_SYSTEM_CLK           300000000UL  // 系统/AXI 时钟
#define LIBERO_SETTING_MSS_RTC_TOGGLE_CLK       1000000UL    // RTC 时钟
#define LIBERO_SETTING_MSS_AHB_APB_CLK          150000000UL  // AHB/APB 时钟
```

### 获取时钟频率的函数

```c
// 在 mpfs-hal 或你的应用中
uint64_t mss_get_clk_freq(mss_clk_type_t clk_type) {
    switch (clk_type) {
        case MSS_CLK_CPU:
            return LIBERO_SETTING_MSS_COREPLEX_CPU_CLK;
        case MSS_CLK_AXI:
            return LIBERO_SETTING_MSS_SYSTEM_CLK;
        case MSS_CLK_AHB:
            return LIBERO_SETTING_MSS_AHB_APB_CLK;
        default:
            return 0;
    }
}
```

---

## 六、注意事项

1. **修改 MSS PLL 需要重新生成比特流** - 这是最可靠的方法
2. **运行时修改 Fabric PLL** - 相对安全，但需要在设计时启用动态重配置
3. **频率上限** - MPFS250T 的 CPU 最高支持约 600-667 MHz
4. **功耗考虑** - 频率越高功耗越大
5. **时序约束** - 修改频率后需要重新验证时序

---

## 参考资料

- [PolarFire SoC FPGA MSS Technical Reference Manual](https://www.microsemi.com/document-portal/doc_download/1245725-ug0880-polarfire-soc-fpga-microprocessor-subsystem-mss-technical-reference-manual)
- [Libero SoC Design Suite User Guide](https://www.microchip.com/en-us/development-tool/libero-soc)
- [PolarFire SoC Bare Metal Library](https://github.com/polarfire-soc/polarfire-soc-bare-metal-library)
