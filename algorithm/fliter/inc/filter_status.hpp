#ifndef ALGORITHM_FILTER_STATUS_HPP_
#define ALGORITHM_FILTER_STATUS_HPP_

#include <cstdint>

namespace algorithm {

/**
 * @brief 滤波器通用返回状态。
 */
enum class FilterStatus : std::uint8_t {
    ok = 0,             /**< 操作成功。 */
    invalid_argument,   /**< 参数非法，例如空指针、长度为 0、采样周期非法或浮点数无效。 */
    not_ready,          /**< 滤波器尚未初始化。 */
    overflow,           /**< 配置长度超过固定容量。 */
};

}  // namespace algorithm

#endif  // ALGORITHM_FILTER_STATUS_HPP_
