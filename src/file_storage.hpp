#pragma once

#include <filesystem>

#include "event_storage.hpp"

class FileStorage final : public EventStorage {
 public:
  explicit FileStorage(std::filesystem::path path);

  EventCatalog load() const override;
  void save(const EventCatalog& events) override;

 private:
  std::filesystem::path path_;
};
