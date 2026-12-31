// Compiled inside WebMee's engine. Leave subresource filtering and cookies
// to WebKit. Permit only Reddit and challenge providers for frame navigation.
static gboolean login_navigation(const char *uri)
{
    if (!uri) return FALSE;
    if (g_str_equal(uri, "about:blank")) return TRUE;
    GUri *url = g_uri_parse(uri, G_URI_FLAGS_NONE, NULL);
    if (!url) return FALSE;
    const char *host = g_uri_get_host(url);
    int port = g_uri_get_port(url);
    gboolean allowed = FALSE;
    if (host && !g_uri_get_userinfo(url)) {
        if (g_str_equal(g_uri_get_scheme(url), "https") && (port == -1 || port == 443)) {
            const char *const hosts[] = {"reddit.com", "www.reddit.com", "old.reddit.com",
                "accounts.reddit.com", "auth.reddit.com", "www.google.com", "www.recaptcha.net",
                "challenges.cloudflare.com", "newassets.hcaptcha.com", "hcaptcha.com", NULL};
            allowed = g_strv_contains(hosts, host);
        } else if (g_str_equal(g_uri_get_scheme(url), "http")) {
            // The parent has already restricted this to an IPv4 loopback listener.
            const char *registered = g_getenv("QUICKDDIT_CALLBACK");
            GUri *cb = registered ? g_uri_parse(registered, G_URI_FLAGS_NONE, NULL) : NULL;
            if (cb) {
                const char *path = g_uri_get_path(cb);
                allowed = (g_str_equal(host, "127.0.0.1") || g_str_equal(host, "localhost"))
                    && !g_strcmp0(host, g_uri_get_host(cb)) && port == g_uri_get_port(cb)
                    && !g_strcmp0(g_uri_get_path(url), *path ? path : "/")
                    && g_uri_get_query(url) && !g_uri_get_fragment(url);
                g_uri_unref(cb);
            }
        }
    }
    g_uri_unref(url);
    return allowed;
}
