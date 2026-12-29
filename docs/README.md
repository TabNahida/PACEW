# PACEW handler guide

English · [简体中文](README.zh.md) · [Project](../README.md)

The [users example](../examples/users.cpp) registers two static member functions.
You can also pass a free function. Both forms return a `pace::task<T>` where Glaze can
encode `T` as JSON.

```cpp
pacew::app app;
app.get<"/users/{id}">(&Users::find);
app.post<"/greet">(&Users::greet);
app.listen("127.0.0.1", 8080);
app.run();
```

## Bind a path parameter

`Users::find` takes a `std::uint64_t`. PACEW checks that the path has one complete
`{name}` segment at compile time. PACE matches the path when a request arrives.
PACEW converts the first capture to the handler's integer type and requires the entire
segment to parse. The C++ parameter name can differ from the route label.

- `GET /users/42?expand=1` passes `42`. The query string is separate from the capture.
- `GET /users/-1` fails for an unsigned parameter. Out-of-range integers also return HTTP 400.

## Bind a JSON body

Use a literal POST path and take a default-constructible input object by value.
For example, this free function can be registered with `app.post<"/greet">(&greet)`.

```cpp
struct Greeting
{
    std::string name;
};

struct Message
{
    std::string message;
};

pace::task<Message> greet(Greeting input)
{
    co_return Message{"Hello, " + input.name};
}
```

The client must send `Content-Type: application/json`. Media type matching ignores case
and permits parameters such as `charset=utf-8`. Glaze reads the body directly into
`Greeting`. Missing required fields, invalid types and trailing non-whitespace data
return HTTP 400. The handler runs only after the body has been decoded.

Successful handlers in the example return HTTP 200 with `Content-Type: application/json`.
PACEW writes JSON into the response string. If serialization reports an error,
PACEW returns HTTP 500 with `{"error":"serialization failed"}`.

## Example errors

| Request | HTTP status | JSON response |
| --- | --- | --- |
| `GET /users/42x` | 400 | `{"error":"invalid path parameter"}` |
| `POST /greet` · `application/json` · `{}` | 400 | `{"error":"invalid JSON body"}` |
| `POST /greet` · `text/plain` | 415 | `{"error":"expected application/json"}` |

For lower-level route or listener configuration, `app.native()` returns a reference
to the underlying `pace::http::app`. Keep the PACEW application alive while using it.

## Run the HTTP tests

[Build the example](../README.md#run-the-example), then run [the Python 3 test](../tests/smoke.py)
from the project root. Pass the path to the executable for your platform and build mode.
On Apple Silicon with a release build, use the following command.

```sh
python3 tests/smoke.py build/macosx/arm64/release/pacew_users
```

The test starts a separate server on a temporary loopback port, sends ten requests and
stops the server. It only needs the Python standard library.
