#include "http_server.h"

#include <nlohmann/json.hpp>

#include <cstdint>
#include <limits>
#include <string>

using json = nlohmann::json;

namespace
{
    void sendJson(
        httplib::Response& response,
        int status,
        const json& data
    )
    {
        response.status = status;
        response.set_content(
            data.dump(),
                             "application/json; charset=utf-8"
        );
    }

    void sendError(
        httplib::Response& response,
        int status,
        const std::string& message
    )
    {
        sendJson(response, status, {
            {"error", message}
        });
    }

    json categoryToJson(const Category& category)
    {
        return {
            {"id", category.id},
            {"name", category.name},
            {"colour", category.colour},
            {"is_default", category.isDefault},
            {"is_active", category.isActive}
        };
    }

    bool parseId(
        const httplib::Request& request,
        std::uint64_t& id
    )
    {
        try
        {
            const std::string value = request.matches[1];

            std::size_t position = 0;
            unsigned long long parsed =
            std::stoull(value, &position);

            if (position != value.size() ||
                parsed == 0 ||
                parsed > static_cast<unsigned long long>(
                    std::numeric_limits<std::int64_t>::max()
                ))
            {
                return false;
            }

            id = static_cast<std::uint64_t>(parsed);
            return true;
        }
        catch (...)
        {
            return false;
        }
    }

    int repositoryErrorStatus(const std::string& error)
    {
        if (error == "Category not found.")
        {
            return 404;
        }

        if (error.find("already exists") != std::string::npos)
        {
            return 409;
        }

        if (error.find("Invalid") != std::string::npos ||
            error.find("must contain") != std::string::npos)
        {
            return 400;
        }

        return 500;
    }

    bool readCategoryBody(
        const httplib::Request& request,
        std::string& name,
        std::string& colour,
        std::string& error
    )
    {
        try
        {
            const json body = json::parse(request.body);

            if (!body.is_object())
            {
                error = "Request body must be a JSON object.";
                return false;
            }

            if (!body.contains("name") ||
                !body["name"].is_string())
            {
                error = "A string field named 'name' is required.";
                return false;
            }

            if (!body.contains("colour") ||
                !body["colour"].is_string())
            {
                error = "A string field named 'colour' is required.";
                return false;
            }

            name = body["name"].get<std::string>();
            colour = body["colour"].get<std::string>();

            return true;
        }
        catch (const json::parse_error&)
        {
            error = "Invalid JSON request body.";
            return false;
        }
    }
}

HttpServer::HttpServer(Database& database)
: database(database), categories(database)
{
    registerRoutes();

    server.set_mount_point("/", "./web");
}

bool HttpServer::listen(
    const std::string& host,
    int port
)
{
    return server.listen(host, port);
}

void HttpServer::stop()
{
    server.stop();
}

void HttpServer::registerRoutes()
{
    // Health check.
    server.Get("/api/health",
               [this](const httplib::Request&,
                      httplib::Response& response)
               {
                   sendJson(response, 200, {
                       {"status", "ok"},
                       {"database", database.isConnected()
                           ? "connected" : "disconnected"}
                   });
               }
    );

    // Retrieve all active categories.
    server.Get("/api/categories",
               [this](const httplib::Request&,
                      httplib::Response& response)
               {
                   std::vector<Category> result;

                   if (!categories.getAllActive(result))
                   {
                       sendError(
                           response,
                           500,
                           categories.getError()
                       );
                       return;
                   }

                   json data = json::array();

                   for (const Category& category : result)
                   {
                       data.push_back(categoryToJson(category));
                   }

                   sendJson(response, 200, {
                       {"categories", data}
                   });
               }
    );

    // Retrieve a category by ID.
    server.Get(R"(/api/categories/([0-9]+))",
        [this](const httplib::Request& request,
               httplib::Response& response)
        {
            std::uint64_t id = 0;

            if (!parseId(request, id))
            {
                sendError(response, 400, "Invalid category ID.");
                return;
            }

            Category category;

            if (!categories.getById(id, category))
            {
                const std::string error = categories.getError();

                sendError(
                    response,
                    repositoryErrorStatus(error),
                    error
                );
                return;
            }

            sendJson(response, 200, {
                {"category", categoryToJson(category)}
            });
        }
    );

    // Create a category.
    server.Post("/api/categories",
                [this](const httplib::Request& request,
                       httplib::Response& response)
                {
                    std::string name;
                    std::string colour;
                    std::string error;

                    if (!readCategoryBody(
                        request, name, colour, error
                    ))
                    {
                        sendError(response, 400, error);
                        return;
                    }

                    std::uint64_t newId = 0;

                    if (!categories.create(name, colour, newId))
                    {
                        error = categories.getError();

                        sendError(
                            response,
                            repositoryErrorStatus(error),
                                  error
                        );
                        return;
                    }

                    Category category;

                    if (!categories.getById(newId, category))
                    {
                        sendError(
                            response,
                            500,
                            categories.getError()
                        );
                        return;
                    }

                    sendJson(response, 201, {
                        {"message", "Category created."},
                        {"category", categoryToJson(category)}
                    });
                }
    );

    // Update a category's name and colour.
    server.Put(R"(/api/categories/([0-9]+))",
        [this](const httplib::Request& request,
               httplib::Response& response)
        {
            std::uint64_t id = 0;

            if (!parseId(request, id))
            {
                sendError(response, 400, "Invalid category ID.");
                return;
            }

            std::string name;
            std::string colour;
            std::string error;

            if (!readCategoryBody(
                request, name, colour, error
            ))
            {
                sendError(response, 400, error);
                return;
            }

            // Both changes must succeed or neither should persist.
            if (!database.beginTransaction())
            {
                sendError(response, 500, database.getError());
                return;
            }

            if (!categories.rename(id, name))
            {
                error = categories.getError();
                database.rollback();

                sendError(
                    response,
                    repositoryErrorStatus(error),
                          error
                );
                return;
            }

            if (!categories.updateColour(id, colour))
            {
                error = categories.getError();
                database.rollback();

                sendError(
                    response,
                    repositoryErrorStatus(error),
                          error
                );
                return;
            }

            if (!database.commit())
            {
                error = database.getError();
                database.rollback();

                sendError(response, 500, error);
                return;
            }

            Category category;

            if (!categories.getById(id, category))
            {
                sendError(
                    response,
                    500,
                    categories.getError()
                );
                return;
            }

            sendJson(response, 200, {
                {"message", "Category updated."},
                {"category", categoryToJson(category)}
            });
        }
    );

    // Deactivate a category.
    server.Delete(R"(/api/categories/([0-9]+))",
        [this](const httplib::Request& request,
               httplib::Response& response)
        {
            std::uint64_t id = 0;

            if (!parseId(request, id))
            {
                sendError(response, 400, "Invalid category ID.");
                return;
            }

            if (!categories.setActive(id, false))
            {
                const std::string error = categories.getError();

                sendError(
                    response,
                    repositoryErrorStatus(error),
                    error
                );
                return;
            }

            sendJson(response, 200, {
                {"message", "Category deactivated."},
                {"id", id}
            });
        }
    );
}
