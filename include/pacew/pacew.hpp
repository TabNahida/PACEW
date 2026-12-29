#pragma once

#include <glaze/json.hpp>
#include <pace/http/app.hpp>
#include <pace/runtime/ascii.hpp>

#include <algorithm>
#include <charconv>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

namespace pacew
{
namespace detail
{
template <std::size_t N>
struct route
{
    char text[N];

    consteval route(const char (&path)[N]) { std::copy_n(path, N, text); }

    consteval bool valid(std::size_t expected) const
    {
        std::string_view path{text, N - 1};
        if (!path.starts_with('/') || path.contains('\0') || path.find_first_of("?#*:") != path.npos)
            return false;
        std::size_t count = 0;
        while (!path.empty())
        {
            path.remove_prefix(1);
            const auto end = path.find('/');
            auto segment = path.substr(0, end);
            if (segment.find_first_of("{}") != segment.npos)
            {
                if (!segment.starts_with('{') || !segment.ends_with('}') || segment.size() < 3)
                    return false;
                const auto name = segment.substr(1, segment.size() - 2);
                if (name.find_first_of("{}") != name.npos)
                    return false;
                ++count;
            }
            if (end == path.npos)
                break;
            path.remove_prefix(end);
        }
        return count == expected;
    }
};

struct json_options : glz::opts
{
    bool validate_trailing_whitespace = true;

    constexpr json_options()
    {
        error_on_missing_keys = true;
        null_terminated = false;
    }
};

inline bool accepts_json(std::string_view type)
{
    type = type.substr(0, type.find(';'));
    while (!type.empty() && (type.back() == ' ' || type.back() == '\t'))
        type.remove_suffix(1);
    return pace::ascii::iequals(type, "application/json");
}

template <class T>
pace::http::response encode(const T& result)
{
    auto response = pace::http::json({});
    if (glz::write_json(result, response.body))
        return pace::http::json(R"({"error":"serialization failed"})", 500);
    return response;
}
} // namespace detail

class app
{
public:
    template <detail::route Path, std::integral Id, class Result>
        requires (!std::same_as<Id, bool>)
    app& get(pace::task<Result> (*action)(Id))
    {
        static_assert(Path.valid(1), "GET expects a single /{name} path segment");
        if (!action)
            throw std::invalid_argument("missing GET action");
        server_.get(Path.text, [action](const pace::http::request& req) -> pace::task<pace::http::response> {
            const auto value = req.path_capture(1);
            Id id{};
            if (value.empty())
                co_return pace::http::json(R"({"error":"invalid path parameter"})", 400);
            const auto [end, ec] = std::from_chars(value.data(), value.data() + value.size(), id);
            if (ec != std::errc{} || end != value.data() + value.size())
                co_return pace::http::json(R"({"error":"invalid path parameter"})", 400);
            co_return detail::encode(co_await action(id));
        });
        return *this;
    }

    template <detail::route Path, class Input, class Result>
    app& post(pace::task<Result> (*action)(Input))
    {
        static_assert(Path.valid(0), "JSON POST expects a literal path");
        if (!action)
            throw std::invalid_argument("missing POST action");
        server_.post(Path.text, [action](const pace::http::request& req) -> pace::task<pace::http::response> {
            if (!detail::accepts_json(req.header("Content-Type")))
                co_return pace::http::json(R"({"error":"expected application/json"})", 415);
            Input input{};
            if (glz::read<detail::json_options{}>(input, req.body))
                co_return pace::http::json(R"({"error":"invalid JSON body"})", 400);
            co_return detail::encode(co_await action(std::move(input)));
        });
        return *this;
    }

    app& listen(std::string host, std::uint16_t port)
    {
        server_.listen({std::move(host), port});
        return *this;
    }

    void run(pace::http::run_options options = {}) const { server_.run(std::move(options)); }

    pace::http::app& native() noexcept { return server_; }

private:
    pace::http::app server_;
};
} // namespace pacew
