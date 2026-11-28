#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_FDCAN_ENABLED

#include <array>
#include "BSP/interface/types.hpp"
#include "BSP/interface/peripheral/fdcan/types.hpp"

namespace bsp::platform::st {

// 纯帧头转换层：公共帧头与 HAL 帧头互转，不读写配置或报文载荷。
struct FdcanCodec {
    // 所支持的 HAL 版本使用原始 DLC 编码；不同编码的 SDK 应明确拒绝编译。
    static_assert(FDCAN_DLC_BYTES_1 == 1U && FDCAN_DLC_BYTES_64 == 15U,
                  "FdcanCodec requires unshifted HAL DLC constants");

    static constexpr Status encode(const fdcan::FrameHeader& header, FDCAN_TxHeaderTypeDef& native) noexcept {
        if (!fdcan::isValidFdcanFrame(header)) return Status::error;
        std::uint32_t dlc = 0;
        while (dlc < payloadLengths.size() && payloadLengths[dlc] != header.length) ++dlc;

        native = {};
        native.Identifier = header.id;
        native.IdType = header.id_type == fdcan::IdType::standard ? FDCAN_STANDARD_ID : FDCAN_EXTENDED_ID;
        native.TxFrameType = header.frame_type == fdcan::FrameType::data ? FDCAN_DATA_FRAME : FDCAN_REMOTE_FRAME;
        native.DataLength = dlc;
        native.FDFormat = header.format == fdcan::FrameFormat::classic ? FDCAN_CLASSIC_CAN : FDCAN_FD_CAN;
        native.BitRateSwitch = header.format == fdcan::FrameFormat::fd_brs ? FDCAN_BRS_ON : FDCAN_BRS_OFF;
        native.ErrorStateIndicator = FDCAN_ESI_ACTIVE;
        native.TxEventFifoControl = FDCAN_STORE_TX_EVENTS;//开启了发送产生的事件记录
        return Status::ok;
    }

    static constexpr Status decode(const FDCAN_RxHeaderTypeDef& native, fdcan::FrameHeader& header) noexcept {
        if (native.DataLength >= payloadLengths.size()) return Status::error;
        fdcan::FrameHeader result{};
        result.id = native.Identifier;
        result.length = payloadLengths[native.DataLength];
        switch (native.IdType) {
        case FDCAN_STANDARD_ID: result.id_type = fdcan::IdType::standard; break;
        case FDCAN_EXTENDED_ID: result.id_type = fdcan::IdType::extended; break;
        default: return Status::error;
        }
        switch (native.RxFrameType) {
        case FDCAN_DATA_FRAME: result.frame_type = fdcan::FrameType::data; break;
        case FDCAN_REMOTE_FRAME: result.frame_type = fdcan::FrameType::remote; break;
        default: return Status::error;
        }
        switch (native.FDFormat) {
        case FDCAN_CLASSIC_CAN:
            result.format = fdcan::FrameFormat::classic;
            break;
        case FDCAN_FD_CAN:
            result.format = native.BitRateSwitch == FDCAN_BRS_ON ? fdcan::FrameFormat::fd_brs : fdcan::FrameFormat::fd;
            break;
        default: return Status::error;
        }
        // 控制器读回的帧已由硬件校验；这里只做编码映射，不再重复检查帧合法性。
        header = result;
        return Status::ok;
    }

private:
    // HAL 的 DLC 常量为原始编码 0..15；公共帧头始终使用字节数。
    inline static constexpr std::array<std::uint8_t, 16> payloadLengths{
        0, 1, 2, 3, 4, 5, 6, 7, 8, 12, 16, 20, 24, 32, 48, 64};
};

} // namespace bsp::platform::st

#endif // BSP_ST_FDCAN_ENABLED
