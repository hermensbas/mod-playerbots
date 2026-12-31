/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_VALUETABLE_H
#define PLAYERBOTS_VALUETABLE_H

#include "Define.h"
#include <algorithm>
#include <cstring>
#include <string_view>
#include <utility>
#include <vector>

/// Finds a value of a bot by a hash of its name, its parameter and its type. A bot does this hundreds of times each
/// time that it thinks. The name itself is only needed the first time.
class ValueTable
{
public:
    // One address for each type. Not const: a linker can give one address to constants with the same content.
    template <class T>
    static inline char TYPE = 0;

    /// Adds a text to a hash.
    static uint64 Hash(uint64 hash, std::string_view text)
    {
        for (std::size_t i = 0; i < text.size(); i += sizeof(uint64))
        {
            uint64 part = 0;
            std::memcpy(&part, text.data() + i, std::min(sizeof(part), text.size() - i));
            hash = Hash(hash, part);
        }

        return Hash(hash, uint64(text.size()));
    }

    /// Adds a number to a hash.
    static uint64 Hash(uint64 hash, uint64 number)
    {
        hash = (hash ^ number) * 0x9E3779B97F4A7C15;
        return hash ^ (hash >> 32);
    }

    /// The value with this hash, or nullptr.
    void* Find(uint64 key) const
    {
        if (_slots.empty())
        {
            return nullptr;
        }

        std::size_t const last = _slots.size() - 1;
        for (std::size_t i = key & last; _slots[i].second; i = (i + 1) & last)
        {
            if (_slots[i].first == key)
            {
                return _slots[i].second;
            }
        }

        return nullptr;
    }

    /// Remembers a value. Makes the table larger when it gets full.
    void Add(uint64 key, void* value)
    {
        // At most half full, so a search ends soon.
        if (2 * (_count + 1) > _slots.size())
        {
            std::vector<Slot> old(std::max(MIN_SIZE, 2 * _slots.size()));
            std::swap(old, _slots);
            for (Slot const& slot : old)
            {
                if (slot.second)
                {
                    Insert(slot);
                }
            }
        }

        Insert({key, value});
        ++_count;
    }

    /// Forgets all values.
    void Clear()
    {
        _slots.clear();
        _count = 0;
    }

private:
    using Slot = std::pair<uint64, void*>;

    // A power of 2, as every size of the table.
    static constexpr std::size_t MIN_SIZE = 256;

    /// Puts a value on the first free place for its hash.
    void Insert(Slot const& slot)
    {
        std::size_t const last = _slots.size() - 1;
        std::size_t i = slot.first & last;
        while (_slots[i].second)
        {
            i = (i + 1) & last;
        }

        _slots[i] = slot;
    }

    std::vector<Slot> _slots;
    std::size_t _count = 0;
};

#endif
