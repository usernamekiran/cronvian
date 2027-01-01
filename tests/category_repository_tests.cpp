#include <chrono>
#include <iostream>
#include <string>
#include <vector>

#include "../src/database/database.h"
#include "../src/database/statement.h"
#include "../src/database/category_repository.h"

int main()
{
    Database db;

    if (!db.connect(
        "/home/usernamekiran/.config/cronvian/database.cnf"
    ))
    {
        std::cerr << "Database connection failed: "
        << db.getError() << '\n';
        return 1;
    }

    CategoryRepository categories(db);

    // 1. Retrieve existing categories.
    std::vector<Category> activeCategories;

    if (!categories.getAllActive(activeCategories) ||
        activeCategories.empty())
    {
        std::cerr << "getAllActive failed: "
        << categories.getError() << '\n';
        return 1;
    }

    Category existing;

    if (!categories.getById(
        activeCategories.front().id,
                            existing
    ))
    {
        std::cerr << "getById failed: "
        << categories.getError() << '\n';
        return 1;
    }

    std::cout << "getById: passed ("
    << existing.name << ")\n";

    // Generate a unique name for the temporary category.
    auto timestamp = std::chrono::system_clock::now()
    .time_since_epoch().count();

    const std::string initialName =
    "Cronvian Test " + std::to_string(timestamp);

    const std::string renamedName =
    initialName + " Renamed";

    constexpr const char* initialColour = "#123456";
    constexpr const char* updatedColour = "#654321";

    // 2. Create a category.
    std::uint64_t newId = 0;

    if (!categories.create(
        initialName,
        initialColour,
        newId
    ))
    {
        std::cerr << "create failed: "
        << categories.getError() << '\n';
        return 1;
    }

    std::cout << "create: passed (ID "
    << newId << ")\n";

    // 3. Rename the category.
    if (!categories.rename(newId, renamedName))
    {
        std::cerr << "rename failed: "
        << categories.getError() << '\n';
        return 1;
    }

    std::cout << "rename: passed\n";

    // 4. Change its colour.
    if (!categories.updateColour(newId, updatedColour))
    {
        std::cerr << "updateColour failed: "
        << categories.getError() << '\n';
        return 1;
    }

    std::cout << "updateColour: passed\n";

    // 5. Deactivate the category.
    if (!categories.setActive(newId, false))
    {
        std::cerr << "setActive(false) failed: "
        << categories.getError() << '\n';
        return 1;
    }

    std::cout << "setActive(false): passed\n";

    // Verify that inactive categories can still be retrieved.
    Category updated;

    if (!categories.getById(newId, updated))
    {
        std::cerr << "getById after deactivation failed: "
        << categories.getError() << '\n';
        return 1;
    }

    if (updated.isActive ||
        updated.name != renamedName ||
        updated.colour != updatedColour)
    {
        std::cerr << "Category data verification failed.\n";
        return 1;
    }

    std::cout << "Inactive category retrieval: passed\n";

    // 6. Reactivate the category.
    if (!categories.setActive(newId, true))
    {
        std::cerr << "setActive(true) failed: "
        << categories.getError() << '\n';
        return 1;
    }

    std::cout << "setActive(true): passed\n";

    // Verify that it appears in the active category list.
    activeCategories.clear();

    if (!categories.getAllActive(activeCategories))
    {
        std::cerr << "Final getAllActive failed: "
        << categories.getError() << '\n';
        return 1;
    }

    bool found = false;

    for (const Category& category : activeCategories)
    {
        if (category.id == newId)
        {
            found = true;
            break;
        }
    }

    if (!found)
    {
        std::cerr << "Reactivated category not found.\n";
        return 1;
    }

    std::cout << "Active category verification: passed\n";

    // Clean up the temporary category.
    Statement cleanup(db.getConnection());

    if (!cleanup.prepare(
        "DELETE FROM categories WHERE id = ?"
    ) ||
    !cleanup.bindInt64(
        1,
        static_cast<std::int64_t>(newId)
    ) ||
    !cleanup.execute())
    {
        std::cerr << "WARNING: Could not remove temporary "
        << "category: " << cleanup.getError() << '\n';
        return 1;
    }

    std::cout << "Temporary category removed.\n";
    std::cout << "\nAll category repository tests passed.\n";

    // Input validation tests.

    std::uint64_t invalidId = 0;

    // Empty category name.
    if (categories.create("", "#123456", invalidId))
    {
        std::cerr << "Empty category name was accepted.\n";
        return 1;
    }

    // Invalid colour.
    if (categories.create("Invalid Colour Test", "#12345", invalidId))
    {
        std::cerr << "Invalid colour was accepted.\n";
        return 1;
    }

    // Duplicate active category name.
    if (categories.create("Food", "#123456", invalidId))
    {
        std::cerr << "Duplicate category name was accepted.\n";
        return 1;
    }

    // Whitespace-only rename.
    if (categories.rename(1, "   "))
    {
        std::cerr << "Whitespace-only category name was accepted.\n";
        return 1;
    }

    // Invalid colour update.
    if (categories.updateColour(1, "red"))
    {
        std::cerr << "Invalid colour update was accepted.\n";
        return 1;
    }

    // Invalid category ID.
    Category category;

    if (categories.getById(0, category))
    {
        std::cerr << "Category ID zero was accepted.\n";
        return 1;
    }

    // Non-existent category.
    if (categories.getById(999999999, category))
    {
        std::cerr << "Non-existent category was found.\n";
        return 1;
    }

    std::cout << "All input validation tests passed.\n";

    return 0;
}

