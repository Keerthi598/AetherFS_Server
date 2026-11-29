#pragma once
#include <string>

class IMetadataStore {
public:
    virtual ~IMetadataStore() = default;

    virtual bool add_file_record(const std::string& filename, int size) = 0;
};