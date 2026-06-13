#include "sdio.hpp"

#if BSP_HAS_SDIO

namespace bsp::stm32 {

SdBlockDevice::SdBlockDevice(SD_HandleTypeDef& handle)
    : handle_(&handle),
      last_error_{Status::ok, 0U, "ok"}
{
}

Status SdBlockDevice::read_blocks(std::uint8_t* data,
                                  std::uint32_t block_address,
                                  std::uint32_t block_count,
                                  std::uint32_t timeout_ms)
{
    Status status = validate_blocks(data, block_count);
    if (status != Status::ok) {
        return status;
    }
    return map_hal_status(HAL_SD_ReadBlocks(handle_, data, block_address, block_count, timeout_ms),
                          "HAL_SD_ReadBlocks failed");
}

Status SdBlockDevice::write_blocks(const std::uint8_t* data,
                                   std::uint32_t block_address,
                                   std::uint32_t block_count,
                                   std::uint32_t timeout_ms)
{
    Status status = validate_blocks(data, block_count);
    if (status != Status::ok) {
        return status;
    }
    return map_hal_status(HAL_SD_WriteBlocks(handle_,
                                             const_cast<std::uint8_t*>(data),
                                             block_address,
                                             block_count,
                                             timeout_ms),
                          "HAL_SD_WriteBlocks failed");
}

Status SdBlockDevice::erase(std::uint32_t start_block, std::uint32_t end_block)
{
    if ((handle_ == nullptr) || (end_block < start_block)) {
        return set_error(Status::invalid_argument, "SD erase range is invalid");
    }
    return map_hal_status(HAL_SD_Erase(handle_, start_block, end_block), "HAL_SD_Erase failed");
}

Status SdBlockDevice::get_card_info(HAL_SD_CardInfoTypeDef& info)
{
    if (handle_ == nullptr) {
        return set_error(Status::invalid_argument, "SD handle is null");
    }
    return map_hal_status(HAL_SD_GetCardInfo(handle_, &info), "HAL_SD_GetCardInfo failed");
}

Error SdBlockDevice::last_error() const
{
    return last_error_;
}

SD_HandleTypeDef* SdBlockDevice::native_handle() const
{
    return handle_;
}

Status SdBlockDevice::validate_blocks(const void* data, std::uint32_t block_count) const
{
    if ((handle_ == nullptr) || (data == nullptr) || (block_count == 0U)) {
        return const_cast<SdBlockDevice*>(this)->set_error(Status::invalid_argument, "SD block request is invalid");
    }
    return const_cast<SdBlockDevice*>(this)->set_error(Status::ok, "ok");
}

Status SdBlockDevice::set_error(Status status, const char* message, std::uint32_t hal_error)
{
    last_error_ = Error{status, hal_error, message};
    return status;
}

Status SdBlockDevice::map_hal_status(HAL_StatusTypeDef status, const char* message)
{
    switch (status) {
    case HAL_OK:
        return set_error(Status::ok, "ok");
    case HAL_BUSY:
        return set_error(Status::busy, message, handle_ == nullptr ? 0U : HAL_SD_GetError(handle_));
    case HAL_TIMEOUT:
        return set_error(Status::timeout, message, handle_ == nullptr ? 0U : HAL_SD_GetError(handle_));
    case HAL_ERROR:
    default:
        return set_error(Status::hal_error, message, handle_ == nullptr ? 0U : HAL_SD_GetError(handle_));
    }
}

}  // namespace bsp::stm32

#endif  // BSP_HAS_SDIO
