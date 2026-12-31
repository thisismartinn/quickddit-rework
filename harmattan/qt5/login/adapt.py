"""Generate a private engine source from the pinned WebMee checkout."""
import pathlib
import sys

root = pathlib.Path(sys.argv[1])
source = (root / 'app/n9engine.c').read_text()
policy = pathlib.Path(__file__).with_name('policy.h').read_text()


def splice(first, last, replacement):
    global source
    start = source.index(first)
    end = source.index(last, start)
    source = source[:start] + replacement + '\n' + source[end:]


splice('    const char *data_dir = getenv("N9_DATA_DIR");', '    WebKitWebContext *context =',
       '    session = webkit_network_session_new_ephemeral();')
splice('    if (type != WEBKIT_POLICY_DECISION_TYPE_RESPONSE)', 'static gboolean on_load_failed(', '''
    if (type == WEBKIT_POLICY_DECISION_TYPE_NAVIGATION_ACTION) {
        WebKitNavigationAction *action = webkit_navigation_policy_decision_get_navigation_action(
            WEBKIT_NAVIGATION_POLICY_DECISION(decision));
        WebKitURIRequest *request = webkit_navigation_action_get_request(action);
        if (login_navigation(webkit_uri_request_get_uri(request))) return FALSE;
    } else if (type == WEBKIT_POLICY_DECISION_TYPE_RESPONSE) {
        WebKitResponsePolicyDecision *r = WEBKIT_RESPONSE_POLICY_DECISION(decision);
        if (webkit_response_policy_decision_is_mime_type_supported(r) &&
            (!webkit_response_policy_decision_is_main_frame_main_resource(r) ||
             login_navigation(webkit_uri_request_get_uri(webkit_response_policy_decision_get_request(r)))))
            return FALSE;
    }
    webkit_policy_decision_ignore(decision);
    return TRUE;
}
''')
source = source.replace('static gboolean on_decide_policy(', policy + '\nstatic gboolean on_decide_policy(')
splice('    g_signal_connect(dl, "decide-destination"', '    g_signal_connect(dl, "received-data"', '    webkit_download_cancel(dl); return;')
marker = '    WebKitUserContentManager *content = webkit_user_content_manager_new();'
assert source.count(marker) == 1
source = source.replace(marker, marker + '''
    WebKitUserStyleSheet *compact = webkit_user_style_sheet_new(
        "body {margin: 0 auto !important; max-width:100% !important}"
        "#header-bottom-right, .footer-parent, .promotedlink, .premium-banner {display:none !important}"
        "*, *::before, *::after {animation-duration:0.01s !important; transition-duration:0s !important}",
        WEBKIT_USER_CONTENT_INJECT_TOP_FRAME, WEBKIT_USER_STYLE_LEVEL_USER, NULL, NULL);
    webkit_user_content_manager_add_style_sheet(content, compact);
    webkit_user_style_sheet_unref(compact);''')
(root / 'build/login-engine.c').write_text(source)
