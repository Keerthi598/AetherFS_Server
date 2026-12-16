#pragma once
#include <string>
#include <filesystem>

namespace Paths {
    const std::filesystem::path DATABASE_PATH =
        std::filesystem::path(DATABASE_DIR) / "x.db";
}

class IMetadataStore {
public:
    virtual ~IMetadataStore() = default;

    // virtual bool add_file_record(const std::string& filename, int size) = 0;
    
};