// ============================================================================
// SAMVAD — Memory-Mapped File Support
// Zero-copy file reading for large MIDI/audio files
// ============================================================================
#pragma once

#include <string>
#include <cstddef>
#include <cstdint>
#include <memory>

namespace samvad
{

    /// Platform-independent memory-mapped file reader.
    /// Maps files into virtual memory for zero-copy access.
    /// Files up to 2GB are supported on 32-bit; unlimited on 64-bit.
    class MemoryMappedFile
    {
    public:
        MemoryMappedFile();
        ~MemoryMappedFile();

        // Non-copyable, movable
        MemoryMappedFile(const MemoryMappedFile &) = delete;
        MemoryMappedFile &operator=(const MemoryMappedFile &) = delete;
        MemoryMappedFile(MemoryMappedFile &&other) noexcept;
        MemoryMappedFile &operator=(MemoryMappedFile &&other) noexcept;

        /// Open and map a file. Returns false on failure.
        [[nodiscard]] bool open(const std::string &filePath);

        /// Close the mapping and release resources.
        void close();

        /// Is a file currently mapped?
        [[nodiscard]] bool isOpen() const;

        /// Get pointer to the mapped data.
        [[nodiscard]] const uint8_t *data() const;

        /// Get the file size in bytes.
        [[nodiscard]] size_t size() const;

        /// Get the file path.
        [[nodiscard]] const std::string &filePath() const;

        /// Read a range of bytes into a buffer (bounds-checked).
        /// Returns number of bytes actually read.
        [[nodiscard]] size_t readRange(size_t offset, size_t length,
                                       uint8_t *outBuffer) const;

        /// Get a sub-view of the mapped data (no copy).
        struct View
        {
            const uint8_t *data = nullptr;
            size_t size = 0;
        };

        /// Get a view of a portion of the file. Returns empty view if out of bounds.
        [[nodiscard]] View getView(size_t offset, size_t length) const;

    private:
        struct Impl;
        std::unique_ptr<Impl> impl_;
    };

} // namespace samvad
