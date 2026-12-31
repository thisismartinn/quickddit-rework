// cc login_policy.c $(pkg-config --cflags --libs glib-2.0) -o policy && ./policy
#include <glib.h>
#include "../login/policy.h"

int main(void)
{
    g_setenv("QUICKDDIT_CALLBACK", "http://localhost:8080/auth", TRUE);
    g_assert_true(login_navigation("https://www.reddit.com/api/v1/authorize.compact"));
    g_assert_true(login_navigation("https://challenges.cloudflare.com/"));
    g_assert_true(login_navigation("http://localhost:8080/auth?code=sample"));
    g_assert_false(login_navigation("https://www.reddit.com.example.org/login"));
    g_assert_false(login_navigation("http://www.reddit.com/login"));
    g_assert_false(login_navigation("https://other@www.reddit.com"));
    g_assert_false(login_navigation("file:///etc/passwd"));
    g_assert_false(login_navigation("http://localhost:8080/another?code=sample"));
    g_assert_false(login_navigation("http://localhost:8081/auth?code=sample"));
    g_assert_false(login_navigation("http://127.0.0.1:8080/auth?code=sample"));
    g_setenv("QUICKDDIT_CALLBACK", "http://127.0.0.1:8080", TRUE);
    g_assert_true(login_navigation("http://127.0.0.1:8080/?code=sample"));
    g_assert_false(login_navigation("http://127.0.0.1:8080/?code=sample#x"));
    return 0;
}
