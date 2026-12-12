#include "event.hpp"

#include <algorithm>
#include <charconv>
#include <iomanip>
#include <sstream>
#include <stdexcept>

template <typename Number>
static bool readUnsigned(const std::string& text, Number& result) {
  const auto end = text.data() + text.size();
  const auto [pos, error] = std::from_chars(text.data(), end, result);
  return error == std::errc{} && pos == end;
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

std::optional<DateRange> parseDateRange(const std::string& text) {
  using namespace std::chrono;
  local_days day;
  if (text == "w") {
    day = floor<days>(current_zone()->to_local(system_clock::now()));
  } else {
    const bool week = text.starts_with("w ");
    const auto date = parseDate(week ? text.substr(2) : text);
    if (!date) {
      return std::nullopt;
    }
    if (!week) {
      return DateRange{*date, *date};
    }
    day = local_days{*date};
  }
  const auto monday = day - (weekday{day} - Monday);
  return DateRange{Date{monday}, Date{monday + days{6}}};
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
       << std::setw(2) << unsigned(date.month()) << '-' << std::setw(2)
       << unsigned(date.day());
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
  const bool hasControl =
      std::any_of(event.title.begin(), event.title.end(),
                  [](unsigned char ch) { return ch < 32 || ch == 127; });
  if (blank || hasControl) {
    throw std::invalid_argument(
        "Введите непустое название без управляющих символов.");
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
