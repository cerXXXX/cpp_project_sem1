#include "event.hpp"

#include <algorithm>
#include <iomanip>
#include <sstream>
#include <stdexcept>

template <typename Number>
static bool readNumber(const std::string& text, Number& result) {
    std::istringstream input{text};
    return (input >> std::noskipws >> result) && input.eof();
}

template <typename Number>
static bool readUnsigned(const std::string& text, Number& result) {
    return !text.empty() && text.front() >= '0' && text.front() <= '9' && readNumber(text, result);
}

bool parseEventId(const std::string& text, EventId& id) {
    return readUnsigned(text, id);
}

static bool validDate(Date date) {
    return date.ok() && int(date.year()) >= 1 && int(date.year()) <= 9999;
}

std::optional<Date> parseDate(const std::string& text) {
    unsigned year{}, month{}, day{};
    if (text.size() != 10 || text[4] != '-' || text[7] != '-' ||
        !readUnsigned(text.substr(0, 4), year) ||
        !readUnsigned(text.substr(5, 2), month) ||
        !readUnsigned(text.substr(8, 2), day)) {
        return std::nullopt;
    }

    Date date{std::chrono::year{static_cast<int>(year)},
              std::chrono::month{month}, std::chrono::day{day}};
    if (!validDate(date)) {
        return std::nullopt;
    }
    return date;
}

static std::chrono::local_days localToday() {
    const auto now = std::chrono::system_clock::now();
    return std::chrono::floor<std::chrono::days>(std::chrono::current_zone()->to_local(now));
}

static std::chrono::local_days mondayOf(std::chrono::local_days day) {
    return day - (std::chrono::weekday{day} - std::chrono::Monday);
}

static DateRange weekOf(Date date) {
    const auto monday = mondayOf(static_cast<std::chrono::local_days>(date));
    return {Date{monday}, Date{monday + std::chrono::days{6}}};
}

std::optional<DateRange> parseDateRange(const std::string& text) {
    if (const auto date = parseDate(text)) {
        return DateRange{*date, *date};
    }

    std::istringstream input{text};
    std::string first, last, extra;
    if (!(input >> first)) {
        return std::nullopt;
    }
    const bool week = first == "w";
    if (week) {
        if (!(input >> first)) {
            return weekOf(Date{localToday()});
        }
        if (const auto date = parseDate(first)) {
            if (input >> extra) {
                return std::nullopt;
            }
            return weekOf(*date);
        }
    }

    int start{};
    if (!readNumber(first, start)) {
        return std::nullopt;
    }
    int end = start;
    if ((input >> last) && (!readNumber(last, end) || (input >> extra))) {
        return std::nullopt;
    }

    const auto today = localToday();
    const auto base = week ? mondayOf(today) : today;
    const long long daysPerStep = week ? 7 : 1;
    const auto firstOffset = start * daysPerStep;
    const auto lastOffset = end * daysPerStep;
    const auto earliest = std::chrono::local_days{std::chrono::year{1} / 1 / 1};
    const auto latest = std::chrono::local_days{std::chrono::year{9999} / 12 / 31};
    if (firstOffset > lastOffset || firstOffset < (earliest - base).count() ||
        lastOffset > (latest - base).count()) {
        return std::nullopt;
    }
    return DateRange{Date{base + std::chrono::days{firstOffset}},
                     Date{base + std::chrono::days{lastOffset + (week ? 6 : 0)}}};
}

std::optional<Time> parseTime(const std::string& text) {
    unsigned hour{}, minute{};
    if (text.size() != 5 || text[2] != ':' ||
        !readUnsigned(text.substr(0, 2), hour) ||
        !readUnsigned(text.substr(3, 2), minute) || hour >= 24 || minute >= 60) {
        return std::nullopt;
    }
    return static_cast<int>(hour * 60 + minute);
}

std::string formatDate(Date date) {
    std::ostringstream text;
    text << std::setfill('0') << std::setw(4) << int(date.year()) << '-'
         << std::setw(2) << unsigned(date.month()) << '-'
         << std::setw(2) << unsigned(date.day());
    return text.str();
}

std::string formatTime(Time minutes) {
    std::ostringstream text;
    text << std::setfill('0') << std::setw(2) << minutes / 60 << ':'
         << std::setw(2) << minutes % 60;
    return text.str();
}

void validate(const Event& event) {
    const bool blank = event.title.find_first_not_of(' ') == std::string::npos;
    const bool hasControl = std::any_of(event.title.begin(), event.title.end(), [](unsigned char ch) {
        return ch < 32 || ch == 127;
    });
    if (blank || hasControl) {
        throw std::invalid_argument("Введите непустое название без управляющих символов.");
    }
    if (!validDate(event.date)) {
        throw std::invalid_argument("Некорректная дата.");
    }
    if (event.time && (*event.time < 0 || *event.time >= 24 * 60)) {
        throw std::invalid_argument("Некорректное время.");
    }
    if (event.type < EventType::lesson || event.type > EventType::personal ||
        event.priority < Priority::low || event.priority > Priority::high) {
        throw std::invalid_argument("Некорректный тип или приоритет.");
    }
}
