#pragma once

#include "catalog.hpp"

#include <cstdio>
#include <filesystem>
#include <memory>

class FileStorage final {
public:
    explicit FileStorage(std::filesystem::path path);

    EventCatalog load() const;
    void save(const EventCatalog& events) const;

private:
    bool lockFile(const std::filesystem::path& path);

    std::filesystem::path path_;
    std::unique_ptr<std::FILE, decltype(&std::fclose)> lock_{nullptr, &std::fclose};
};
