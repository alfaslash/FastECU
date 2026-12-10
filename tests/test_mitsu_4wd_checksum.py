#!/usr/bin/env python3
"""Offline regression tests for Mitsubishi Outlander III 4WD MH8104F checksum core."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]

cpp_test = r'''
#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>

#include "modules/checksum/checksum_ecu_mitsu_mh8104_4wd_core.h"

using namespace ChecksumEcuMitsuMH81044wdCore;

static std::vector<uint8_t> make_valid_rom()
{
    std::vector<uint8_t> rom(ROM_SIZE, 0xFF);
    // Start marker at 0x08000 (0x5AA5) and end marker at 0x7FFFE (0xA55A)
    rom[START_MARKER_ADDR] = 0x5A;
    rom[START_MARKER_ADDR + 1] = 0xA5;
    rom[END_MARKER_ADDR] = 0xA5;
    rom[END_MARKER_ADDR + 1] = 0x5A;

    // Seed some realistic non-0xFF payload bytes
    rom[0x00BA86] = 0x01;
    rom[0x012340] = 0x12;
    rom[0x012341] = 0x34;
    rom[0x012342] = 0x56;
    rom[0x012343] = 0x78;

    // Balance word at 0x3FFC0 so sum == CHECKSUM_TARGET
    write_be32(rom.data(), BALANCE_ADDR, 0);
    const uint32_t sum = compute_sum(rom.data());
    write_be32(rom.data(), BALANCE_ADDR, CHECKSUM_TARGET - sum);
    assert(compute_sum(rom.data()) == CHECKSUM_TARGET);
    return rom;
}

int main()
{
    int cases = 0;

    // 1. Valid ROM is returned Unchanged and byte-for-byte identical
    {
        auto rom = make_valid_rom();
        const auto snapshot = rom;
        uint32_t before = 0;
        const auto res = correct(rom.data(), rom.size(), &before);
        assert(res == Result::Unchanged);
        assert(before == CHECKSUM_TARGET);
        assert(rom == snapshot);
        ++cases;
    }

    // 2. Single-byte edit (like Outlander III start_normal patch at 0x00BA86)
    {
        auto rom = make_valid_rom();
        const uint32_t old_balance = read_be32(rom.data(), BALANCE_ADDR);
        rom[0x00BA86] = 0x00; // -1 in byte 2 of BE32 word at 0x00BA84 => -0x00010000
        uint32_t before = 0;
        const auto res = correct(rom.data(), rom.size(), &before);
        assert(res == Result::Corrected);
        assert(before == CHECKSUM_TARGET - 0x00000100u);
        assert(read_be32(rom.data(), BALANCE_ADDR) == old_balance + 0x00000100u);
        assert(compute_sum(rom.data()) == CHECKSUM_TARGET);
        // Second pass must be Unchanged
        assert(correct(rom.data(), rom.size()) == Result::Unchanged);
        ++cases;
    }

    // 3. Multi-word edits with 32-bit wrap-around
    {
        auto rom = make_valid_rom();
        write_be32(rom.data(), 0x020000, 0x00000001u);
        write_be32(rom.data(), 0x040000, 0x80000000u);
        write_be32(rom.data(), 0x060000, 0x7FFFFFFFu);
        const auto res = correct(rom.data(), rom.size());
        assert(res == Result::Corrected);
        assert(compute_sum(rom.data()) == CHECKSUM_TARGET);
        assert(correct(rom.data(), rom.size()) == Result::Unchanged);
        ++cases;
    }

    // 4. Boot block (0x0000..0x7FFF) edits do not affect main-flash checksum
    {
        auto rom = make_valid_rom();
        rom[0x0000] = 0x11;
        rom[0x7FFF] = 0x22;
        assert(correct(rom.data(), rom.size()) == Result::Unchanged);
        ++cases;
    }

    // 5. Invalid sizes rejected without mutating buffer
    {
        std::vector<uint8_t> short_rom(0x78000, 0xFF);
        const auto snap = short_rom;
        assert(correct(short_rom.data(), short_rom.size()) == Result::InvalidLayout);
        assert(short_rom == snap);

        std::vector<uint8_t> long_rom(ROM_SIZE + 4, 0xFF);
        assert(correct(long_rom.data(), long_rom.size()) == Result::InvalidLayout);
        assert(correct(nullptr, ROM_SIZE) == Result::InvalidLayout);
        ++cases;
    }

    // 6. Invalid start marker (0x8000 != 0x5AA5) rejected without mutating buffer
    {
        auto rom = make_valid_rom();
        rom[START_MARKER_ADDR] = 0x00;
        const auto snap = rom;
        assert(correct(rom.data(), rom.size()) == Result::InvalidLayout);
        assert(rom == snap);
        ++cases;
    }

    // 7. Invalid end marker (0x7FFFE != 0xA55A) rejected without mutating buffer
    {
        auto rom = make_valid_rom();
        rom[END_MARKER_ADDR + 1] = 0x00;
        const auto snap = rom;
        assert(correct(rom.data(), rom.size()) == Result::InvalidLayout);
        assert(rom == snap);
        ++cases;
    }

    std::cout << "PASS " << cases << "/" << cases
              << " Mitsubishi 4WD MH8104F checksum scenarios\n";
    return 0;
}
'''

with tempfile.TemporaryDirectory() as d:
    p = Path(d)
    src = p / 'test_mitsu_4wd_checksum.cpp'
    exe = p / 'test_mitsu_4wd_checksum'
    src.write_text(cpp_test, encoding='utf-8')
    for std in ('-std=c++11', '-std=c++17'):
        subprocess.run(
            ['g++', std, '-Wall', '-Wextra', '-Werror',
             '-I', str(root), str(src), '-o', str(exe)],
            check=True,
        )
        subprocess.run([str(exe)], check=True)
