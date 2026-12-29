# PACEW

[English](README.md) · 简体中文 · [文档](docs/README.zh.md) · [MIT](LICENSE)

**PACEW 是基于 [PACE](https://github.com/TabNahida/PACE) 的 C++26 Web 框架。**
用普通 C++ 类型声明协程处理函数的参数和返回值。PACEW 负责绑定路径参数和 JSON 请求体，再通过
[Glaze](https://github.com/stephenberry/glaze) 把结果写入 HTTP 响应。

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

请求 `GET /users/42` 时，`find_user` 收到整数 `42`，响应正文为
`{"id":42,"name":"Ada"}`。请求 `/users/42x` 时，框架在调用处理函数前就会返回 HTTP 400。

## 运行示例

需要 Git、xmake 3.1.2 或更高版本，以及支持 C++26 模式的编译器。首次配置时，xmake 会从
[TabNahida/repo-xmake](https://github.com/TabNahida/repo-xmake) 安装 PACE 1.4.1，从 xmake-repo 安装 Glaze 9.1.0。

```sh
git clone https://github.com/TabNahida/PACEW.git
cd PACEW
xmake f -m release -y
xmake -j4 pacew_users
xmake run pacew_users
```

[示例服务](examples/users.cpp) 监听本机回环地址。在另一个终端试用这两个接口。

```sh
curl 'http://127.0.0.1:8080/users/42'
# {"id":42,"name":"Ada"}

curl -H 'Content-Type: application/json' -d '{"name":"Ada"}' http://127.0.0.1:8080/greet
# {"message":"Hello, Ada"}
```

## 当前支持范围

当前原型支持 HTTP/1.1。GET 路由可绑定一个整数路径参数，POST 路由可绑定一个指定类型的 JSON 请求体。
处理函数采用显式注册，路径形状在编译期检查。注册接口无需编译器提供 C++26 静态反射。

[处理函数指南](docs/README.zh.md) 介绍了绑定规则、错误响应和 HTTP 测试。

## 许可证

PACEW 使用 [MIT 许可证](LICENSE)。
