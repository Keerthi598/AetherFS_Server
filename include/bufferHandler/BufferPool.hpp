#pragma once
#include <vector>
#include <mutex>
#include <optional>

class BufferPool {
public:
    explicit BufferPool(int size);
    ~BufferPool();

    BufferPool() = delete;
    BufferPool(const BufferPool& other) = delete;
    BufferPool& operator=(const BufferPool& other) = delete;

    enum class Errors {
        INSUFFICIENT_RESOURCES,
        MMAP_FAILED
    };

    [[nodiscard]] std::optional<Errors> pre_llocate();
    [[nodiscard]] std::optional<Errors> acquire(std::vector<void*> &bufferChunks, int size);
    [[nodiscard]] std::optional<Errors> release(std::vector<void*> &bufferChunks, int size);

private:
    std::vector<void*> bufferChunkPool_;
    std::mutex bufferPoolLock_;
};