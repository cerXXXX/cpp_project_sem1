#pragma once

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>

using EventId = std::uint64_t;
using Date = std::chrono::year_month_day;
using Time = int;

struct DateRange final {
    Date first;
    Date last;
};

enum class EventType { lesson = 1, deadline, exam, personal };
enum class Priority { low = 1, normal, high };

struct Event final {
    EventId id = 0;
    std::string title;
    Date date{};
    std::optional<Time> time;
    EventType type = EventType::lesson;
    Priority priority = Priority::normal;
};

bool parseEventId(const std::string& text, EventId& id);
std::optional<Date> parseDate(const std::string& text);
std::optional<DateRange> parseDateRange(const std::string& text);
std::optional<Time> parseTime(const std::string& text);
std::string formatDate(Date date);
std::string formatTime(Time minutes);
void validate(const Event& event);
