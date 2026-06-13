#include "graphics_types.hpp"

namespace algorithm::graphics {

bool is_empty(const Rect& rect)
{
    return (rect.w <= 0.0F) || (rect.h <= 0.0F);
}

bool contains(const Rect& rect, Point point)
{
    return !is_empty(rect) &&
           (point.x >= rect.x) &&
           (point.y >= rect.y) &&
           (point.x <= (rect.x + rect.w)) &&
           (point.y <= (rect.y + rect.h));
}

bool intersects(const Rect& lhs, const Rect& rhs)
{
    if (is_empty(lhs) || is_empty(rhs)) {
        return false;
    }
    return (lhs.x < (rhs.x + rhs.w)) &&
           ((lhs.x + lhs.w) > rhs.x) &&
           (lhs.y < (rhs.y + rhs.h)) &&
           ((lhs.y + lhs.h) > rhs.y);
}

Rect intersection(const Rect& lhs, const Rect& rhs)
{
    if (!intersects(lhs, rhs)) {
        return Rect{};
    }

    const float x0 = (lhs.x > rhs.x) ? lhs.x : rhs.x;
    const float y0 = (lhs.y > rhs.y) ? lhs.y : rhs.y;
    const float x1 = ((lhs.x + lhs.w) < (rhs.x + rhs.w)) ? (lhs.x + lhs.w) : (rhs.x + rhs.w);
    const float y1 = ((lhs.y + lhs.h) < (rhs.y + rhs.h)) ? (lhs.y + lhs.h) : (rhs.y + rhs.h);
    return Rect{.x = x0, .y = y0, .w = x1 - x0, .h = y1 - y0};
}

bool supports(const RenderCaps& renderer, const CommandCaps& required)
{
    if (required.color && !renderer.color) {
        return false;
    }
    if (required.alpha && !renderer.alpha) {
        return false;
    }
    if (required.transform && !renderer.transform) {
        return false;
    }
    if (required.clip && !renderer.clip) {
        return false;
    }
    if (required.bitmap && !renderer.bitmap) {
        return false;
    }
    if (required.path && !renderer.path) {
        return false;
    }
    if (required.gradient && !renderer.gradient) {
        return false;
    }
    if (required.rich_text && !renderer.rich_text) {
        return false;
    }
    if (required.svg && !renderer.svg) {
        return false;
    }
    if (required.lottie && !renderer.lottie) {
        return false;
    }
    return true;
}

}  // namespace algorithm::graphics
