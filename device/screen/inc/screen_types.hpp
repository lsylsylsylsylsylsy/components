#ifndef DEVICE_SCREEN_TYPES_HPP_
#define DEVICE_SCREEN_TYPES_HPP_

#include "bsp_status.hpp"
#include "clock.hpp"
#include "fsmc.hpp"
#include "gpio.hpp"
#include "graphics_types.hpp"
#include "i2c.hpp"
#include "spi.hpp"

#include <cstddef>
#include <cstdint>

namespace device {

/**
 * @brief 屏幕模块的外部连接方式。
 *
 * 名称刻意使用 Interface，避免与 BSP 层的 IIC/SPI Bus 对象混淆。
 */
enum class ScreenInterfaceType : std::uint8_t {
    iic = 0,       /**< IIC 接口，常见于 SSD1306/SH1106 OLED 模块。 */
    spi_4wire,     /**< 4 线 SPI 接口，使用 CS/DC/RST 控制线。 */
    st7920_serial, /**< ST7920 兼容的 3 线串行接口。 */
    parallel_8080, /**< 预留：8080 并口或 FSMC 映射接口。 */
};

/**
 * @brief 屏幕坐标旋转方向。
 */
enum class ScreenRotation : std::uint8_t {
    rotate_0 = 0,
    rotate_90,
    rotate_180,
    rotate_270,
};

/**
 * @brief 屏幕刷新区域，单位为像素。
 */
struct ScreenArea {
    std::uint16_t x = 0U;
    std::uint16_t y = 0U;
    std::uint16_t width = 0U;
    std::uint16_t height = 0U;
};

/**
 * @brief 屏幕接口和控制引脚配置。
 *
 * 配置项均放在头文件中，工程可以用指定初始化方式直观看到每个参数。
 */
struct ScreenInterfaceConfig {
    ScreenInterfaceType interface = ScreenInterfaceType::spi_4wire; /**< 当前屏幕模块使用的连接方式。 */
#if BSP_HAS_CLOCK
    bsp::Clock* clock = nullptr;                   /**< BSP 时钟对象，用于复位和初始化等待。 */
#endif
#if BSP_HAS_I2C
    bsp::I2cBus* iic_bus = nullptr;                /**< BSP IIC 总线对象。 */
    std::uint16_t iic_address_8bit = 0x78U;        /**< HAL 使用的 8 位 IIC 地址。 */
#endif
#if BSP_HAS_SPI
    bsp::SpiBus* spi_bus = nullptr;                /**< BSP SPI 总线对象。 */
#endif
#if BSP_HAS_FSMC
    bsp::MemoryMappedBus* parallel_bus = nullptr;  /**< BSP FSMC/FMC 内存映射并口对象。 */
#endif
#if BSP_HAS_GPIO
    bsp::GpioPin* chip_select = nullptr;           /**< SPI 片选脚，可为空表示外部固定选中。 */
    bsp::GpioPin* data_command = nullptr;          /**< 命令/数据选择脚，4 线 SPI 必填。 */
    bsp::GpioPin* reset = nullptr;                 /**< 屏幕复位脚，可为空表示硬件复位。 */
    bsp::GpioPin* backlight = nullptr;             /**< 屏幕背光控制脚，可为空。 */
#endif
    std::uint32_t timeout_ms = bsp::kDefaultTimeoutMs; /**< 单次阻塞传输超时时间。 */
    std::uint32_t reset_low_ms = 20U;              /**< 复位脚保持低电平时间。 */
    std::uint32_t reset_wait_ms = 120U;            /**< 复位释放后的等待时间。 */
};

/**
 * @brief 像素屏幕的最小公共接口。
 */
class PixelDisplay {
public:
    virtual ~PixelDisplay() = default;

    virtual bsp::Status init() = 0;
    virtual std::uint16_t width() const = 0;
    virtual std::uint16_t height() const = 0;
    virtual algorithm::graphics::PixelFormat pixel_format() const = 0;
    virtual bsp::Status set_rotation(ScreenRotation rotation) = 0;
    virtual bsp::Status set_backlight(bool enabled) = 0;
    virtual bsp::Status clear(bool enabled) = 0;
    virtual bsp::Status flush_rect(const ScreenArea& area,
                                   const void* pixels,
                                   std::size_t length) = 0;
};

}  // namespace device

#endif  // DEVICE_SCREEN_TYPES_HPP_
