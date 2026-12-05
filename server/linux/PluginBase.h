#pragma once

#include <cstddef>
#include <cstdint>

#define PLUGIN_API
#define VALIDATE_SIZE(type, size) static_assert(sizeof(type) == (size), #type " has the game layout")
#define VALIDATE_OFFSET(type, member, offset) static_assert(offsetof(type, member) == (offset), #member)
