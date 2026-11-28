#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_CAN_ENABLED

#include "BSP/interface/peripheral/can/types.hpp"
#include "BSP/interface/types.hpp"

namespace bsp::platform::st {

// 只转换帧头；不访问硬件，不保存或复制载荷。
struct CanCodec {
    static constexpr Status encode(const can::FrameHeader& header, CAN_TxHeaderTypeDef& native) noexcept {
        if (!can::isValidCanFrame(header)) return Status::error;
        native = {};
        if (header.id_type == can::IdType::standard) native.StdId = header.id;
        else native.ExtId = header.id;
        native.IDE = header.id_type == can::IdType::standard ? CAN_ID_STD : CAN_ID_EXT;
        native.RTR = header.frame_type == can::FrameType::data ? CAN_RTR_DATA : CAN_RTR_REMOTE;
        native.DLC = header.length;
        native.TransmitGlobalTime = DISABLE; // 不允许时间戳替换载荷中的字节。
        return Status::ok;
    }

    static constexpr Status decode(const CAN_RxHeaderTypeDef& native, can::FrameHeader& header) noexcept {
        if (native.DLC > 8U) return Status::error;
        can::FrameHeader result{};
        switch (native.IDE) {
        case CAN_ID_STD: result.id_type = can::IdType::standard; result.id = native.StdId; break;
        case CAN_ID_EXT: result.id_type = can::IdType::extended; result.id = native.ExtId; break;
        default: return Status::error;
        }
        switch (native.RTR) {
        case CAN_RTR_DATA: result.frame_type = can::FrameType::data; break;
        case CAN_RTR_REMOTE: result.frame_type = can::FrameType::remote; break;
        default: return Status::error;
        }
        result.length = static_cast<std::uint8_t>(native.DLC);
        header = result;
        return Status::ok;
    }
};

} // namespace bsp::platform::st

#endif // BSP_ST_CAN_ENABLED
