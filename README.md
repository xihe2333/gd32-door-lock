# GD32F407 智能门禁

基于 GD32F407VE 的智能门禁终端，C 语言 + GD32 标准外设库，Keil MDK 工程。

## 功能

- 4×4 矩阵键盘输入 4 位密码，带连续错误锁定
- OLED 显示状态与操作提示
- SG90 舵机开锁（TIM 输出 50Hz PWM，保持 3 秒后自动复位）
- 主循环用状态机轮询处理按键、认证结果与舵机状态
- RC522 读卡器（SPI）驱动与寻卡流程
- AS608 指纹模块（USART）驱动代码

## 目录结构

```
User/      应用层与驱动（app.c 状态机、keypad、oled、servo、rc522、fingerprint/as608、nfc、systick）
project/   Keil MDK 工程（project.uvprojx）
Firmware/  GD32F4xx 官方固件库
```

User/ 下 30 个 .c/.h 文件（14 个 .c），约 2400 行。

## 编译

用 Keil MDK 打开 `project/project.uvprojx`，器件 GD32F407VE，编译后下载即可。

## 说明

- 密码、OLED、舵机在实物板上验证过。
- RC522 与 AS608 的驱动代码已完成，但调试时模块硬件异常（RC522 SPI 读到无效数据、AS608 串口无响应），未完成实机验证。
- 两个模块的启用宏在 `User/app.h`：`USE_FINGERPRINT`、`USE_NFC`。
