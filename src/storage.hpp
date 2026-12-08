#pragma once

#include "catalog.hpp"
#include "event.hpp"

using EventCatalog = Catalog<Event>;

class Storage {
public:
    virtual ~Storage() = default;
    virtual EventCatalog load() const = 0;
    virtual void save(const EventCatalog& events) const = 0;
};
