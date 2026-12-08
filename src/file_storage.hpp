#pragma once

#include "event_storage.hpp"

#include <cstdio>
#include <filesystem>
#include <memory>

class FileStorage final : public EventStorage {
public:
    explicit FileStorage(std::filesystem::path path);

    EventCatalog load() const override;
    void save(const EventCatalog& events) override;

private:
    bool lockFile(const std::filesystem::path& path);

    std::filesystem::path path_;
    std::unique_ptr<std::FILE, decltype(&std::fclose)> lock_{nullptr, &std::fclose};
};
