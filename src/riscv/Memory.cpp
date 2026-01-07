#include "Memory.hpp"
#include <utility>

// Implementation class definition
class Memory::Impl
{
public:
    // Memory regions
    std::array<uint8_t, MEMORY_SIZE> memory;
    std::array<uint8_t, VIDEO_MEMORY_SIZE> video_memory;
    std::array<uint8_t, ROM_SIZE> rom;
    std::array<uint8_t, IO_MEMORY_SIZE> io_memory;

    // Constructor - zero-initializes all memory regions
    Impl() : memory{}, video_memory{}, rom{}, io_memory{} {}

    // Helper to access memory regions
    template <size_t N>
    static const uint8_t *getMemoryRegion(size_t index,
                                          size_t region_start,
                                          size_t region_size,
                                          const std::array<uint8_t, N> &region_array,
                                          size_t &local_index)
    {
        if (index >= region_start && index < region_start + region_size)
        {
            local_index = index - region_start;
            return region_array.data();
        }
        return nullptr;
    }
};

// Memory constructor
Memory::Memory()
    : pImpl(std::make_unique<Memory::Impl>())
{
}

// Memory destructor
Memory::~Memory() = default;

// Copy constructor
Memory::Memory(const Memory &other)
    : pImpl(std::make_unique<Memory::Impl>(*other.pImpl))
{
}

// Copy assignment
Memory &Memory::operator=(const Memory &other)
{
    if (this != &other)
    {
        *pImpl = *other.pImpl;
    }
    return *this;
}

// Move constructor
Memory::Memory(Memory &&other) noexcept
    : pImpl(std::move(other.pImpl))
{
}

// Move assignment
Memory &Memory::operator=(Memory &&other) noexcept
{
    if (this != &other)
    {
        pImpl = std::move(other.pImpl);
    }
    return *this;
}

// Const version implements the unified addressing logic
const uint8_t &Memory::operator[](size_t index) const
{
    size_t local_index;
    const uint8_t *region;

    // Check each memory region in order
    if ((region = Impl::getMemoryRegion(index, 0, MEMORY_SIZE, pImpl->memory, local_index)))
        return region[local_index];

    if ((region = Impl::getMemoryRegion(index, VIDEO_MEMORY_OFFSET, VIDEO_MEMORY_SIZE, pImpl->video_memory, local_index)))
        return region[local_index];

    if ((region = Impl::getMemoryRegion(index, ROM_OFFSET, ROM_SIZE, pImpl->rom, local_index)))
        return region[local_index];

    if ((region = Impl::getMemoryRegion(index, IO_MEMORY_OFFSET, IO_MEMORY_SIZE, pImpl->io_memory, local_index)))
        return region[local_index];

    // Out of bounds - return dummy
    static const uint8_t dummy = 0;
    return dummy;
}

// Non-const version delegates to const version
uint8_t &Memory::operator[](size_t index)
{
    return const_cast<uint8_t &>(std::as_const(*this)[index]);
}

// Direct access to main memory
std::array<uint8_t, Memory::MEMORY_SIZE> &Memory::getMainMemory()
{
    return pImpl->memory;
}

const std::array<uint8_t, Memory::MEMORY_SIZE> &Memory::getMainMemory() const
{
    return pImpl->memory;
}

// Direct access to video memory
std::array<uint8_t, Memory::VIDEO_MEMORY_SIZE> &Memory::getVideoMemory()
{
    return pImpl->video_memory;
}

const std::array<uint8_t, Memory::VIDEO_MEMORY_SIZE> &Memory::getVideoMemory() const
{
    return pImpl->video_memory;
}

// Direct access to ROM
std::array<uint8_t, Memory::ROM_SIZE> &Memory::getROM()
{
    return pImpl->rom;
}

const std::array<uint8_t, Memory::ROM_SIZE> &Memory::getROM() const
{
    return pImpl->rom;
}

// Direct access to I/O memory
std::array<uint8_t, Memory::IO_MEMORY_SIZE> &Memory::getIOMemory()
{
    return pImpl->io_memory;
}

const std::array<uint8_t, Memory::IO_MEMORY_SIZE> &Memory::getIOMemory() const
{
    return pImpl->io_memory;
}
