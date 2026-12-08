#include "planner.hpp"
#include "catalog.hpp"

#include <algorithm>
#include <stdexcept>
#include <tuple>
#include <utility>

Planner::Planner(std::unique_ptr<EventStorage> storage)
    : storage_(std::move(storage)) {
    if (!storage_) {
        throw std::invalid_argument("Планировщику требуется хранилище событий.");
    }
    events_ = storage_->load();
}

EventId Planner::add(Event event) {
    validate(event);
    auto next = events_;
    const auto id = next.add(std::move(event));
    commit(std::move(next));
    return id;
}

void Planner::edit(EventId id, Event event) {
    validate(event);
    auto next = events_;
    next.replace(id, std::move(event));
    commit(std::move(next));
}

void Planner::remove(EventId id) {
    auto next = events_;
    next.erase(id);
    commit(std::move(next));
}

bool Planner::contains(EventId id) const {
    return findById(events_.items(), id) != events_.items().end();
}

std::vector<Event> Planner::list(const Filter& filter) const {
    auto result = matching(events_.items(), [&](const Event& event) {
        return (!filter.dates ||
                (event.date >= filter.dates->first && event.date <= filter.dates->last)) &&
               (!filter.type || event.type == *filter.type) &&
               (!filter.priority || event.priority == *filter.priority);
    });
    std::ranges::sort(result, {}, [](const Event& event) {
        return std::tie(event.date, event.time, event.id);
    });
    return result;
}

void Planner::commit(EventCatalog&& next) {
    storage_->save(next);
    events_ = std::move(next);
}
