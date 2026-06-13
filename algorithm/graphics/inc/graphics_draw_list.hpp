#ifndef ALGORITHM_GRAPHICS_DRAW_LIST_HPP_
#define ALGORITHM_GRAPHICS_DRAW_LIST_HPP_

#include "graphics_command.hpp"

#include <cstddef>

namespace algorithm::graphics {

struct DrawListView {
    const Command* commands = nullptr;
    std::size_t count = 0U;
};

Status validate_draw_list(const DrawListView& list, const RenderCaps& caps);

/**
 * @brief 固定容量绘制命令列表，适合 MCU 场景避免动态内存。
 *
 * @tparam MaxCommands 最大命令数量。
 */
template <std::size_t MaxCommands>
class FixedDrawList {
public:
    FixedDrawList() = default;

    Status push(const Command& command)
    {
        if (!is_valid(command)) {
            return Status::invalid_argument;
        }
        if (count_ >= MaxCommands) {
            return Status::overflow;
        }
        commands_[count_] = command;
        ++count_;
        return Status::ok;
    }

    void clear()
    {
        count_ = 0U;
    }

    const Command* data() const
    {
        return commands_;
    }

    Command* data()
    {
        return commands_;
    }

    std::size_t size() const
    {
        return count_;
    }

    constexpr std::size_t capacity() const
    {
        return MaxCommands;
    }

    bool empty() const
    {
        return count_ == 0U;
    }

    DrawListView view() const
    {
        return DrawListView{commands_, count_};
    }

    const Command& operator[](std::size_t index) const
    {
        return commands_[index];
    }

private:
    Command commands_[MaxCommands]{};
    std::size_t count_ = 0U;
};

}  // namespace algorithm::graphics

#endif  // ALGORITHM_GRAPHICS_DRAW_LIST_HPP_
