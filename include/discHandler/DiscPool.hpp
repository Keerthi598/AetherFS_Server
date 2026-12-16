#pragma once
#include "filesystem"
#include <vector>
#include <mutex>
#include <optional>
#include <array>

// DISC_SPACE_DIR
namespace Paths {
    const std::filesystem::path DISC_SPACE_PATH =
        std::filesystem::path(DISC_SPACE_DIR);
};

struct FileData {
    int file_fd_{-1};
    void* region_fd_{};
    std::array<char, 16> file_name_{};
};

class DiscPool {
public:
    DiscPool(int size);
    ~DiscPool();

    DiscPool() = delete;
    DiscPool(const DiscPool &other) = delete;
    DiscPool& operator=(const DiscPool& other) = delete;

    enum class Errors {
        MMAP_FAILED,
        FILE_OPEN_FAILED,
        INSUFFICIENT_RESOURCES
    };

    std::optional<Errors> pre_allocate();
    std::optional<Errors> acquire(std::vector<FileData> &file_chunks, int size);
    std::optional<Errors> release(std::vector<FileData> &file_chunks, int size);
    

private:
    std::vector<FileData> discPool_;
    std::mutex discPoolLock_;
};