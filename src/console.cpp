#include "console.hpp"

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <sstream>
#include <stdexcept>

#include "planner.hpp"

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <windows.h>
#endif

const std::vector<std::string> types{"Пара", "Дедлайн", "Экзамен",
                                     "Личная задача"};
const std::vector<std::string> priorities{"Низкий", "Обычный", "Высокий"};
const std::vector<std::string> typeNames{"lesson", "deadline", "exam", "task"};
const std::vector<std::string> priorityNames{"low", "normal", "high"};

static unsigned optionNumber(const std::vector<std::string>& options,
                             const std::string& name) {
  const auto position = std::find(options.begin(), options.end(), name);
  return position == options.end()
             ? 0u
             : static_cast<unsigned>(position - options.begin()) + 1;
}

static void printCommands() {
  std::cout << R"(Использование
  команда [аргументы]

Команды
  add                   Добавить событие.
  edit [ID]             Изменить событие по номеру.
  del [ID]              Удалить событие по номеру.
  ls [ПЕРИОД] [ОПЦИИ]   Показать события за выбранный период.
  help                  Показать полную справку.
  exit                  Выйти из программы.
)";
}

static void help() {
  printCommands();
  std::cout << R"(
  Если ID пропущен, edit и del запросят номер события.

Опции ls
  -t ТИП                Тип события (lesson, deadline, exam, task).
  -p ПРИОРИТЕТ          Приоритет (low, normal, high).

Период для ls
  ГГГГ-ММ-ДД            Указанный день.
  w                     Текущая календарная неделя.
  w ГГГГ-ММ-ДД          Календарная неделя указанной даты.
  Календарная неделя начинается в понедельник.

Примеры
  ls                            Все события.
  ls 2026-12-08                 События на 8 декабря 2026 года.
  ls w -t deadline -p high      Дедлайны этой недели с высоким приоритетом.
)";
}

std::string Console::line(const std::string& prompt) {
  std::cout << prompt << std::flush;
  std::string text;
#ifdef _WIN32
  static const bool wideInput =
      _isatty(_fileno(stdin)) && _setmode(_fileno(stdin), _O_U16TEXT) != -1;
  if (wideInput) {
    std::wstring wide;
    if (!std::getline(std::wcin, wide)) {
      throw EndOfInput{};
    }
    // Для одной кодовой единицы UTF-16 достаточно трёх байтов UTF-8.
    text.resize(wide.size() * 3);
    text.resize(WideCharToMultiByte(
        CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()), text.data(),
        static_cast<int>(text.size()), nullptr, nullptr));
  } else
#endif
      if (!std::getline(std::cin, text)) {
    throw EndOfInput{};
  }
  if (text.starts_with("\xEF\xBB\xBF")) {
    text.erase(0, 3);
  }
  const auto first = text.find_first_not_of(" \t\r");
  if (first == std::string::npos) {
    return {};
  }
  return text.substr(first, text.find_last_not_of(" \t\r") - first + 1);
}

unsigned Console::select(const std::string& field,
                         const std::vector<std::string>& options) {
  std::cout << field << " (";
  for (std::size_t index = 0; index < options.size(); ++index) {
    if (index != 0) {
      std::cout << ", ";
    }
    std::cout << options[index];
  }
  std::cout << ")\n";
  for (;;) {
    if (const auto number = optionNumber(options, line("> ")); number != 0) {
      return number;
    }
    std::cout << "Введите одно из перечисленных значений.\n";
  }
}

EventId Console::eventId(const std::string& argument) {
  for (;;) {
    EventId id{};
    if (parseEventId(argument.empty() ? line("Номер события: ") : argument,
                     id) &&
        id != 0) {
      return id;
    }
    if (!argument.empty()) {
      throw std::invalid_argument("Введите положительный номер события.");
    }
    std::cout << "Введите положительный номер события.\n";
  }
}

Date Console::date() {
  for (;;) {
    if (const auto value = parseDate(line("Дата (ГГГГ-ММ-ДД): "))) {
      return *value;
    }
    std::cout << "Некорректная дата.\n";
  }
}

Event Console::event() {
  Event result;
  while ((result.title = line("Название: ")).empty()) {
    std::cout << "Введите название.\n";
  }
  result.date = date();
  for (;;) {
    const auto text = line("Время (ЧЧ:ММ или Enter): ");
    result.time = parseTime(text);
    if (text.empty() || result.time) {
      break;
    }
    std::cout << "Некорректное время.\n";
  }
  result.type = static_cast<EventType>(select("Тип", typeNames));
  result.priority = static_cast<Priority>(select("Приоритет", priorityNames));
  return result;
}

static void printEvents(const std::vector<Event>& events) {
  if (events.empty()) {
    std::cout << "Событий нет.\n";
    return;
  }

  for (const auto& event : events) {
    std::cout << '#' << event.id << " | " << formatDate(event.date);
    if (event.time) {
      std::cout << ' ' << formatTime(*event.time);
    }
    std::cout << " | " << types[static_cast<unsigned>(event.type) - 1] << " | "
              << priorities[static_cast<unsigned>(event.priority) - 1] << " | "
              << event.title << '\n';
  }
}

void Console::show(const Planner& planner, const std::string& arguments) {
  Filter filter;
  std::istringstream input{arguments};
  std::string token, date;
  while (input >> token) {
    if (token == "-t" || token == "-p") {
      const bool byType = token == "-t";
      std::string value;
      input >> value;
      const auto number =
          optionNumber(byType ? typeNames : priorityNames, value);
      if (number == 0) {
        throw std::invalid_argument("Укажите допустимое значение для " + token +
                                    ". Введите help.");
      }
      if (byType) {
        filter.type = static_cast<EventType>(number);
      } else {
        filter.priority = static_cast<Priority>(number);
      }
    } else {
      if (!date.empty()) {
        date += ' ';
      }
      date += token;
    }
  }
  if (!date.empty()) {
    filter.dates = parseDateRange(date);
    if (!filter.dates) {
      throw std::invalid_argument(
          "Укажите дату, w или w с датой. Введите help.");
    }
  }

  printEvents(planner.list(filter));
}

void Console::run(Planner& planner) {
  printCommands();
  try {
    for (;;) {
      std::istringstream input{line("> ")};
      std::string command, arguments;
      if (!(input >> command)) {
        continue;
      }
      std::getline(input >> std::ws, arguments);
      try {
        if (command == "exit" && arguments.empty()) {
          return;
        }
        if (command == "help" && arguments.empty()) {
          help();
        } else if (command == "add" && arguments.empty()) {
          const auto id = planner.add(event());
          std::cout << "Добавлено событие #" << id << ".\n";
        } else if (command == "edit") {
          const auto id = eventId(arguments);
          if (!planner.contains(id)) {
            std::cout << "Событие с таким номером не найдено.\n";
            continue;
          }
          std::cout << "Введите новые данные события.\n";
          planner.edit(id, event());
          std::cout << "Событие обновлено.\n";
        } else if (command == "del") {
          planner.remove(eventId(arguments));
          std::cout << "Событие удалено.\n";
        } else if (command == "ls") {
          show(planner, arguments);
        } else {
          std::cout
              << "Неизвестная команда или неверные аргументы. Введите help.\n";
        }
      } catch (const std::exception& error) {
        std::cout << "Ошибка. " << error.what() << '\n';
      }
    }
  } catch (const EndOfInput&) {
    std::cout << '\n';
  }
}
