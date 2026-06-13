#ifndef BSP_HPP_
#define BSP_HPP_

/*
 * STM32 BSP aggregate header.
 *
 * Each peripheral wrapper is included only when the corresponding CubeMX
 * generated header is visible in the current project include path.
 */

#include "bsp_status.hpp"

#if __has_include("can.h") || __has_include("fdcan.h")
#include "can.hpp"
#endif

#if __has_include("gpio.h") || __has_include("main.h")
#include "gpio.hpp"
#endif

#if __has_include("main.h")
#include "clock.hpp"
#include "flash.hpp"
#endif

#if __has_include("spi.h")
#include "spi.hpp"
#endif

#if __has_include("usart.h")
#include "uart.hpp"
#endif

#if __has_include("tim.h")
#include "pwm_input_capture.hpp"
#include "pwm_output.hpp"
#include "encoder.hpp"
#include "timer_interrupt.hpp"
#endif

#if __has_include("adc.h")
#include "adc_dma.hpp"
#endif

#if __has_include("dac.h")
#include "dac.hpp"
#endif

#if __has_include("rtc.h")
#include "rtc.hpp"
#endif

#if __has_include("iwdg.h") || __has_include("wwdg.h")
#include "watchdog.hpp"
#endif

#if __has_include("fsmc.h") || __has_include("fmc.h")
#include "fsmc.hpp"
#endif

#if __has_include("sdio.h") || __has_include("sdmmc.h")
#include "sdio.hpp"
#endif

#if __has_include("dcmi.h")
#include "dcmi.hpp"
#endif

#if __has_include("ltdc.h")
#include "ltdc.hpp"
#endif

#if __has_include("cec.h") || __has_include("hdmi_cec.h")
#include "hdmi_cec.hpp"
#endif

#if __has_include("sai.h")
#include "sai.hpp"
#endif

#if __has_include("i2c.h")
#include "i2c.hpp"
#endif

#if __has_include("i2s.h")
#include "i2s.hpp"
#endif

#if __has_include("usb_device.h")
#include "usb_cdc.hpp"
#endif

#endif  // BSP_HPP_
