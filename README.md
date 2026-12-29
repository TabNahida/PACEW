# PACEW

English · [简体中文](README.zh.md) · [Documentation](docs/README.md) · [MIT](LICENSE)

**PACEW is a C++26 web framework built on [PACE](https://github.com/TabNahida/PACE).**
Write coroutine handlers with ordinary C++ parameters and return values. PACEW binds path
parameters and JSON bodies, then writes the result to the HTTP response with [Glaze](https://github.com/stephenberry/glaze).

```cpp
#include <pacew/pacew.hpp>
#include <cstdint>
#include <string>

struct User
{
    std::uint64_t id;
    std::string name;
};

pace::task<User> find_user(std::uint64_t id)
{
    co_return User{id, "Ada"};
}

int main()
{
    pacew::app app;
    app.get<"/users/{id}">(&find_user);
    app.listen("127.0.0.1", 8080).run();
}
```

A request to `GET /users/42` passes the integer `42` to `find_user` and returns
`{"id":42,"name":"Ada"}`. A request to `/users/42x` returns HTTP 400 before the handler runs.

## Run the example

Use Git, xmake 3.1.2 or newer and a compiler with C++26 mode. The first configuration
installs PACE 1.4.1 from [TabNahida/repo-xmake](https://github.com/TabNahida/repo-xmake) and Glaze 9.1.0 from xmake-repo.

```sh
git clone https://github.com/TabNahida/PACEW.git
cd PACEW
xmake f -m release -y
xmake -j4 pacew_users
xmake run pacew_users
```

The [example server](examples/users.cpp) listens on the loopback interface. Try both routes from another terminal.

```sh
curl 'http://127.0.0.1:8080/users/42'
# {"id":42,"name":"Ada"}

curl -H 'Content-Type: application/json' -d '{"name":"Ada"}' http://127.0.0.1:8080/greet
# {"message":"Hello, Ada"}
```

## Current scope

This prototype supports HTTP/1.1, one integer path parameter on GET and a typed JSON body on POST.
It uses explicit handler registration and compile-time path checks. Registration works without C++26 static reflection.

See the [handler guide](docs/README.md) for binding rules, errors and the HTTP tests.

## License

PACEW is available under the [MIT License](LICENSE).
