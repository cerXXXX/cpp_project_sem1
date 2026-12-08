#pragma once

#include "event.hpp"

#include <algorithm>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

template <typename Range>
auto findById(Range& items, EventId id) {
    return std::ranges::find_if(items, [id](const auto& item) { return item.id == id; });
}

template <typename Item, typename Predicate>
std::vector<Item> matching(const std::vector<Item>& items, Predicate predicate) {
    std::vector<Item> result;
    std::ranges::copy_if(items, std::back_inserter(result), predicate);
    return result;
}

template <typename Item>
class Catalog final {
public:
    Catalog() = default;

    Catalog(std::vector<Item> items, EventId lastId)
        : items_(std::move(items)), lastId_(lastId) {}

    const std::vector<Item>& items() const { return items_; }
    EventId lastId() const { return lastId_; }

    EventId add(Item item) {
        if (lastId_ == std::numeric_limits<EventId>::max()) {
            throw std::overflow_error("Свободные номера событий закончились.");
        }
        item.id = lastId_ + 1;
        items_.push_back(std::move(item));
        return ++lastId_;
    }

    void replace(EventId id, Item item) {
        item.id = id;
        *find(id) = std::move(item);
    }

    void erase(EventId id) {
        items_.erase(find(id));
    }

private:
    auto find(EventId id) {
        const auto position = findById(items_, id);
        if (position == items_.end()) {
            throw std::out_of_range("Событие с таким номером не найдено.");
        }
        return position;
    }

    std::vector<Item> items_;
    EventId lastId_ = 0;
};

using EventCatalog = Catalog<Event>;
