#pragma once

#include "event.hpp"
#include "event_storage.hpp"

#include <memory>
#include <optional>
#include <vector>

struct Filter final {
    std::optional<DateRange> dates;
    std::optional<EventType> type;
    std::optional<Priority> priority;
};

class Planner final {
public:
    explicit Planner(std::unique_ptr<EventStorage> storage);

    EventId add(Event event);
    void edit(EventId id, Event event);
    void remove(EventId id);
    bool contains(EventId id) const;
    std::vector<Event> list(const Filter& filter) const;

private:
    void commit(EventCatalog&& next);

    std::unique_ptr<EventStorage> storage_;
    EventCatalog events_;
};
