#ifndef CRONVIAN_CATEGORY_REPOSITORY_H
#define CRONVIAN_CATEGORY_REPOSITORY_H

#include "database.h"
#include "../core/category.h"

#include <cstdint>
#include <string>
#include <vector>

class CategoryRepository
{
public:
    explicit CategoryRepository(Database& database);

    bool getAllActive(std::vector<Category>& categories);
    bool getById(std::uint64_t id, Category& category);

    bool create(
        const std::string& name,
        const std::string& colour,
        std::uint64_t& newId
    );

    bool rename(std::uint64_t id, const std::string& name);

    bool updateColour(
        std::uint64_t id,
        const std::string& colour
    );

    bool setActive(std::uint64_t id, bool active);

    std::string getError() const;

private:
    Database& database;
    std::string error;
};

#endif
