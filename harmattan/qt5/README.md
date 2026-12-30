# Quickddit for Nokia N9 / N950 • Qt 5 alpha

This is a separate read-only Harmattan PR1.3 target. It reuses Quickddit's
Thing and LinkObject classes and launcher icon. The original Qt 4 project
still references the missing appsettings.cpp. Leave that project alone and
build this directory instead.

**Live access is unverified.** The development network received a page
without posts and an anonymous access denial from Reddit. TLS support alone
cannot fix this. The parser and saved-page workflow passed host tests.
The ARM app has not been run on a phone.

The reader opens r/technology initially. Enter a subreddit and tap Open to
load or refresh it. Use the menu for Hot, New or Top. Tap a title for
comments and Back to return. Only the posts and replies in the returned
document are available. Load more requires a page with an after cursor.
There is no login, voting, posting, messaging or embedded media playback.

## Install

Use a Nokia N9 or N950 running PR1.3 with developer mode enabled. This
package upgrades the existing quickddit package if present. Keep your old
installer for rollback. No device-wide TLS patch is required.

1. Put the app and matching qt5-harmattan, qt5-meego-components and
   qt5-meego-inputcontext armel packages in an otherwise empty
   /home/user/MyDocs/quickddit-install directory. Use 5.15.19-9 or newer.
   Skip the runtime packages if compatible versions are already installed.
2. In the phone terminal run the following as root.

       dpkg -i /home/user/MyDocs/quickddit-install/*.deb

3. Launch Quickddit from Applications. To remove just the app, run
   `dpkg -r quickddit` as root. Other software may need the shared runtime.

QtNetwork loads OpenSSL 3 and the runtime CA store from /opt/qt5. TLS 1.2
is the minimum. Certificate checks stay enabled. Check the system clock
if HTTPS validation fails.

## Saved pages and device smoke test

Copy tests/technology.html and tests/n9test.html to
/home/user/MyDocs/Quickddit/ as the normal user. Choose **Read saved pages**
in the bottom right menu, enter technology and tap Open. Tap Nokia N9
offline test. Check that the example reply appears and Back restores the
feed. Test rotation, keyboard input and edge swipes. Choose **Read online**
to return to live pages. Each launch starts online.

You can also save a fully rendered public Reddit listing as
`<subreddit>.html` and each discussion as `<post-id>.html` in that directory.
For /r/linux/comments/abc123/title/ use linux.html and abc123.html.
Use HTML containing shreddit-post or old Reddit thing elements, up to 5 MiB
per page. A login or script-only page contains no usable entries.
The reader extracts text and does not execute scripts. Avoid saving private
pages in the shared MyDocs area.

## How it works

[Hydra](https://github.com/dmilin1/hydra/blob/239fc54/api/OldReddit.ts)
identifies posts from HTML using data-fullname and excludes promotions.
Its main GraphQL path requires a logged-in web session. Quickddit reads
the actual page markup and public Atom feeds without API keys, session
imports or GraphQL. It checks the current site, classic markup and then
Atom when a document is unreadable. It stops on an access denial or
rate limit. Website markup can change.

## Build and test

Follow [n9_build_design](https://github.com/thisismartinn/n9_build_design/tree/b66deff)
for Qt SDK 1.2.1 with MADDE and a prepared Qt 5.15.19-9 Harmattan SDK.
From this directory, with paths adjusted for your machine, run

    export QT_SDK_PATH="$HOME/QtSDK"
    export N9_BUILD_DESIGN="$HOME/n9_build_design"
    export WORK="$HOME/harmattan-5.15.19-9"
    source "$WORK/scripts/env.sh"
    ./package.sh

For desktop parser and reader tests use a separate shell with desktop
Qt 5.15 development tools. In tests/ run

    qmake tests.pro && make && QT_QPA_PLATFORM=offscreen ./tests
    qmake smoke.pro && make && QT_QPA_PLATFORM=offscreen ./smoke
    QT_QPA_PLATFORM=offscreen ./smoke --live

The last test requires a real public listing and fails when Reddit denies
access. No device or account is needed for the first two tests.
