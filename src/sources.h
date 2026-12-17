#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/Notification.hpp>
#include <Geode/utils/general.hpp>
#include <map>
#include <vector>
#include <string>

using namespace geode::prelude;

enum class EntryType {
    Members,
    Functions
};

struct AddressEntry {
    std::string name;
    uintptr_t offset;
    bool isFunction = false;
};

struct ClassData {
    std::vector<AddressEntry> members;
    std::vector<AddressEntry> functions;
};

#define ADD_FIELD(cls, member) AddressEntry{#member, offsetof(cls, member), false}
#define ADD_FUNC(cls, func) AddressEntry{#func, static_cast<uintptr_t>(geode::addresser::getNonVirtual(&cls::func)) - geode::base::get(), true}
#define ADD_VFUNC(cls, func) ADD_FUNC(cls, func)