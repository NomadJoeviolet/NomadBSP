#pragma once

#include <cstdint>

namespace bsp::platform::st::series {
// 系列标签不依赖 HAL。具体型号和 SDK 仍由工程的编译配置选择。
struct F0 {};
struct F1 {};
struct F2 {};
struct F3 {};
struct F4 {};
struct F7 {};
struct G0 {};
struct G4 {};
struct H5 {};
struct H7 {};
struct H7RS {};
} // namespace bsp::platform::st::series

namespace bsp::platform::st::detail {

enum class DmaArch : std::uint8_t { classic, gpdma };
enum class SpiArch : std::uint8_t { v1_apb1, v1_apb12, v3 };
enum class I2cArch : std::uint8_t { v1, v2 };
enum class FdcanArch : std::uint8_t { none, ccu, sramcan };

template<class SeriesT>
struct SeriesTraits;

template<>
struct SeriesTraits<series::F0> {
    static constexpr DmaArch dma = DmaArch::classic;
    static constexpr SpiArch spi = SpiArch::v1_apb1;
    static constexpr I2cArch i2c = I2cArch::v2;
    static constexpr FdcanArch fdcan = FdcanArch::none;
};

template<>
struct SeriesTraits<series::F1> {
    static constexpr DmaArch dma = DmaArch::classic;
    static constexpr SpiArch spi = SpiArch::v1_apb12;
    static constexpr I2cArch i2c = I2cArch::v1;
    static constexpr FdcanArch fdcan = FdcanArch::none;
};

template<>
struct SeriesTraits<series::F2> {
    static constexpr DmaArch dma = DmaArch::classic;
    static constexpr SpiArch spi = SpiArch::v1_apb12;
    static constexpr I2cArch i2c = I2cArch::v1;
    static constexpr FdcanArch fdcan = FdcanArch::none;
};

template<>
struct SeriesTraits<series::F3> {
    static constexpr DmaArch dma = DmaArch::classic;
    static constexpr SpiArch spi = SpiArch::v1_apb12;
    static constexpr I2cArch i2c = I2cArch::v2;
    static constexpr FdcanArch fdcan = FdcanArch::none;
};

template<>
struct SeriesTraits<series::F4> {
    static constexpr DmaArch dma = DmaArch::classic;
    static constexpr SpiArch spi = SpiArch::v1_apb12;
    static constexpr I2cArch i2c = I2cArch::v1;
    static constexpr FdcanArch fdcan = FdcanArch::none;
};

template<>
struct SeriesTraits<series::F7> {
    static constexpr DmaArch dma = DmaArch::classic;
    static constexpr SpiArch spi = SpiArch::v1_apb12;
    static constexpr I2cArch i2c = I2cArch::v2;
    static constexpr FdcanArch fdcan = FdcanArch::none;
};

template<>
struct SeriesTraits<series::G0> {
    static constexpr DmaArch dma = DmaArch::classic;
    static constexpr SpiArch spi = SpiArch::v1_apb1;
    static constexpr I2cArch i2c = I2cArch::v2;
    static constexpr FdcanArch fdcan = FdcanArch::sramcan;
};

template<>
struct SeriesTraits<series::G4> {
    static constexpr DmaArch dma = DmaArch::classic;
    static constexpr SpiArch spi = SpiArch::v1_apb12;
    static constexpr I2cArch i2c = I2cArch::v2;
    static constexpr FdcanArch fdcan = FdcanArch::sramcan;
};

template<>
struct SeriesTraits<series::H5> {
    static constexpr DmaArch dma = DmaArch::gpdma;
    static constexpr SpiArch spi = SpiArch::v3;
    static constexpr I2cArch i2c = I2cArch::v2;
    static constexpr FdcanArch fdcan = FdcanArch::sramcan;
};

template<>
struct SeriesTraits<series::H7> {
    static constexpr DmaArch dma = DmaArch::classic;
    static constexpr SpiArch spi = SpiArch::v3;
    static constexpr I2cArch i2c = I2cArch::v2;
    static constexpr FdcanArch fdcan = FdcanArch::ccu;
};

template<>
struct SeriesTraits<series::H7RS> {
    static constexpr DmaArch dma = DmaArch::gpdma;
    static constexpr SpiArch spi = SpiArch::v3;
    static constexpr I2cArch i2c = I2cArch::v2;
    static constexpr FdcanArch fdcan = FdcanArch::sramcan;
};

} // namespace bsp::platform::st::detail
