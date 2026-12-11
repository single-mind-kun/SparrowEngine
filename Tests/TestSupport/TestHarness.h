#pragma once

namespace sparrow::test {
using TestFn = void(*)();
void Register(const char* name, TestFn fn);
int RunAll();
void Check(bool value, const char* expression, const char* file, int line);
}
#define SP_TEST(name) static void name(); namespace { struct name##_r { name##_r(){::sparrow::test::Register(#name,&name);} } name##_i; } static void name()
#define SP_CHECK(...) ::sparrow::test::Check(bool((__VA_ARGS__)), #__VA_ARGS__, __FILE__, __LINE__)
