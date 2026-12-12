#include "BufferPool.hpp"
#include <sys/mman.h>
#include <unistd.h>
#include <cstddef>
#include <cstdio>

// 4 MiB
constexpr size_t PROJECT_PAGE_SIZE = 4 * 1024 * 1024;

BufferPool::BufferPool(int size)
    : bufferChunkPool_(size, nullptr) {

}

BufferPool::~BufferPool() {
    for (auto region : bufferChunkPool_) {
        if (region != nullptr)
            munmap(region, PROJECT_PAGE_SIZE);
    }
}

auto BufferPool::pre_llocate()
    -> std::optional<Errors> 
{
    for (int i = 0; i < bufferChunkPool_.size(); ++i) {
        void* region = mmap(
            nullptr,
            PROJECT_PAGE_SIZE,
            PROT_READ | PROT_WRITE,
            MAP_PRIVATE | MAP_ANONYMOUS,
            -1,
            0
        );

        if (region == MAP_FAILED) {
            return Errors::MMAP_FAILED;   
        }

        bufferChunkPool_[i] = region;
    }

    return std::nullopt;
}

auto BufferPool::acquire(std::vector<void *> &bufferChunks, int size)
    -> std::optional<Errors>
{
    std::lock_guard<std::mutex> lock(bufferPoolLock_);
    if (bufferChunkPool_.size() < size) {
        return Errors::INSUFFICIENT_RESOURCES;
    }

    auto begin = bufferChunkPool_.end() - size;
    std::copy(
        begin, 
        bufferChunkPool_.end(), 
        bufferChunks.begin()
    );

    bufferChunkPool_.erase(begin, bufferChunkPool_.end());

    return std::nullopt;
}

auto BufferPool::release(std::vector<void *> &bufferChunks, int size)
    -> std::optional<Errors>
{
    std::lock_guard<std::mutex> lock(bufferPoolLock_);

    bufferChunkPool_.insert(
        bufferChunkPool_.end(), 
        bufferChunks.begin(), 
        bufferChunks.begin() + size + 1
    );
    
    return std::nullopt;
}