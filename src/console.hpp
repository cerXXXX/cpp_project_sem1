#pragma once

#include <string>
#include <vector>

#include "event.hpp"

class Planner;

class Console final {
 public:
  void run(Planner& planner);

 private:
  struct EndOfInput final {};

  std::string line(const std::string& prompt);
  unsigned select(const std::string& field,
                  const std::vector<std::string>& options);
  EventId eventId(const std::string& argument);
  Date date();
  Event event();
  void show(const Planner& planner, const std::string& arguments);
};
