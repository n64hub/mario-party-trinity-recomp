// What the program itself changes as the games run, for MP3's engine's rewind to put back with them (rewind_keep.h
// there, whose Keep does it for a file's variables): a guest's ROM, and a file of records.

#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <map>
#include <memory>
#include <vector>

#include "../lib/mario-party-3-recomp/lib/mario-party-engine/src/rewind_keep.h"

// A guest's ROM as the runtime has it, whose bytes a stand-in's minigame changes and puts back after. A copy holds the
// pages ever written, and is shared with the one before it until another is.
class KeptRom final : public mp_rewind::Kept {
public:
    KeptRom(uint8_t* const& rom, const size_t& size) : rom(rom), rom_size(size) {}

    // Before each write of the ROM: `size` bytes at `at`.
    void writes(size_t at, size_t size = 1) {
        for (size_t page = at / PAGE; page * PAGE < at + size; page++) {
            if (!own.contains(page)) {
                own.emplace(page, read(page));
            }
        }
        last.reset();
    }

    std::shared_ptr<const void> copy() const override {
        if (last == nullptr) {
            Pages now;
            for (const auto& [page, bytes] : own) {
                now.emplace(page, read(page));
            }
            last = std::make_shared<const Pages>(std::move(now));
        }
        return last;
    }

    void put_back(const void* copy) override {
        const Pages& then = *static_cast<const Pages*>(copy);
        for (const auto& [page, bytes] : own) {
            const auto was = then.find(page); // not there: first written since
            const std::vector<uint8_t>& from = was != then.end() ? was->second : bytes;
            std::memcpy(rom + page * PAGE, from.data(), from.size());
        }
        last.reset();
    }

private:
    static constexpr size_t PAGE = 4096;
    using Pages = std::map<size_t, std::vector<uint8_t>>;

    std::vector<uint8_t> read(size_t page) const {
        const size_t at = page * PAGE;
        return { rom + at, rom + std::min(at + PAGE, rom_size) };
    }

    uint8_t* const& rom;
    const size_t& rom_size;
    Pages own; // each page written, as it was before the first time
    mutable std::shared_ptr<const Pages> last;
};

// Records kept in a file: put back, the file is written again where they were others.
template <typename Records>
class KeptRecords final : public mp_rewind::Kept {
public:
    KeptRecords(Records& (*records)(), void (*save)()) : records(records), save(save) {}

    std::shared_ptr<const void> copy() const override {
        if (last == nullptr || *last != records()) {
            last = std::make_shared<const Records>(records());
        }
        return last;
    }

    void put_back(const void* copy) override {
        const Records& then = *static_cast<const Records*>(copy);
        if (then != records()) {
            records() = then;
            save();
        }
    }

private:
    Records& (*records)();
    void (*save)();
    mutable std::shared_ptr<const Records> last;
};
