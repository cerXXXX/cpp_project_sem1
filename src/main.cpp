#include "console.hpp"
#include "file_storage.hpp"
#include "planner.hpp"

#include <exception>
#include <iostream>

int main() {
    Console console;
    try {
        Planner planner{FileStorage{"events.txt"}};
        console.run(planner);
    } catch (const std::exception& error) {
        std::cerr << "Ошибка запуска. " << error.what() << '\n';
        return 1;
    }
}
