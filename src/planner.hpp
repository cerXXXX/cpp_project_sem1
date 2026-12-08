#pragma once

#include "event.hpp"
#include "file_storage.hpp"

#include <optional>
#include <vector>

struct Filter final {
    std::optional<DateRange> dates;
    std::optional<EventType> type;
    std::optional<Priority> priority;
};

class Planner final {
public:
    explicit Planner(FileStorage storage);

    EventId add(Event event);
    void edit(EventId id, Event event);
    void remove(EventId id);
    bool contains(EventId id) const;
    std::vector<Event> list(const Filter& filter) const;

private:
    void commit(EventCatalog&& next);

    FileStorage storage_;
    EventCatalog events_;
};
