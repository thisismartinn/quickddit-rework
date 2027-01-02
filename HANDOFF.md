# Quickddit N9 handoff • Alpha 15

[Alpha 8 source](https://github.com/thisismartinn/quickddit-rework/commit/0310c7763757145a02892b6fc370512633496c8a) · [Install, configure, build and test](harmattan/qt5/README.md)

Alpha 12 reported a refused connection on the N9 after Finish sign-in. Repeat on Wi-Fi and a hotspot with separate approvals. The simulated tests cover a successful retry, two refusals and an HTTP rejection without retry.

**Next priority** is to confirm signond read-back and automatic restore on an N9 after a reported restore failure on Alpha 11. Compare the clock and Wi-Fi indicator before and after resuming. Keep public API reading available independently of sign-in.

## Evidence so far

| Area | What has been established | Remaining uncertainty |
| --- | --- | --- |
| Live public reading | An N9 user confirmed reading with their own installed-app client ID on Alpha 4. | Repeat on Alpha 15 and check posts, comments, search and pagination. |
| Launcher | The old second process exited silently. Alpha 8 uses a user-only local socket to request activation. A desktop X11 test retained the same window and PID across rapid launches and three minimize/resume cycles. It also recovered after a forced exit. | The test used a Qt test window. Harmattan task switching and scroll retention need a real phone. |
| QR authorization | Reddit reported an invalid or missing redirect URI. Matching the registered address resolved that error on the second phone. Alpha 9 validates pasted links and shows the outcome of token verification. | The user reported Alpha 9 working. Check the new identity permission and fallback label on Alpha 15. |
| Posts | Desktop parser tests cover score, comment count, hidden scores, Markdown, gallery order and preview selection. | Check long titles, link taps, gallery navigation and image decoding on the N9. |
| Wi-Fi authorization | A desktop Qt client and Python helper completed TLS pairing, callback validation and a simulated token exchange. | Test a real N9 and computer on the same private Wi-Fi with live Reddit. |
| Session storage | The ARM helper compiled. Separate host processes tested read-back, automatic restore, denied access, revoked grants, retry and failed deletion with simulated services. | Verify save, restore, refresh and deletion on Harmattan. |

## Alpha 15 checks

Open a discussion from search and check its dimmed title in the feed. Bookmark it,
pause history, restart, then clear history. Check the bookmark is still present.
Try **Next parent** with expanded and collapsed replies. Swipe between full-screen
gallery photos, then pinch and drag. While zoomed, dragging should only pan the image.

ARM emulation covered two-finger zoom, drag, double-tap reset, returning to portrait,
copying the Reddit URL, and hiding and showing nested branches alongside a sibling.
On hardware, open **Share thread** and check the link in a draft message. Cancel
without sending. Verify zoom on a large gallery image and check the reply preference
after restarting the app. The phone sharing service is absent in the test environment.

## Settings regression checks

Tap the titles of QR code and Wi-Fi sign-in after closing the source
picker. The source must stay unchanged. Check that Copy link is above
the QR and Paste link is opposite Back. Back from the return field must
preserve the QR session. A mismatched link should leave the field editable.
Check portrait lock on the feed and in Settings. Only the full-screen
photo viewer should rotate. Check Back in landscape.

## Device checks in order

1. **Upgrade and resume.** Close older Quickddit processes once before installing. Open a discussion, scroll, swipe away, and tap the launcher repeatedly. Expect one task showing the same discussion at the same position. If it fails, record whether the original task still opens from the task switcher. If a terminal is available, compare `pidof quickddit` before and after. Closing the app or an OS memory kill starts a fresh session.
2. **Public API.** In Settings → Source → Reddit API → Set up Reddit API enter an installed-app client ID and choose Save. Check a community feed and a discussion before signing in. No client secret is needed.
3. **QR on another phone.** Check the redirect against the Reddit registration exactly, including localhost versus 127.0.0.1, port 8080, path and trailing slash. Sign in at Reddit in the other phone's browser first. Open the QR link in that same browser. If login loses the consent prompt, rescan the same QR within ten minutes. A Reddit error before approval occurs before the N9 receives a callback. Record the exact error text and browser, omitting identifiers and URLs.
4. **After approval.** Loopback refers to the device running the browser. A failed localhost page after approval can be expected in QR mode. Choose Paste link and transfer the full address privately into the masked field. Check for the green confirmation, choose Finish sign-in and wait for Signed in or an error. For automatic return, use the matching Alpha 15 [Wi-Fi helper](harmattan/qt5/companion/wifi_login.py) instead. It needs Python 3 and OpenSSL on a trusted computer. Compare all pairing groups, allow TCP 38471 only on the private network and keep the registered loopback port free. No SSH is required.
5. **Personal feed and persistence.** Choose View frontpage and compare it with the account's subscriptions. Save sign-in on the phone and wait for Sign-in saved and verified. Close the app, relaunch with Reddit API selected and check Reddit account before tapping anything. If signed out, record the message and try Restore saved sign-in. Check again after token expiry. Check the username after a new grant. Sign out and verify the client ID and redirect remain and restore is unavailable.

Keep QR images, authorization links, callback URLs, client IDs, tokens and passwords out of bug reports and commits. Report the failing step, browser, error text and HTTP status if available.

## Development notes

- Work in [harmattan/qt5](harmattan/qt5). The original Qt 4 target is separate. Start with `launcher.cpp` and `main.cpp` for activation, `oauth.cpp` and `RedditSettings.qml` for sign-in, `login/keyring.cpp` for storage, and `reader.cpp` for API requests. Tests are under `tests/`.
- The standard build is read-only and requests Reddit `read` and `identity` for new sign-ins. Subscriptions, voting, saving posts and replies are future work. Review required scopes and reauthorization before adding them.
- WebMee is an optional unfinished build. Compilation was stopped. The standard package excludes WebKit. Assess the old engine and missing browser sandbox before revisiting it.
- The older desktop GraphQL reader needs continuous SSH. The user reported no posts or comments after login. Redlib returned “operation cancelled” on the N9. Neither is the recommended path.
- Package `quickddit_2.0.0~alpha15_armel.deb` targets Harmattan PR1.3 with Qt 5.15.19-9 or newer. Its SHA-256 is `58cb3fb1c0c8f7ad0576e60cee40720b47ec16359ed26b51bb6f9249e5ad8a45`. The installation bundle is `Quickddit-N9-alpha15.zip`.
- After successful builds push source and documentation to `thisismartinn/quickddit-rework` on `master`. Keep installer binaries outside Git. No pull request to the original repository was requested.
