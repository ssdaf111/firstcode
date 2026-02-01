# MPFS250T CPU/系统频率配置指南

本仓库提供 Microchip PolarFire SoC FPGA (MPFS250T) 的 CPU 和系统频率配置指南及示例代码。

## 文件结构

```
├── README.md                              # 本文件
├── MPFS250T_Frequency_Configuration_Guide.md  # 详细配置指南
└── src/
    ├── mpfs_clock_config.h               # 时钟配置头文件
    ├── mpfs_clock_config.c               # 时钟配置实现
    └── example_usage.c                   # 使用示例
```

## 核心问题解答

### 1. 如何设置 CPU/系统频率？

**主要方式：通过 Libero SoC 设计工具**

1. 打开 Libero SoC 项目
2. 进入 MSS Configurator → Clock Configuration
3. 设置以下参数：
   - CPU_CLK: 最高可达 600-667 MHz
   - AXI_CLK: 通常为 CPU 频率的一半
   - AHB_CLK: 通常为 AXI 频率的一半

### 2. 设置后能否通过 PLL 函数修改？

**答案：有限制地可以**

| PLL 类型 | 运行时修改 | 说明 |
|----------|------------|------|
| MSS PLL | ❌ 不推荐 | 由 System Controller 管理，运行时修改风险高 |
| Fabric PLL | ✅ 可以 | 需要在 Libero 中启用动态重配置功能 |

**推荐方案：**
- 使用**时钟分频器**而非直接修改 PLL
- 在设计阶段配置多个时钟输出，运行时通过 **MUX 切换**
- 如果需要 Fabric 侧动态时钟，使用 **Fabric PLL 动态重配置**

## 快速开始

```c
#include "mpfs_clock_config.h"

int main(void) {
    // 初始化时钟
    mss_clock_init();
    
    // 查询 CPU 频率
    uint64_t cpu_freq = mss_get_clk_freq(MSS_CLK_CPU);
    printf("CPU: %lu MHz\n", cpu_freq / 1000000);
    
    // 切换到低功耗模式（通过分频器）
    mss_set_clock_mode(CLK_MODE_LOW_POWER);
    
    return 0;
}
```

## 详细文档

请参阅 [MPFS250T_Frequency_Configuration_Guide.md](./MPFS250T_Frequency_Configuration_Guide.md) 获取完整的配置指南。

## 参考资料

- [PolarFire SoC FPGA MSS Technical Reference Manual](https://www.microsemi.com/document-portal/doc_download/1245725-ug0880-polarfire-soc-fpga-microprocessor-subsystem-mss-technical-reference-manual)
- [Libero SoC Design Suite User Guide](https://www.microchip.com/en-us/development-tool/libero-soc)
- [PolarFire SoC Bare Metal Library](https://github.com/polarfire-soc/polarfire-soc-bare-metal-library)
