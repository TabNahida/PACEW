#include <pacew/pacew.hpp>

#include <cstdint>
#include <iostream>
#include <string>
#include <string_view>
#include <utility>

struct User
{
    std::uint64_t id;
    std::string name;
};

struct Greeting
{
    std::string name;
};

struct Message
{
    std::string message;
};

struct Users
{
    static pace::task<User> find(std::uint64_t id)
    {
        co_return User{id, "Ada"};
    }

    static pace::task<Message> greet(Greeting input)
    {
        co_return Message{"Hello, " + std::move(input.name)};
    }
};

int main(int argc, char** argv)
{
    pacew::app app;
    app.get<"/users/{id}">(&Users::find);
    app.post<"/greet">(&Users::greet);

    const std::uint16_t port = argc == 2 && std::string_view{argv[1]} == "--ephemeral" ? 0 : 8080;
    app.listen("127.0.0.1", port);
    app.run({.on_listening = [](auto endpoints) {
        std::cout << "http://127.0.0.1:" << endpoints.front().port << std::endl;
    }});
}
