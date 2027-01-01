#ifndef CRONVIAN_CATEGORY_H
#define CRONVIAN_CATEGORY_H

#include <cstdint>
#include <string>

struct Category
{
    std::uint64_t id = 0;
    std::string name;
    std::string colour;
    bool isDefault = false;
    bool isActive = true;
};

#endif
