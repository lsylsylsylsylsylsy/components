#include "BMI.hpp"

#include <cmath>
#include <cstring>

namespace device {

namespace {

constexpr std::uint8_t kReadBit = 0x80U;
constexpr std::uint8_t kWriteMask = 0x7FU;
constexpr std::uint8_t kAccelChipIdReg = 0x00U;
constexpr std::uint8_t kAccelDataReg = 0x12U;
constexpr std::uint8_t kAccelTempReg = 0x22U;
constexpr std::uint8_t kAccelConfReg = 0x40U;
constexpr std::uint8_t kAccelRangeReg = 0x41U;
constexpr std::uint8_t kAccelPwrConfReg = 0x7CU;
constexpr std::uint8_t kAccelPwrCtrlReg = 0x7DU;
constexpr std::uint8_t kAccelSoftResetReg = 0x7EU;
constexpr std::uint8_t kGyroChipIdReg = 0x00U;
constexpr std::uint8_t kGyroDataReg = 0x02U;
constexpr std::uint8_t kGyroRangeReg = 0x0FU;
constexpr std::uint8_t kGyroBandwidthReg = 0x10U;
constexpr std::uint8_t kGyroLpm1Reg = 0x11U;
constexpr std::uint8_t kGyroSoftResetReg = 0x14U;
constexpr std::uint8_t kAccelChipId = 0x1EU;
constexpr std::uint8_t kGyroChipId = 0x0FU;
constexpr std::uint8_t kSoftResetCmd = 0xB6U;
constexpr std::uint8_t kAccelActiveMode = 0x00U;
constexpr std::uint8_t kAccelPowerEnable = 0x04U;
constexpr std::uint8_t kGyroNormalMode = 0x00U;
constexpr std::uint8_t kGyroBandwidthMustSet = 0x80U;
constexpr std::uint8_t kSpiDummyByte = 0x55U;
constexpr float kDegreesToRadians = 0.017453292519943295F;

/**
 * @brief 将两个小端字节解析为有符号 16 位整数。
 */
std::int16_t parse_i16_le(std::uint8_t low, std::uint8_t high)
{
    return static_cast<std::int16_t>((static_cast<std::uint16_t>(high) << 8U) |
                                     static_cast<std::uint16_t>(low));
}

/**
 * @brief 判断三个原始轴数据是否全部为 0。
 */
bool all_zero(std::int16_t x, std::int16_t y, std::int16_t z)
{
    return (x == 0) && (y == 0) && (z == 0);
}

/**
 * @brief 判断两个浮点数是否近似相等。
 */
bool near_float(float lhs, float rhs, float tolerance)
{
    const float diff = lhs - rhs;
    return (diff >= -tolerance) && (diff <= tolerance);
}

}  // namespace

/**
 * @brief 构造 BMI088 对象，配置会在对象内部保存。
 */
BMI088::BMI088(const Config& config)
    : config_(config),
      raw_{},
      scaled_{},
      debug_{},
      mahony_(),
      last_error_{bsp::Status::not_ready, 0U, "BMI088 is not initialized"},
      gyro_bias_x_rad_s_(0.0F),
      gyro_bias_y_rad_s_(0.0F),
      gyro_bias_z_rad_s_(0.0F),
      gyro_bias_accumulator_x_rad_s_(0.0F),
      gyro_bias_accumulator_y_rad_s_(0.0F),
      gyro_bias_accumulator_z_rad_s_(0.0F),
      gyro_bias_sample_counter_(0U),
      gyro_bias_sample_completed_(false),
      initialized_(false)
{
}

/**
 * @brief 初始化 BMI088 加速度计、陀螺仪和 Mahony 解算器。
 */
bsp::Status BMI088::init()
{
    bsp::Status status = validate_config();
    if (status != bsp::Status::ok) {
        return status;
    }

    select_accel(false);
    select_gyro(false);
    HAL_Delay(2U);

    status = init_gyro();
    if (status != bsp::Status::ok) {
        initialized_ = false;
        probe_chip_ids_for_debug();
        return status;
    }

    status = init_accel();
    if (status != bsp::Status::ok) {
        initialized_ = false;
        probe_chip_ids_for_debug();
        return status;
    }

    algorithm::MahonyAHRS::Config mahony_config{};
    mahony_config.sample_period_s = config_.sample_period_s;
    mahony_config.two_kp = config_.mahony_two_kp;
    mahony_config.two_ki = config_.mahony_two_ki;
    mahony_.init(mahony_config);
    reset_gyro_bias_sampling();

    initialized_ = true;
    return set_error(bsp::Status::ok, "ok");
}

/**
 * @brief 读取一帧传感器数据并更新 Mahony 姿态。
 */
bsp::Status BMI088::update(float dt_s)
{
    if (!initialized_) {
        return set_error(bsp::Status::not_ready, "BMI088 has not been initialized");
    }

    const bsp::Status status = read_raw();
    if (status != bsp::Status::ok) {
        return status;
    }

    if (!gyro_bias_sample_completed_) {
        return set_error(bsp::Status::ok, "BMI088 gyro bias sampling is not completed");
    }

    mahony_.update_imu(scaled_.gyro_x_rad_s,
                       scaled_.gyro_y_rad_s,
                       scaled_.gyro_z_rad_s,
                       scaled_.accel_x_g,
                       scaled_.accel_y_g,
                       scaled_.accel_z_g,
                       dt_s);
    return set_error(bsp::Status::ok, "ok");
}

/**
 * @brief 只读取 BMI088 原始数据，不更新姿态。
 */
bsp::Status BMI088::read_raw()
{
    if (!initialized_) {
        return set_error(bsp::Status::not_ready, "BMI088 has not been initialized");
    }

    std::uint8_t accel_buffer[6] = {};
    std::uint8_t gyro_buffer[6] = {};
    std::uint8_t temp_buffer[2] = {};

    bsp::Status status = read_accel_regs(kAccelDataReg, accel_buffer, sizeof(accel_buffer));
    if (status != bsp::Status::ok) {
        return status;
    }

    status = read_gyro_regs(kGyroDataReg, gyro_buffer, sizeof(gyro_buffer));
    if (status != bsp::Status::ok) {
        return status;
    }

    status = read_accel_regs(kAccelTempReg, temp_buffer, sizeof(temp_buffer));
    if (status != bsp::Status::ok) {
        return status;
    }

    raw_.accel_x = parse_i16_le(accel_buffer[0], accel_buffer[1]);
    raw_.accel_y = parse_i16_le(accel_buffer[2], accel_buffer[3]);
    raw_.accel_z = parse_i16_le(accel_buffer[4], accel_buffer[5]);
    raw_.gyro_x = parse_i16_le(gyro_buffer[0], gyro_buffer[1]);
    raw_.gyro_y = parse_i16_le(gyro_buffer[2], gyro_buffer[3]);
    raw_.gyro_z = parse_i16_le(gyro_buffer[4], gyro_buffer[5]);

    std::int16_t temp_raw = static_cast<std::int16_t>((static_cast<std::uint16_t>(temp_buffer[0]) << 3U) |
                                                      (static_cast<std::uint16_t>(temp_buffer[1]) >> 5U));
    if (temp_raw > 1023) {
        temp_raw = static_cast<std::int16_t>(temp_raw - 2048);
    }
    raw_.temperature_raw = temp_raw;

    status = validate_sample();
    if (status != bsp::Status::ok) {
        return status;
    }

    convert_raw_to_scaled();
    update_gyro_bias_sampling();
    apply_gyro_bias();
    return set_error(bsp::Status::ok, "ok");
}

/**
 * @brief 获取最近一次原始采样值。
 */
const BMI088::RawData& BMI088::raw() const
{
    return raw_;
}

/**
 * @brief 获取最近一次转换后的物理量。
 */
const BMI088::ScaledData& BMI088::data() const
{
    return scaled_;
}

/**
 * @brief 获取最近一次 SPI 通信调试快照，不触发新的总线访问。
 */
const BMI088::DebugData& BMI088::debug() const
{
    return debug_;
}

/**
 * @brief 获取最近一次 Mahony 解算出的欧拉角。
 */
algorithm::EulerAngles BMI088::euler_rad() const
{
    return mahony_.euler_rad();
}

/**
 * @brief 兼容旧命名的欧拉角接口，实际返回单位为 rad。
 */
algorithm::EulerAngles BMI088::euler_deg() const
{
    return euler_rad();
}

/**
 * @brief 获取最近一次 Mahony 解算出的四元数。
 */
algorithm::Quaternion BMI088::quaternion() const
{
    return mahony_.quaternion();
}

/**
 * @brief 获取最近一次错误信息。
 */
bsp::Error BMI088::last_error() const
{
    return last_error_;
}

/**
 * @brief 获取对象内部保存的安装旋转矩阵。
 */
const float (*BMI088::rotation_matrix() const)[3]
{
    return config_.rotation_matrix;
}

/**
 * @brief 查询陀螺仪零飘采样是否已经完成。
 */
bool BMI088::gyro_bias_sample_completed() const
{
    return gyro_bias_sample_completed_;
}

/**
 * @brief 兼容更直观命名的陀螺仪零飘采样完成查询接口。
 */
bool BMI088::is_gyro_bias_sample_done() const
{
    return gyro_bias_sample_completed();
}

/**
 * @brief 获取当前已经累计的陀螺仪零飘采样次数。
 */
std::uint32_t BMI088::gyro_bias_sample_counter() const
{
    return gyro_bias_sample_counter_;
}

/**
 * @brief 获取陀螺仪 X 轴零飘估计值。
 */
float BMI088::gyro_bias_x_rad_s() const
{
    return gyro_bias_x_rad_s_;
}

/**
 * @brief 获取陀螺仪 Y 轴零飘估计值。
 */
float BMI088::gyro_bias_y_rad_s() const
{
    return gyro_bias_y_rad_s_;
}

/**
 * @brief 获取陀螺仪 Z 轴零飘估计值。
 */
float BMI088::gyro_bias_z_rad_s() const
{
    return gyro_bias_z_rad_s_;
}

/**
 * @brief 校验初始化配置中的指针、GPIO 和采样周期。
 */
bsp::Status BMI088::validate_config()
{
    if ((config_.spi == nullptr) ||
        (config_.spi->native_handle() == nullptr) ||
        (config_.accel_cs_port == nullptr) ||
        (config_.gyro_cs_port == nullptr) ||
        (config_.accel_cs_pin == 0U) ||
        (config_.gyro_cs_pin == 0U) ||
        (config_.sample_period_s <= 0.0F) ||
        (config_.timeout_ms == 0U)) {
        return set_error(bsp::Status::invalid_argument, "BMI088 config is invalid");
    }

    for (std::uint8_t row = 0U; row < 3U; ++row) {
        for (std::uint8_t column = 0U; column < 3U; ++column) {
            if (!std::isfinite(config_.rotation_matrix[row][column])) {
                return set_error(bsp::Status::invalid_argument, "BMI088 rotation matrix has invalid value");
            }
        }
    }

    for (std::uint8_t row = 0U; row < 3U; ++row) {
        const float norm_sq =
            (config_.rotation_matrix[row][0] * config_.rotation_matrix[row][0]) +
            (config_.rotation_matrix[row][1] * config_.rotation_matrix[row][1]) +
            (config_.rotation_matrix[row][2] * config_.rotation_matrix[row][2]);
        if (!near_float(norm_sq, 1.0F, 0.10F)) {
            return set_error(bsp::Status::invalid_argument, "BMI088 rotation matrix row is not unit length");
        }
    }

    for (std::uint8_t row = 0U; row < 3U; ++row) {
        for (std::uint8_t next_row = static_cast<std::uint8_t>(row + 1U); next_row < 3U; ++next_row) {
            const float dot =
                (config_.rotation_matrix[row][0] * config_.rotation_matrix[next_row][0]) +
                (config_.rotation_matrix[row][1] * config_.rotation_matrix[next_row][1]) +
                (config_.rotation_matrix[row][2] * config_.rotation_matrix[next_row][2]);
            if (!near_float(dot, 0.0F, 0.10F)) {
                return set_error(bsp::Status::invalid_argument, "BMI088 rotation matrix rows are not orthogonal");
            }
        }
    }
    return set_error(bsp::Status::ok, "ok");
}

/**
 * @brief 初始化加速度计寄存器。
 */
bsp::Status BMI088::init_accel()
{
    std::uint8_t chip_id = 0U;
    (void)read_accel_regs(kAccelChipIdReg, &chip_id, 1U);
    HAL_Delay(1U);

    bsp::Status status = read_accel_regs(kAccelChipIdReg, &chip_id, 1U);
    if (status != bsp::Status::ok) {
        return status;
    }
    debug_.accel_chip_id = chip_id;
    if (chip_id != kAccelChipId) {
        return set_error(bsp::Status::not_ready, "BMI088 accel chip id mismatch");
    }

    status = write_accel_reg(kAccelSoftResetReg, kSoftResetCmd);
    if (status != bsp::Status::ok) {
        return status;
    }
    HAL_Delay(50U);
    (void)read_accel_regs(kAccelChipIdReg, &chip_id, 1U);
    HAL_Delay(1U);

    status = write_accel_reg(kAccelRangeReg, static_cast<std::uint8_t>(config_.accel_range));
    if (status != bsp::Status::ok) {
        return status;
    }
    HAL_Delay(1U);
    status = read_accel_regs(kAccelRangeReg, &chip_id, 1U);
    if (status != bsp::Status::ok) {
        return status;
    }
    if (chip_id != static_cast<std::uint8_t>(config_.accel_range)) {
        return set_error(bsp::Status::not_ready, "BMI088 accel range config verify failed");
    }

    status = write_accel_reg(kAccelConfReg, config_.accel_conf);
    if (status != bsp::Status::ok) {
        return status;
    }
    HAL_Delay(1U);
    status = read_accel_regs(kAccelConfReg, &chip_id, 1U);
    if (status != bsp::Status::ok) {
        return status;
    }
    if (chip_id != config_.accel_conf) {
        return set_error(bsp::Status::not_ready, "BMI088 accel conf config verify failed");
    }

    status = write_accel_reg(kAccelPwrCtrlReg, kAccelPowerEnable);
    if (status != bsp::Status::ok) {
        return status;
    }
    HAL_Delay(1U);
    status = read_accel_regs(kAccelPwrCtrlReg, &chip_id, 1U);
    if (status != bsp::Status::ok) {
        return status;
    }
    if (chip_id != kAccelPowerEnable) {
        return set_error(bsp::Status::not_ready, "BMI088 accel power ctrl verify failed");
    }

    status = write_accel_reg(kAccelPwrConfReg, kAccelActiveMode);
    if (status != bsp::Status::ok) {
        return status;
    }
    HAL_Delay(1U);
    status = read_accel_regs(kAccelPwrConfReg, &chip_id, 1U);
    if (status != bsp::Status::ok) {
        return status;
    }
    if (chip_id != kAccelActiveMode) {
        return set_error(bsp::Status::not_ready, "BMI088 accel power mode verify failed");
    }
    HAL_Delay(10U);

    status = read_accel_regs(kAccelChipIdReg, &chip_id, 1U);
    if (status != bsp::Status::ok) {
        return status;
    }
    debug_.accel_chip_id = chip_id;
    if (chip_id != kAccelChipId) {
        return set_error(bsp::Status::not_ready, "BMI088 accel disappeared after init");
    }
    return set_error(bsp::Status::ok, "ok");
}

/**
 * @brief 初始化陀螺仪寄存器。
 */
bsp::Status BMI088::init_gyro()
{
    std::uint8_t chip_id = 0U;
    bsp::Status status = read_gyro_regs(kGyroChipIdReg, &chip_id, 1U);
    if (status != bsp::Status::ok) {
        return status;
    }
    debug_.gyro_chip_id = chip_id;
    if (chip_id != kGyroChipId) {
        return set_error(bsp::Status::not_ready, "BMI088 gyro chip id mismatch");
    }

    status = write_gyro_reg(kGyroSoftResetReg, kSoftResetCmd);
    if (status != bsp::Status::ok) {
        return status;
    }
    HAL_Delay(1U);

    status = write_gyro_reg(kGyroRangeReg, static_cast<std::uint8_t>(config_.gyro_range));
    if (status != bsp::Status::ok) {
        return status;
    }
    HAL_Delay(1U);
    status = read_gyro_regs(kGyroRangeReg, &chip_id, 1U);
    if (status != bsp::Status::ok) {
        return status;
    }
    if (chip_id != static_cast<std::uint8_t>(config_.gyro_range)) {
        return set_error(bsp::Status::not_ready, "BMI088 gyro range config verify failed");
    }

    const std::uint8_t gyro_bandwidth = static_cast<std::uint8_t>(config_.gyro_bandwidth | kGyroBandwidthMustSet);
    status = write_gyro_reg(kGyroBandwidthReg, gyro_bandwidth);
    if (status != bsp::Status::ok) {
        return status;
    }
    HAL_Delay(1U);
    status = read_gyro_regs(kGyroBandwidthReg, &chip_id, 1U);
    if (status != bsp::Status::ok) {
        return status;
    }
    if (chip_id != gyro_bandwidth) {
        return set_error(bsp::Status::not_ready, "BMI088 gyro bandwidth config verify failed");
    }

    status = write_gyro_reg(kGyroLpm1Reg, kGyroNormalMode);
    if (status != bsp::Status::ok) {
        return status;
    }
    HAL_Delay(1U);
    status = read_gyro_regs(kGyroLpm1Reg, &chip_id, 1U);
    if (status != bsp::Status::ok) {
        return status;
    }
    if (chip_id != kGyroNormalMode) {
        return set_error(bsp::Status::not_ready, "BMI088 gyro power mode verify failed");
    }
    HAL_Delay(2U);
    return set_error(bsp::Status::ok, "ok");
}

/**
 * @brief 从加速度计寄存器连续读取数据。
 */
/**
 * @brief 初始化失败时仍尝试探测两个芯片 ID，便于区分总线故障和单个片选故障。
 */
void BMI088::probe_chip_ids_for_debug()
{
    const bsp::Error saved_error = last_error_;

    std::uint8_t chip_id = 0U;
    if (read_gyro_regs(kGyroChipIdReg, &chip_id, 1U) == bsp::Status::ok) {
        debug_.gyro_chip_id = chip_id;
    }

    chip_id = 0U;
    (void)read_accel_regs(kAccelChipIdReg, &chip_id, 1U);
    HAL_Delay(1U);
    chip_id = 0U;
    if (read_accel_regs(kAccelChipIdReg, &chip_id, 1U) == bsp::Status::ok) {
        debug_.accel_chip_id = chip_id;
    }

    last_error_ = saved_error;
}

bsp::Status BMI088::read_accel_regs(std::uint8_t reg, std::uint8_t* data, std::uint16_t length)
{
    if ((data == nullptr) || (length == 0U) || (length > 14U)) {
        return set_error(bsp::Status::invalid_argument, "BMI088 accel read buffer is invalid");
    }

    std::uint8_t tx[16] = {};
    std::uint8_t rx[16] = {};
    std::memset(tx, kSpiDummyByte, sizeof(tx));
    tx[0] = static_cast<std::uint8_t>(reg | kReadBit);
    debug_.last_accel_reg = reg;
    debug_.last_accel_transfer_length = static_cast<std::uint8_t>(length + 2U);

    select_accel(true);
    HAL_StatusTypeDef hal_status = HAL_OK;
    if (length == 1U) {
        hal_status = HAL_SPI_TransmitReceive(config_.spi->native_handle(),
                                             tx,
                                             rx,
                                             static_cast<std::uint16_t>(length + 2U),
                                             config_.timeout_ms);
    } else {
        hal_status = HAL_SPI_TransmitReceive(config_.spi->native_handle(),
                                             tx,
                                             rx,
                                             2U,
                                             config_.timeout_ms);
    }
    if ((hal_status == HAL_OK) && (length > 1U)) {
        hal_status = HAL_SPI_TransmitReceive(config_.spi->native_handle(),
                                             tx,
                                             &rx[2],
                                             length,
                                             config_.timeout_ms);
    }
    select_accel(false);
    debug_.last_accel_hal_status = static_cast<std::uint8_t>(hal_status);
    const std::uint8_t debug_length = (debug_.last_accel_transfer_length > sizeof(debug_.last_accel_rx)) ?
                                         static_cast<std::uint8_t>(sizeof(debug_.last_accel_rx)) :
                                         debug_.last_accel_transfer_length;
    std::memcpy(debug_.last_accel_rx, rx, debug_length);
    const bsp::Status status = map_hal_status(hal_status, "BMI088 accel SPI read failed");
    if (status != bsp::Status::ok) {
        return status;
    }

    std::memcpy(data, &rx[2], length);
    return set_error(bsp::Status::ok, "ok");
}

/**
 * @brief 从陀螺仪寄存器连续读取数据。
 */
bsp::Status BMI088::read_gyro_regs(std::uint8_t reg, std::uint8_t* data, std::uint16_t length)
{
    if ((data == nullptr) || (length == 0U) || (length > 15U)) {
        return set_error(bsp::Status::invalid_argument, "BMI088 gyro read buffer is invalid");
    }

    std::uint8_t tx[16] = {};
    std::uint8_t rx[16] = {};
    std::memset(tx, kSpiDummyByte, sizeof(tx));
    tx[0] = static_cast<std::uint8_t>(reg | kReadBit);
    debug_.last_gyro_reg = reg;
    debug_.last_gyro_transfer_length = static_cast<std::uint8_t>(length + 1U);

    select_gyro(true);
    HAL_StatusTypeDef hal_status = HAL_OK;
    if (length == 1U) {
        hal_status = HAL_SPI_TransmitReceive(config_.spi->native_handle(),
                                             tx,
                                             rx,
                                             static_cast<std::uint16_t>(length + 1U),
                                             config_.timeout_ms);
    } else {
        hal_status = HAL_SPI_TransmitReceive(config_.spi->native_handle(),
                                             tx,
                                             rx,
                                             1U,
                                             config_.timeout_ms);
    }
    if ((hal_status == HAL_OK) && (length > 1U)) {
        hal_status = HAL_SPI_TransmitReceive(config_.spi->native_handle(),
                                             tx,
                                             &rx[1],
                                             length,
                                             config_.timeout_ms);
    }
    select_gyro(false);
    debug_.last_gyro_hal_status = static_cast<std::uint8_t>(hal_status);
    const std::uint8_t debug_length = (debug_.last_gyro_transfer_length > sizeof(debug_.last_gyro_rx)) ?
                                         static_cast<std::uint8_t>(sizeof(debug_.last_gyro_rx)) :
                                         debug_.last_gyro_transfer_length;
    std::memcpy(debug_.last_gyro_rx, rx, debug_length);
    const bsp::Status status = map_hal_status(hal_status, "BMI088 gyro SPI read failed");
    if (status != bsp::Status::ok) {
        return status;
    }

    std::memcpy(data, &rx[1], length);
    return set_error(bsp::Status::ok, "ok");
}

/**
 * @brief 写入加速度计寄存器。
 */
bsp::Status BMI088::write_accel_reg(std::uint8_t reg, std::uint8_t value)
{
    std::uint8_t tx[2] = {static_cast<std::uint8_t>(reg & kWriteMask), value};
    select_accel(true);
    const HAL_StatusTypeDef hal_status = HAL_SPI_Transmit(config_.spi->native_handle(),
                                                          tx,
                                                          sizeof(tx),
                                                          config_.timeout_ms);
    select_accel(false);
    HAL_Delay(1U);
    return map_hal_status(hal_status, "BMI088 accel SPI write failed");
}

/**
 * @brief 写入陀螺仪寄存器。
 */
bsp::Status BMI088::write_gyro_reg(std::uint8_t reg, std::uint8_t value)
{
    std::uint8_t tx[2] = {static_cast<std::uint8_t>(reg & kWriteMask), value};
    select_gyro(true);
    const HAL_StatusTypeDef hal_status = HAL_SPI_Transmit(config_.spi->native_handle(),
                                                          tx,
                                                          sizeof(tx),
                                                          config_.timeout_ms);
    select_gyro(false);
    HAL_Delay(1U);
    return map_hal_status(hal_status, "BMI088 gyro SPI write failed");
}

/**
 * @brief 将一帧原始数据转换为物理量。
 */
void BMI088::convert_raw_to_scaled()
{
    const float accel_scale = accel_lsb_per_g();
    const float gyro_scale = gyro_lsb_per_dps();
    const float sensor_accel_x_g = static_cast<float>(raw_.accel_x) / accel_scale;
    const float sensor_accel_y_g = static_cast<float>(raw_.accel_y) / accel_scale;
    const float sensor_accel_z_g = static_cast<float>(raw_.accel_z) / accel_scale;
    const float sensor_gyro_x_rad_s = (static_cast<float>(raw_.gyro_x) / gyro_scale) * kDegreesToRadians;
    const float sensor_gyro_y_rad_s = (static_cast<float>(raw_.gyro_y) / gyro_scale) * kDegreesToRadians;
    const float sensor_gyro_z_rad_s = (static_cast<float>(raw_.gyro_z) / gyro_scale) * kDegreesToRadians;

    rotate_sensor_to_body(sensor_accel_x_g,
                          sensor_accel_y_g,
                          sensor_accel_z_g,
                          scaled_.accel_x_g,
                          scaled_.accel_y_g,
                          scaled_.accel_z_g);
    rotate_sensor_to_body(sensor_gyro_x_rad_s,
                          sensor_gyro_y_rad_s,
                          sensor_gyro_z_rad_s,
                          scaled_.gyro_x_rad_s,
                          scaled_.gyro_y_rad_s,
                          scaled_.gyro_z_rad_s);
    scaled_.temperature_c = (static_cast<float>(raw_.temperature_raw) * 0.125F) + 23.0F;
}

/**
 * @brief 复位陀螺仪零飘采样状态。
 */
void BMI088::reset_gyro_bias_sampling()
{
    gyro_bias_x_rad_s_ = 0.0F;
    gyro_bias_y_rad_s_ = 0.0F;
    gyro_bias_z_rad_s_ = 0.0F;
    gyro_bias_accumulator_x_rad_s_ = 0.0F;
    gyro_bias_accumulator_y_rad_s_ = 0.0F;
    gyro_bias_accumulator_z_rad_s_ = 0.0F;
    gyro_bias_sample_counter_ = 0U;
    gyro_bias_sample_completed_ = (config_.gyro_bias_sample_count == 0U);
}

/**
 * @brief 使用当前转换后的角速度累计陀螺仪零飘采样。
 */
void BMI088::update_gyro_bias_sampling()
{
    if (gyro_bias_sample_completed_) {
        return;
    }

    gyro_bias_accumulator_x_rad_s_ += scaled_.gyro_x_rad_s;
    gyro_bias_accumulator_y_rad_s_ += scaled_.gyro_y_rad_s;
    gyro_bias_accumulator_z_rad_s_ += scaled_.gyro_z_rad_s;
    ++gyro_bias_sample_counter_;

    if (gyro_bias_sample_counter_ >= config_.gyro_bias_sample_count) {
        const float sample_count = static_cast<float>(gyro_bias_sample_counter_);
        gyro_bias_x_rad_s_ = gyro_bias_accumulator_x_rad_s_ / sample_count;
        gyro_bias_y_rad_s_ = gyro_bias_accumulator_y_rad_s_ / sample_count;
        gyro_bias_z_rad_s_ = gyro_bias_accumulator_z_rad_s_ / sample_count;
        gyro_bias_sample_completed_ = true;
    }
}

/**
 * @brief 从当前角速度物理量中扣除已经完成采样的零飘。
 */
void BMI088::apply_gyro_bias()
{
    if (!gyro_bias_sample_completed_) {
        return;
    }

    scaled_.gyro_x_rad_s -= gyro_bias_x_rad_s_;
    scaled_.gyro_y_rad_s -= gyro_bias_y_rad_s_;
    scaled_.gyro_z_rad_s -= gyro_bias_z_rad_s_;
}

/**
 * @brief 使用安装旋转矩阵将传感器坐标系向量转换到车体坐标系。
 */
void BMI088::rotate_sensor_to_body(float sensor_x,
                                   float sensor_y,
                                   float sensor_z,
                                   float& body_x,
                                   float& body_y,
                                   float& body_z) const
{
    body_x = (config_.rotation_matrix[0][0] * sensor_x) +
             (config_.rotation_matrix[0][1] * sensor_y) +
             (config_.rotation_matrix[0][2] * sensor_z);
    body_y = (config_.rotation_matrix[1][0] * sensor_x) +
             (config_.rotation_matrix[1][1] * sensor_y) +
             (config_.rotation_matrix[1][2] * sensor_z);
    body_z = (config_.rotation_matrix[2][0] * sensor_x) +
             (config_.rotation_matrix[2][1] * sensor_y) +
             (config_.rotation_matrix[2][2] * sensor_z);
}

/**
 * @brief 检查原始数据是否明显异常。
 */
bsp::Status BMI088::validate_sample()
{
    if (all_zero(raw_.accel_x, raw_.accel_y, raw_.accel_z)) {
        return set_error(bsp::Status::no_message, "BMI088 accel sample is all zero");
    }
    const float temperature_c = (static_cast<float>(raw_.temperature_raw) * 0.125F) + 23.0F;
    if ((temperature_c < -104.0F) || (temperature_c > 150.0F)) {
        return set_error(bsp::Status::invalid_argument, "BMI088 temperature is out of datasheet range");
    }
    return set_error(bsp::Status::ok, "ok");
}

/**
 * @brief 返回当前加速度计量程下的 LSB/g 灵敏度。
 */
float BMI088::accel_lsb_per_g() const
{
    switch (config_.accel_range) {
    case AccelRange::g3:
        return 10920.0F;
    case AccelRange::g6:
        return 5460.0F;
    case AccelRange::g12:
        return 2730.0F;
    case AccelRange::g24:
    default:
        return 1365.0F;
    }
}

/**
 * @brief 返回当前陀螺仪量程下的 LSB/(deg/s) 灵敏度。
 */
float BMI088::gyro_lsb_per_dps() const
{
    switch (config_.gyro_range) {
    case GyroRange::dps2000:
        return 16.4F;
    case GyroRange::dps1000:
        return 32.8F;
    case GyroRange::dps500:
        return 65.6F;
    case GyroRange::dps250:
        return 131.2F;
    case GyroRange::dps125:
    default:
        return 262.4F;
    }
}

/**
 * @brief 拉低或拉高加速度计片选。
 */
void BMI088::select_accel(bool selected)
{
    HAL_GPIO_WritePin(config_.accel_cs_port,
                      config_.accel_cs_pin,
                      selected ? GPIO_PIN_RESET : GPIO_PIN_SET);
}

/**
 * @brief 拉低或拉高陀螺仪片选。
 */
void BMI088::select_gyro(bool selected)
{
    HAL_GPIO_WritePin(config_.gyro_cs_port,
                      config_.gyro_cs_pin,
                      selected ? GPIO_PIN_RESET : GPIO_PIN_SET);
}

/**
 * @brief 将 HAL 返回值转换为 BSP 状态并保存错误。
 */
bsp::Status BMI088::map_hal_status(HAL_StatusTypeDef status, const char* message)
{
    if (status == HAL_OK) {
        return set_error(bsp::Status::ok, "ok");
    }
    const std::uint32_t hal_error = HAL_SPI_GetError(config_.spi->native_handle());
    if (status == HAL_BUSY) {
        return set_error(bsp::Status::busy, message, hal_error);
    }
    if (status == HAL_TIMEOUT) {
        return set_error(bsp::Status::timeout, message, hal_error);
    }
    return set_error(bsp::Status::hal_error, message, hal_error);
}

/**
 * @brief 保存最近一次错误并返回同一个状态。
 */
bsp::Status BMI088::set_error(bsp::Status status, const char* message, std::uint32_t hal_error)
{
    last_error_.status = status;
    last_error_.message = message;
    last_error_.hal_error = hal_error;
    return status;
}

}  // namespace device
