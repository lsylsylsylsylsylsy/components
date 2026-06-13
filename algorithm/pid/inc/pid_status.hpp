#ifndef ALGORITHM_PID_STATUS_HPP_
#define ALGORITHM_PID_STATUS_HPP_

#include <cstdint>

namespace algorithm {

/**
 * @brief PID 控制器返回状态。
 */
enum class PidStatus : std::uint8_t {
    ok = 0,             /**< 操作成功。 */
    invalid_argument,   /**< 参数非法，例如空指针、限幅上下限反向或浮点数无效。 */
    not_ready,          /**< 控制器尚未初始化或节点尚未配置。 */
    overflow,           /**< 固定容量容器空间不足。 */
};

}  // namespace algorithm

#endif  // ALGORITHM_PID_STATUS_HPP_
