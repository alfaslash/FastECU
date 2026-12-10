#ifndef CHECKSUM_ECU_MITSU_MH8104_4WD_CORE_H
#define CHECKSUM_ECU_MITSU_MH8104_4WD_CORE_H

#include <cstddef>
#include <cstdint>

/*
 * Checksum verification and correction for Mitsubishi Outlander III 4WD / S-AWC
 * ECUs based on Melco M32R (MH8104F, 512 KB: e.g. 8631A955-B / RMF701,
 * 8631B94400 / RMF720, 8631B94500 / RMF721).
 *
 * Flash layout:
 *  - Boot block:    0x00000..0x07FFF (not modified by application flashing)
 *  - Main flash:    0x08000..0x7FFFF
 *  - Start marker:  0x5AA5 at 0x08000 (BE16)
 *  - End marker:    0xA55A at 0x7FFFE (BE16)
 *  - Balance word:  0x3FFC0 (BE32)
 *  - Checksum rule: sum of 32-bit big-endian words over [0x08000, 0x80000)
 *                   modulo 2^32 must equal 0x5AA55AA5.
 *
 * Header-only C++11 core (no Qt dependency) for offline unit testing.
 */
namespace ChecksumEcuMitsuMH81044wdCore
{
    static constexpr std::size_t ROM_SIZE = 0x80000;
    static constexpr std::size_t FLASH_START = 0x08000;
    static constexpr std::size_t START_MARKER_ADDR = 0x08000;
    static constexpr std::size_t END_MARKER_ADDR = 0x7FFFE;
    static constexpr std::size_t BALANCE_ADDR = 0x3FFC0;
    static constexpr uint16_t START_MARKER = 0x5AA5;
    static constexpr uint16_t END_MARKER = 0xA55A;
    static constexpr uint32_t CHECKSUM_TARGET = 0x5AA55AA5u;

    enum class Result
    {
        Unchanged,
        Corrected,
        InvalidLayout,
        VerificationFailed
    };

    inline uint16_t read_be16(const uint8_t *data, std::size_t offset)
    {
        return static_cast<uint16_t>(
            (static_cast<uint16_t>(data[offset]) << 8) |
            static_cast<uint16_t>(data[offset + 1]));
    }

    inline uint32_t read_be32(const uint8_t *data, std::size_t offset)
    {
        return (static_cast<uint32_t>(data[offset]) << 24) |
               (static_cast<uint32_t>(data[offset + 1]) << 16) |
               (static_cast<uint32_t>(data[offset + 2]) << 8) |
               static_cast<uint32_t>(data[offset + 3]);
    }

    inline void write_be32(uint8_t *data, std::size_t offset, uint32_t value)
    {
        data[offset] = static_cast<uint8_t>((value >> 24) & 0xFFu);
        data[offset + 1] = static_cast<uint8_t>((value >> 16) & 0xFFu);
        data[offset + 2] = static_cast<uint8_t>((value >> 8) & 0xFFu);
        data[offset + 3] = static_cast<uint8_t>(value & 0xFFu);
    }

    inline bool validate_layout(const uint8_t *data, std::size_t size)
    {
        if (!data || size != ROM_SIZE)
            return false;
        if (read_be16(data, START_MARKER_ADDR) != START_MARKER)
            return false;
        if (read_be16(data, END_MARKER_ADDR) != END_MARKER)
            return false;
        return true;
    }

    inline uint32_t compute_sum(const uint8_t *data)
    {
        uint32_t sum = 0;
        for (std::size_t i = FLASH_START; i < ROM_SIZE; i += 4)
            sum += read_be32(data, i);
        return sum;
    }

    inline Result correct(uint8_t *data, std::size_t size, uint32_t *calculated_before = nullptr)
    {
        if (!validate_layout(data, size))
            return Result::InvalidLayout;

        const uint32_t sum = compute_sum(data);
        if (calculated_before)
            *calculated_before = sum;

        if (sum == CHECKSUM_TARGET)
            return Result::Unchanged;

        const uint32_t old_balance = read_be32(data, BALANCE_ADDR);
        const uint32_t new_balance = old_balance + (CHECKSUM_TARGET - sum);
        write_be32(data, BALANCE_ADDR, new_balance);

        if (compute_sum(data) != CHECKSUM_TARGET)
        {
            write_be32(data, BALANCE_ADDR, old_balance);
            return Result::VerificationFailed;
        }
        return Result::Corrected;
    }
}

#endif // CHECKSUM_ECU_MITSU_MH8104_4WD_CORE_H
