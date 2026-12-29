# PACEW 处理函数指南

[English](README.md) · 简体中文 · [项目首页](../README.zh.md)

[用户示例](../examples/users.cpp) 注册了两个静态成员函数。也可以传入自由函数。
两种写法都返回 `pace::task<T>`，其中 `T` 需要能由 Glaze 编码为 JSON。

```cpp
pacew::app app;
app.get<"/users/{id}">(&Users::find);
app.post<"/greet">(&Users::greet);
app.listen("127.0.0.1", 8080);
app.run();
```

## 绑定路径参数

`Users::find` 接收一个 `std::uint64_t`。PACEW 在编译期检查路径中是否恰好有一个完整的
`{name}` 路径段。请求到达时，由 PACE 匹配路由。PACEW 将第一个捕获值转换成函数所需的整数类型，
整个路径段必须能完整解析。C++ 形参名可以与路径占位符名称不同。

- `GET /users/42?expand=1` 传入 `42`，查询串不参与整数转换。
- `GET /users/-1` 无法绑定到无符号参数。整数超出目标类型范围时也会返回 HTTP 400。

## 绑定 JSON 请求体

POST 使用字面路径，处理函数按值接收一个可默认构造的对象。例如，下面的自由函数可以通过
`app.post<"/greet">(&greet)` 注册。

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

客户端需要发送 `Content-Type: application/json`。媒体类型匹配忽略大小写，允许附加
`charset=utf-8` 等参数。Glaze 将请求体直接读入 `Greeting`。缺少必填字段、字段类型错误或
JSON 后有多余的非空白字符时，框架返回 HTTP 400。解码成功后才会调用处理函数。

示例中的处理函数成功时返回 HTTP 200，响应类型为 `application/json`。PACEW 将 JSON 直接写入响应正文。
如果序列化返回错误，框架会返回 HTTP 500 和 `{"error":"serialization failed"}`。

## 错误示例

| 请求 | HTTP 状态码 | JSON 响应 |
| --- | --- | --- |
| `GET /users/42x` | 400 | `{"error":"invalid path parameter"}` |
| `POST /greet` · `application/json` · `{}` | 400 | `{"error":"invalid JSON body"}` |
| `POST /greet` · `text/plain` | 415 | `{"error":"expected application/json"}` |

需要直接配置底层路由或监听器时，`app.native()` 可以取得 `pace::http::app` 的引用。
使用该引用期间需要保持 PACEW 应用存活。

## 运行 HTTP 测试

[构建示例](../README.zh.md#运行示例)后，在项目根目录运行 [Python 3 测试](../tests/smoke.py)。
请根据平台和构建模式指定可执行文件路径。在 Apple Silicon 上使用 release 构建时，运行以下命令。

```sh
python3 tests/smoke.py build/macosx/arm64/release/pacew_users
```

测试使用 Python 标准库，在本机回环地址的临时端口启动独立服务，发送十个请求，结束后自动停止服务。
