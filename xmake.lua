set_project("pacew")
set_xmakever("3.1.2")
set_languages("cxx26")
set_warnings("allextra")
add_rules("mode.debug", "mode.release", "mode.releasedbg")

add_repositories("tab-repo https://github.com/TabNahida/repo-xmake.git")
add_requires("tab-repo@pace 1.4.1", {alias = "pace", configs = {
    cxxstandard = "cxx23", http1 = true, http_client = false,
    dns = false, tls = false, http2 = false, http3 = false,
    websocket = false, webtransport = false,
    lto = is_plat("macosx") and is_mode("release") or nil,
}})
add_requires("glaze v9.1.0")

target("pacew")
    set_kind("headeronly")
    add_headerfiles("include/(pacew/*.hpp)")
    add_includedirs("include", {public = true})
    add_packages("pace", "glaze", {public = true})

target("pacew_users")
    set_kind("binary")
    add_deps("pacew")
    add_files("examples/users.cpp")
