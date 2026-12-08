#pragma once

#include "catalog.hpp"

class EventStorage {
public:
    virtual ~EventStorage() = default;

    virtual EventCatalog load() const = 0;
    virtual void save(const EventCatalog& events) = 0;
};
