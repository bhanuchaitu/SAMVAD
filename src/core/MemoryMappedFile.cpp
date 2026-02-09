// ============================================================================
// SAMVAD — MemoryMappedFile.cpp
// Platform-specific memory mapping implementation
// ============================================================================
#include "samvad/core/MemoryMappedFile.h"

#include <algorithm>
#include <cstring>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#endif

namespace samvad
{

    struct MemoryMappedFile::Impl
    {
        std::string filePath;
        const uint8_t *mappedData = nullptr;
        size_t fileSize = 0;
        bool isOpen = false;

#ifdef _WIN32
        HANDLE fileHandle = INVALID_HANDLE_VALUE;
        HANDLE mappingHandle = nullptr;
#else
        int fd = -1;
#endif

        ~Impl() { close(); }

        bool open(const std::string &path)
        {
            if (isOpen)
                close();
            filePath = path;

#ifdef _WIN32
            // Windows: CreateFile + CreateFileMapping + MapViewOfFile
            fileHandle = CreateFileA(
                path.c_str(),
                GENERIC_READ,
                FILE_SHARE_READ,
                nullptr,
                OPEN_EXISTING,
                FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN,
                nullptr);
            if (fileHandle == INVALID_HANDLE_VALUE)
                return false;

            LARGE_INTEGER size;
            if (!GetFileSizeEx(fileHandle, &size))
            {
                CloseHandle(fileHandle);
                fileHandle = INVALID_HANDLE_VALUE;
                return false;
            }
            fileSize = static_cast<size_t>(size.QuadPart);

            if (fileSize == 0)
            {
                // Can't map empty files
                CloseHandle(fileHandle);
                fileHandle = INVALID_HANDLE_VALUE;
                isOpen = true;
                return true;
            }

            mappingHandle = CreateFileMappingA(
                fileHandle,
                nullptr,
                PAGE_READONLY,
                size.HighPart,
                size.LowPart,
                nullptr);
            if (!mappingHandle)
            {
                CloseHandle(fileHandle);
                fileHandle = INVALID_HANDLE_VALUE;
                return false;
            }

            mappedData = static_cast<const uint8_t *>(
                MapViewOfFile(mappingHandle, FILE_MAP_READ, 0, 0, 0));
            if (!mappedData)
            {
                CloseHandle(mappingHandle);
                CloseHandle(fileHandle);
                mappingHandle = nullptr;
                fileHandle = INVALID_HANDLE_VALUE;
                return false;
            }
#else
            // POSIX: open + fstat + mmap
            fd = ::open(path.c_str(), O_RDONLY);
            if (fd < 0)
                return false;

            struct stat st{};
            if (fstat(fd, &st) != 0)
            {
                ::close(fd);
                fd = -1;
                return false;
            }
            fileSize = static_cast<size_t>(st.st_size);

            if (fileSize == 0)
            {
                ::close(fd);
                fd = -1;
                isOpen = true;
                return true;
            }

            void *mapped = mmap(nullptr, fileSize, PROT_READ, MAP_PRIVATE, fd, 0);
            if (mapped == MAP_FAILED)
            {
                ::close(fd);
                fd = -1;
                return false;
            }

            // Advise sequential access for performance
            madvise(mapped, fileSize, MADV_SEQUENTIAL);

            mappedData = static_cast<const uint8_t *>(mapped);
#endif
            isOpen = true;
            return true;
        }

        void close()
        {
            if (!isOpen)
                return;

#ifdef _WIN32
            if (mappedData)
            {
                UnmapViewOfFile(mappedData);
                mappedData = nullptr;
            }
            if (mappingHandle)
            {
                CloseHandle(mappingHandle);
                mappingHandle = nullptr;
            }
            if (fileHandle != INVALID_HANDLE_VALUE)
            {
                CloseHandle(fileHandle);
                fileHandle = INVALID_HANDLE_VALUE;
            }
#else
            if (mappedData && fileSize > 0)
            {
                munmap(const_cast<uint8_t *>(mappedData), fileSize);
                mappedData = nullptr;
            }
            if (fd >= 0)
            {
                ::close(fd);
                fd = -1;
            }
#endif
            isOpen = false;
            fileSize = 0;
        }
    };

    MemoryMappedFile::MemoryMappedFile()
        : impl_(std::make_unique<Impl>())
    {
    }

    MemoryMappedFile::~MemoryMappedFile() = default;

    MemoryMappedFile::MemoryMappedFile(MemoryMappedFile &&other) noexcept
        : impl_(std::move(other.impl_))
    {
        other.impl_ = std::make_unique<Impl>();
    }

    MemoryMappedFile &MemoryMappedFile::operator=(MemoryMappedFile &&other) noexcept
    {
        if (this != &other)
        {
            impl_ = std::move(other.impl_);
            other.impl_ = std::make_unique<Impl>();
        }
        return *this;
    }

    bool MemoryMappedFile::open(const std::string &filePath)
    {
        return impl_->open(filePath);
    }

    void MemoryMappedFile::close()
    {
        impl_->close();
    }

    bool MemoryMappedFile::isOpen() const
    {
        return impl_->isOpen;
    }

    const uint8_t *MemoryMappedFile::data() const
    {
        return impl_->mappedData;
    }

    size_t MemoryMappedFile::size() const
    {
        return impl_->fileSize;
    }

    const std::string &MemoryMappedFile::filePath() const
    {
        return impl_->filePath;
    }

    size_t MemoryMappedFile::readRange(size_t offset, size_t length,
                                       uint8_t *outBuffer) const
    {
        if (!impl_->isOpen || !impl_->mappedData || !outBuffer)
            return 0;

        if (offset >= impl_->fileSize)
            return 0;

        size_t available = impl_->fileSize - offset;
        size_t toRead = std::min(length, available);
        std::memcpy(outBuffer, impl_->mappedData + offset, toRead);
        return toRead;
    }

    MemoryMappedFile::View MemoryMappedFile::getView(size_t offset, size_t length) const
    {
        if (!impl_->isOpen || !impl_->mappedData)
            return {nullptr, 0};

        if (offset >= impl_->fileSize)
            return {nullptr, 0};

        size_t available = impl_->fileSize - offset;
        size_t viewSize = std::min(length, available);
        return {impl_->mappedData + offset, viewSize};
    }

} // namespace samvad
