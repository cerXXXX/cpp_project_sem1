#include <exception>
#include <iostream>
#include <memory>

#include "console.hpp"
#include "file_storage.hpp"
#include "planner.hpp"

int main() {
  Console console;
  try {
    Planner planner{std::make_unique<FileStorage>("events.txt")};
    console.run(planner);
  } catch (const std::exception& error) {
    std::cerr << "Ошибка запуска. " << error.what() << '\n';
    return 1;
  }
}
