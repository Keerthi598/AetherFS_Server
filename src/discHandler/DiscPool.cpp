#include "DiscPool.hpp"
#include <sys/mman.h>
#include <cstddef>
#include <fcntl.h>
#include <unistd.h>
#include <string>
#include <cstring>

constexpr size_t PROJECT_PAGE_SIZE = 4 * 1024 * 1024;
constexpr size_t FILE_NAME_BUFFER = 16;

DiscPool::DiscPool(int size)
    : discPool_(size) {
}

DiscPool::~DiscPool() {
    for (auto file_data : discPool_) {
        // if (file_data.region_fd_ != nullptr)
        //     munmap(file_data.region_fd_, PROJECT_PAGE_SIZE);
        
        if (file_data.file_fd_ != -1) {
            close(file_data.file_fd_);
        }
    }
}

auto DiscPool::pre_allocate()
    -> std::optional<Errors> {
    
    std::filesystem::directory_iterator dir_itr{Paths::DISC_SPACE_PATH};
    int count = 0;
    for (auto file : dir_itr) {
        if (count == discPool_.size())
            break;

        if (!file.is_regular_file())
            continue;
        
        int fd = open(file.path().c_str(), O_RDWR);
        if (fd == -1) {
            return Errors::FILE_OPEN_FAILED;
        }

        auto str = file.path().filename().string();
        std::memcpy(
            &discPool_[count].file_name_,
            str.data(),
            std::min(str.size(), FILE_NAME_BUFFER)
        );

        discPool_[count].file_fd_ = fd;
        
        /** 
        void* file_region = mmap(
            nullptr,
            PROJECT_PAGE_SIZE,
            PROT_READ | PROT_WRITE,
            MAP_SHARED,
            fd,
            0
        );
        if (file_region == MAP_FAILED) {
            return Errors::MMAP_FAILED;   
        }
        
        close(fd);

        discPool_[count].region_fd_ = file_region;
        */

        ++count;
    }

    return std::nullopt;
}

auto DiscPool::acquire(std::vector<FileData> &file_chunks, int size)
    -> std::optional<Errors> {

    std::lock_guard<std::mutex> lock(discPoolLock_);
    if (discPool_.size() < size) {
        return Errors::INSUFFICIENT_RESOURCES;
    }

    auto begin = discPool_.end() - size;
    std::copy(
        begin,
        discPool_.end(),
        file_chunks.begin()
    );

    discPool_.erase(begin, discPool_.end());

    return std::nullopt;
}

auto DiscPool::release(std::vector<FileData> &file_chunks, int size)
    -> std::optional<Errors> {

    std::lock_guard<std::mutex> lock(discPoolLock_);
    
    discPool_.insert(
        discPool_.end(),
        file_chunks.begin(),
        file_chunks.begin() + size + 1
    );

    return std::nullopt;
}
