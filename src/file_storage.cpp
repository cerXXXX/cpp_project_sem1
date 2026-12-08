#include "file_storage.hpp"
#include "event.hpp"

#include <cstddef>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <utility>

static bool readId(std::istream& input, EventId& id) {
    std::string text;
    return (input >> text) && parseEventId(text, id);
}

static Event readEvent(const std::string& line) {
    std::istringstream row{line};
    Event event;
    int type, priority;
    std::string date, time;
    if (!readId(row, event.id) || !(row >> type >> priority >> date >> time >> std::ws) ||
        row.peek() != '"' || !(row >> std::quoted(event.title)) || !(row >> std::ws).eof()) {
        throw std::invalid_argument("Неверный формат записи.");
    }

    const auto parsedDate = parseDate(date);
    event.time = parseTime(time);
    if (!parsedDate || (time != "-" && !event.time)) {
        throw std::invalid_argument("Некорректная дата или время.");
    }
    event.date = *parsedDate;
    event.type = static_cast<EventType>(type);
    event.priority = static_cast<Priority>(priority);
    validate(event);
    return event;
}

class FileStorage::TemporaryFile final {
public:
    explicit TemporaryFile(const std::filesystem::path& destination) : path{destination} {
        path += ".tmp";
    }

    ~TemporaryFile() {
        if (opened) {
            std::error_code error;
            std::filesystem::remove(path, error);
        }
    }

    TemporaryFile(const TemporaryFile&) = delete;
    TemporaryFile& operator=(const TemporaryFile&) = delete;

    std::filesystem::path path;
    bool opened = false;
};

FileStorage::FileStorage(std::filesystem::path path) : path_(std::move(path)) {
    auto lockPath = path_;
    lockPath += ".lock";
    if (!lockFile(lockPath)) {
        throw std::runtime_error("Не удалось открыть хранилище. Проверьте права на запись "
                                 "и закройте другие экземпляры планировщика.");
    }
}

EventCatalog FileStorage::load() const {
    if (!std::filesystem::exists(path_)) {
        return {};
    }

    std::ifstream input{path_, std::ios::binary};
    std::string line;
    if (!std::getline(input, line)) {
        throw std::runtime_error("Не удалось прочитать заголовок events.txt.");
    }

    std::istringstream header{line};
    std::string name, version;
    EventId lastId;
    if (!(header >> name >> version) || name != "SEMESTER" || version != "1" ||
        !readId(header, lastId) || !(header >> std::ws).eof()) {
        throw std::runtime_error("Неверный заголовок events.txt.");
    }

    std::vector<Event> events;
    EventId previousId = 0;
    std::size_t lineNumber = 1;
    while (std::getline(input, line)) {
        ++lineNumber;
        try {
            auto event = readEvent(line);
            if (event.id <= previousId || event.id > lastId) {
                throw std::invalid_argument("Неверный номер события.");
            }
            previousId = event.id;
            events.push_back(std::move(event));
        } catch (const std::invalid_argument& error) {
            throw std::runtime_error("events.txt, строка " + std::to_string(lineNumber) +
                                     ". " + error.what());
        }
    }
    if (input.bad() || !input.eof()) {
        throw std::runtime_error("Ошибка чтения events.txt.");
    }
    return EventCatalog{std::move(events), lastId};
}

void FileStorage::save(const EventCatalog& events) const {
    TemporaryFile temporary{path_};
    std::ofstream output{temporary.path, std::ios::binary};
    if (!output) {
        throw std::runtime_error("Не удалось открыть временный файл для записи.");
    }
    temporary.opened = true;
    output << "SEMESTER 1 " << events.lastId() << '\n';
    for (const auto& event : events.items()) {
        output << event.id << ' ' << static_cast<int>(event.type) << ' '
               << static_cast<int>(event.priority) << ' ' << formatDate(event.date) << ' '
               << (event.time ? formatTime(*event.time) : "-") << ' '
               << std::quoted(event.title) << '\n';
    }
    output.close();
    if (!output) {
        throw std::runtime_error("Не удалось записать данные во временный файл.");
    }

    std::error_code error;
    std::filesystem::rename(temporary.path, path_, error);
    if (error) {
        throw std::runtime_error("Не удалось заменить events.txt.");
    }
    temporary.opened = false;
}
