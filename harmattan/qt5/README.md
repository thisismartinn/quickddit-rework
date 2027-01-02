# Quickddit for Nokia N9 / N950 • Qt 5 alpha 15

The Harmattan PR1.3 target uses Qt 5 and adapts Quickddit's original
header, toolbar, listing and comment delegates. It is a read-only reader.
Voting, posting, messaging, video playback and loading additional
comment trees are not implemented. The old Qt 4 project is separate.

With a saved Reddit API account the reader opens the frontpage. Otherwise it starts with r/technology or the last public community.
Use **Menu → Subreddits** to open a community, the list icon to select
Hot, New or Top and the refresh icon to reload. Tap the header to scroll
to the top. In API mode tap a reply to fold its text. **Menu → Settings** shows the current
source, Reddit API settings and the alternative readers. Your selection
persists across launches except for the temporary SSH companion.

## Orientation

The feed, settings, search and threads stay in portrait. Tap a loaded
photo to view it full-screen in either orientation. Pinch up to 4×, drag to
pan, or double-tap to zoom in or return to fit. Rotation resets the zoom.
Swipe left or right at normal zoom to move between gallery photos. The counter shows
your position. Closing the viewer keeps the same photo selected in the thread.
Only the full-screen viewer requests a larger preview. Tap the image to
toggle Back. Back returns to the thread in portrait. Videos open outside
Quickddit and follow the player’s orientation settings.

## Reading posts

API listings and discussions show net points and comment totals, including
zero. Reddit may hide scores and does not supply an exact upvote total.
Saved HTML pages show counts when the page provides them.
API discussions support Markdown emphasis, lists, quotes, code highlighting
and HTTPS links. Reddit-specific Markdown may render differently.

Open a post for an inline still preview. Use **Previous** and **Next**
for galleries of up to 20 images. Only the current preview loads.
NSFW and spoiler images wait for a tap. Unsupported formats and failed
downloads show an error. Use **Open link** for the original where available.

## History and bookmarks

The home menu opens **History** and **Bookmarks**. Both lists store titles and
Reddit paths locally, shared across accounts on this phone. They survive sign-out.
Opening a thread uses the current source and may need a network connection.

History starts enabled. It keeps the 200 most recently opened threads and dims
their titles in feeds and search. Use **Pause history** to stop recording new
entries or **Clear** to remove all history and reset the dimmed titles.
Clearing history leaves bookmarks intact. In a thread, use **Bookmark** or
**Remove bookmark** in the bottom-right menu. No Reddit account permission is needed.

## Reading and sharing threads

In Reddit API mode, **Next parent** jumps to the next top-level comment
without changing which branches are open. Use the thread menu to refresh comments.
Top-level comments stay visible. Tap a parent comment
to show or hide its replies. The count includes loaded descendants only.
Nested branches keep their state while you scroll. A new thread or refresh
uses the **Collapse replies by default** switch in Settings under Reddit API.
Tap a single comment without replies to fold its text.

In Comments, open the bottom-right menu. **Share thread** opens the N9
share chooser. **Copy link** puts the Reddit discussion URL on the clipboard.
Both use the same link as **Open in browser**, even for an external post.

## Account and status bar

Choose **Settings → Source → Reddit API**. The API settings row opens
the client ID and redirect URL form. Back leaves edits unsaved. New sign-ins
ask for Reddit's `read` and `identity` permissions. Quickddit fetches the name
from `/api/v1/me` and keeps it in memory. An older grant or a failed lookup
shows **Signed in**. Sign out and sign in again to grant username access.
**Sign out** clears this session and asks the phone to delete the saved
sign-in while preserving the client ID and redirect URL.

The native status bar still handles taps and orientation. Quickddit asks
the Qt 5 component to refresh on focus and every ten seconds while active.
On the N9, check the minute change and toggle Wi-Fi while Quickddit is in
the background, then return and compare the indicators with the system.

## Launcher behavior

Close any older Quickddit window once before upgrading. After launching
Alpha 15, swipe away from a thread and tap the Quickddit icon again.
The original window should return with the same page and scroll position.
If you close the window or the OS terminates the app, the next launch
starts a new session.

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

## Reddit API

**Public reading** requires an installed-app registration with API access.
Open [Reddit apps](https://www.reddit.com/prefs/apps) and locate the ID
under the name of your installed app. On the N9 open **Menu → Settings → Source → Reddit API → Set up Reddit API**, type that ID and tap **Save**. The ID is public
application metadata. Never enter a secret, password or token in this
field. No SSH, companion or browser login is needed for this mode.
Reddit may restrict access independently of whether you have an ID.

Quickddit uses the installed-client OAuth grant and a random device ID.
It stores the client ID and device ID in QSettings and obtains an access
token from www.reddit.com. Feeds and discussions use oauth.reddit.com
with verified HTTPS. Quickddit retries authorization once on HTTP 401.
HTTP 403 may indicate app approval, network or community restrictions.
Wait before retrying HTTP 429. Slow responses time out after 75 seconds
and the 5 MiB page limit is reported separately.

**Search posts** is available from the main menu in API mode. Type a
query and tap Search. The button beside Search toggles between your open
subreddit and all Reddit. Front Page searches all Reddit. Tap Load more
to page through results. Searching uses the existing read scope. Queries
are sent to Reddit and are not saved in Quickddit settings.

**Optional account sign-in** enables the personal front page. In
**Settings → Source → Reddit API → API settings**, enter the redirect URL already
registered on Reddit. Quickddit accepts HTTP loopback URLs on
`127.0.0.1` or `localhost` with an explicit port from 1024 to 65535 and
an optional simple path. Examples include `http://localhost:8080`,
`http://127.0.0.1:8080/` and `http://localhost:8080/quickddit`.
Match the registered host, port, path and trailing slash exactly.
Query strings and fragments are unsupported. New setups default to
port 8080. Existing Alpha 4 client IDs keep the previous 8765 URL until
you edit it. **Save** stores the URL on your phone.
This does not change the registration on Reddit.

### Automatic Wi-Fi sign-in

Use this option with a trusted computer on the same private Wi-Fi as
the N9. Leave the registered loopback URL unchanged. Port 8080 belongs
to the computer's browser during this flow. The N9 connects separately
to the computer over TLS. No SSH, browser extensions or Python packages
are needed.

1. On a Mac, Linux or Windows computer with Python 3.9+ and the OpenSSL
   command line tool on PATH, open a terminal in the extracted bundle
   and run `python3 companion/wifi_login.py` (Windows can use
   `py companion/wifi_login.py`). Leave it running.
2. In **Settings → Source → Reddit API → API settings**, check the client ID and redirect,
   tap **Save**, then tap **Wi-Fi sign-in**, enter the computer's displayed IPv4 address and
   tap **Connect to computer**.
3. Compare all five groups of the pairing code on the two screens.
   If anything differs or you did not initiate the connection, cancel.
   Otherwise type `yes` and press Enter on the computer, then tap
   **Codes match** on the N9 within two minutes.
4. In the computer's browser verify you are on Reddit, approve the read
   request for your own app and keep Quickddit open. The helper receives
   the callback on loopback, sends it to the N9 and exits. Check the
   phone for the result. Choose **View frontpage** for your personal feed.
   The N9 exchanges the authorization code directly with Reddit.
5. Choose **Save sign-in on this phone** if
   desired. Wait for **Sign-in saved and verified** before closing Quickddit.

The helper listens for one connection on the displayed private interface
on TCP port 38471. If the displayed address is for a VPN or another
adapter, run `python3 companion/wifi_login.py --bind 192.168.1.20`
with your computer's actual Wi-Fi address. Allow incoming connections
only on your private network. Guest Wi-Fi may isolate devices. Keep the
registered loopback port free on the computer. Never forward either
port through your router. Restart the helper for each new attempt.

The pairing code identifies a temporary TLS certificate. Comparing it
is required to authenticate the computer. Use a trusted computer because
it sees the short-lived callback. The script does not need your Reddit
password or the N9's access and refresh tokens. This is independent of
the older Desktop companion source described below.

### QR sign-in with a modern browser

Sign in at https://www.reddit.com in your usual browser first. Open the
QR link in the same browser session. If Reddit sends you through login
without showing an approval prompt, scan the same QR code again before
it expires. If Reddit reports a bad redirect, compare the registered URL
with the value on the N9, including the hostname and final slash. Update
the Wi-Fi helper with the app because older versions reject the identity permission.

1. Tap **QR code**. Keep Quickddit open.
2. Scan the QR code with a trusted phone, or choose **Copy link** and transfer it privately to your computer. Check that the login
   page is on Reddit. Allow access to your username and posts.
3. Your browser redirects to the registered loopback address on the device
   that opened the link. A connection error is expected if nothing is
   listening there. Use a device with no other service listening on the
   callback port. Copy the full address from the address bar, including
   the query string with the authorization code and state.
4. Tap **Paste link** at bottom right. Transfer the URL privately to the N9
   and tap **Paste from clipboard**, or paste into the masked field.
   Back returns to the same QR code. Back again cancels that sign-in. Quickddit checks the registered address,
   state and code locally. Follow the warning if the link is incomplete or
   belongs to another attempt. Once it matches, tap **Finish sign-in**.
   Wait for **Verifying account…** to change to **Signed in**
   or an error. Do this within ten minutes, before the code
   expires. If it expires, cancel and start again. Keep both links private
   and clear the clipboard afterward.
5. Choose **View frontpage**. Quickddit talks directly to Reddit after approval.
   No SSH, desktop companion or external token exchange is needed.

**Phone browser** opens the same authorization request locally. The
N9 browser may fail to render Reddit. If successful, Quickddit receives
the callback automatically over loopback. Public API reading works without
any account sign-in. The standard Alpha 15 package excludes WebKit.

### Connection refused

After **Allow**, a browser error on the other phone is expected for a
loopback redirect. Copy the complete return address into Quickddit.

After **Finish sign-in**, the N9 itself contacts www.reddit.com over HTTPS.
If the connection is refused before an HTTP response, Quickddit retries
once after 1.5 seconds. If both attempts fail, try another network on the
N9, such as a phone hotspot, and start with a new QR code. Keep the
registered redirect URL unchanged. No inbound port needs to be opened.

### Staying signed in

Choose **Save sign-in on this phone** after approval or in API settings.
Quickddit asks Harmattan’s signond to store the refresh token, then reads
it back in a separate process. Wait for **Sign-in saved and verified**.
Without saving, closing Quickddit ends the session.

The first Reddit API request after startup tries the saved account.
Quickddit renews access as needed. There is no fixed local expiry for
the saved authorization. Reddit can revoke it. If restore fails,
Quickddit tries public API access and shows the reason under **Reddit
account** in Settings. Try **Restore saved sign-in** after a temporary
failure. If the sign-in is missing or Reddit rejected it, sign in again.

If you change accounts, select **Update saved sign-in** to replace the
previous one. **Remove API settings** requests deletion from
signond and clears the client ID on success. If deletion fails, retry
and revoke authorization in Reddit preferences. Forget the saved account
before uninstalling the app. Other reader sources cannot use the tokens.

Host tests use simulated OAuth responses. Live username lookup, signond, the
phone UI and memory use still need hardware testing.

## Read through Redlib

1. Launch Quickddit and tap the bottom-right menu → **Settings → Source → Redlib**.
2. Confirm the server name. The phone will contact
   [redlib.hbubli.cc](https://redlib.hbubli.cc) over HTTPS. This is an
   independent [Redlib](https://github.com/redlib-org/redlib) instance.
   Its operator sees your IP address and the communities and threads you
   open. Quickddit sends no Reddit login or cookies in this mode.
3. Type a subreddit name such as `technology` or `nokia_n9` and tap
   **Open**. Tap a post to read up to 200 replies from the returned page.
   Use **Load more** at the bottom of the feed for another page of posts.
4. Quickddit remembers this choice. To stop using
   Redlib, choose **Settings → Source → Public Reddit** from the menu.

No companion, SSH connection or account is needed. This is public reading
only. A community server can be unavailable, rate limited or show stale
content. The app does not automatically forward requests to other instances.
If a thread fails, go back and try another post. Opening an external link
uses the phone browser.

## Desktop companion (experimental)

The Harmattan Qt 5 runtime lacks a modern WebView. A desktop running
Python 3.10+, Playwright and OpenSSH stays connected while you read.
The desktop opens a fresh browser window for Reddit sign-in, performs
read-only GraphQL requests and sends formatted posts and comments to
the N9 over SSH. No Reddit app registration or API key is required.
Use only a desktop and phone you trust. Other programs running as the
same phone user can request readable threads while connected.

1. Install the alpha 15 package and verify that you can SSH into the N9
   as the **same normal user** who launches Quickddit. Check the host
   fingerprint. Use your phone address or SSH alias in place of the
   example below. Do not use root.
2. On the desktop, from the directory containing this README, run

       python3 -m venv .venv
       . .venv/bin/activate
       python -m pip install -r companion/requirements.txt
       python -m playwright install chromium
       python companion/quickddit.py user@192.168.2.15

3. Sign in directly on Reddit in the new browser window and complete any
   account checks. After the site shows your account, press Enter in
   the terminal. Keep this window and terminal open. You can use
   `--channel chrome` with an installed Chrome browser.
4. On the phone choose **Settings → Source → Desktop companion**.
   Tap the refresh icon to reload. Try r/technology, a post, Back and Load more.
   The first page of available comments is displayed in document order.
   The browser action opens the phone browser with its own session.
5. Choose **Settings → Source → Public Reddit** to clear the app's desktop results and
   switch back. Stop the companion with Ctrl+C to end the SSH relay and
   close the temporary browser. Switching modes alone leaves the relay
   running. Launching Quickddit starts in public mode.

To check live Reddit independently of the phone, run
`python companion/quickddit.py --check`. Sign in in the new window.
The diagnostic requests r/technology and its first thread, prints counts
and closes. It requires a separate login from the SSH session. Do not
paste cookies, passwords or tokens into Quickddit, chat or the terminal.
If Reddit declines access or limits requests, stop and try later.

The companion follows the request shapes in Hydra's
[Posts](https://github.com/dmilin1/hydra/blob/239fc54/api/gql/Posts.ts),
[PostDetail](https://github.com/dmilin1/hydra/blob/239fc54/api/gql/PostDetail.ts)
and [WebToken](https://github.com/dmilin1/hydra/blob/239fc54/api/gql/WebToken.ts).
It uses a dedicated temporary session, checks that the web token matches
the signed-in account, and sends the bearer token only to Reddit's GraphQL
endpoint. The relay accepts only subreddit and thread requests. It listens
on a user-only Unix socket and uses SSH standard input and output. No TCP
listener or SSH port forwarding is needed. Reddit can change the saved
operations or deny requests at any time.

## Saved pages and device smoke test

Copy tests/technology.html and tests/n9test.html (Quickddit/ in the installer ZIP) to
/home/user/MyDocs/Quickddit/ as the normal user. Choose **Settings → Source → Saved pages**
in the bottom right menu, enter technology and tap Open. Tap Nokia N9
offline test. Check that the example reply appears and Back restores the
feed. Test rotation, keyboard input and edge swipes. Choose **Settings → Source → Public Reddit**
to return to live pages. Saved pages remains active on restart until you switch sources.

You can also save a fully rendered public Reddit listing as
`<subreddit>.html` and each discussion as `<post-id>.html` in that directory.
For /r/linux/comments/abc123/title/ use linux.html and abc123.html.
Use HTML containing shreddit-post or old Reddit thing elements, up to 5 MiB
per page. A login or script-only page contains no usable entries.
The reader extracts text and does not execute scripts. Avoid saving private
pages in the shared MyDocs area.

## Public mode

[Hydra](https://github.com/dmilin1/hydra/blob/239fc54/api/OldReddit.ts)
identifies posts from HTML using data-fullname and excludes promotions.
In public mode Quickddit reads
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

### Optional WebMee build (experimental, unverified)

The lightweight package above is the default. An experimental variant
uses [WebMee](https://github.com/zsavajji/webmee) to display Reddit's standard
OAuth page in a private window. The WebKit 2.44.4 engine lacks recent
security fixes and a browser sandbox. Do not use it with sensitive
accounts. The window and engine integration still require testing.
To attempt this build, start with the same SDK paths in a clean shell.

    export TOOLCHAIN="$WORK/cross" SYSROOT="$WORK/sysroot"
    export WEBMEE="$HOME/build/quickddit-webmee"
    export MOC47=$(echo "$QT_SDK_PATH"/Madde/tools/qt-tools*/bin/moc)
    ./login/engine.sh
    ./login/stage.sh
    source "$WORK/scripts/env.sh"
    WITH_WEBMEE=1 ./package.sh

Use a dedicated build directory outside the Quickddit tree. The engine
script downloads a pinned WebMee checkout and checks the upstream
dependency hashes. Read [WebMee's build notes](https://github.com/zsavajji/webmee/blob/21522c3ec06aeb6a55f60bc89c54b540394c040c/docs/building.md)
for host prerequisites. Install rsync, gettext, Python setuptools, Mako,
Bison, Flex, CMake, pkg-config and the Mozilla CA files from Debian's
ca-certificates package as well. Set JOBS to limit parallelism. A full
WebKit build can take hours. Rebuild in a fresh directory if changing
toolchains. The generated ARM payload stays outside this repository.
This fork includes integration code only. Check upstream licenses and
obtain any required permissions before redistributing the browser.

For desktop parser and reader tests use a separate shell with desktop
Qt 5.15 development tools. In tests/ run

    qmake tests.pro && make && QT_QPA_PLATFORM=offscreen ./tests
    qmake smoke.pro && make && QT_QPA_PLATFORM=offscreen ./smoke
    QT_QPA_PLATFORM=offscreen ./smoke --oauth
    QT_QPA_PLATFORM=offscreen ./smoke --sessions
    python3 -B test_wifi.py ./smoke
    QT_QPA_PLATFORM=offscreen ./smoke --redlib
    QT_QPA_PLATFORM=offscreen ./smoke --live

The sessions test launches fresh processes with a simulated credential store and Reddit responses.
The OAuth test uses a real local listener on port 8080 and simulated Reddit responses. Run it with the port free.
The Wi-Fi test requires a private IPv4 interface and OpenSSL. It runs the helper and Qt client locally with simulated browser approval and token replies.
The Redlib test contacts redlib.hbubli.cc for two feed pages and a thread.
The last test requires a real anonymous Reddit listing and fails when Reddit
denies access. From tests/ run `python3 -B ../companion/test_reader.py ./smoke`
to exercise the desktop companion and actual Qt socket relay using simulated
Reddit responses. The test starts the relay locally without SSH. The
desktop tests passed, but live authenticated access, SSH to a real N9
and the phone UI have not been verified.

### Launcher test

In a separate desktop Qt 5 build, compile `tests/launcher.cpp` and
`launcher.cpp` together with Qt Core, Gui and Network. On an isolated X11
display with a window manager and xdotool, run
`bash tests/launcher.sh /path/to/test-binary`. This tests repeated launches,
window activation and recovery after an abrupt exit.

### ARM Settings interaction test

From `harmattan/qt5`, use the Harmattan SDK qmake to build
`tests/settings.pro` out of tree. Run the resulting `settings-test`
from this directory under qemu-arm with the SDK sysroot, Qt plugins
and QML imports. Use a disposable 854×480 X display with the software
Qt Quick backend. The test uses the display clipboard and localhost port
8080. It injects simulated Reddit replies and uses the native MeeGo QML
components. The slim SDK omits some theme images, so the test supplies
the 72 px toolbar height when the background is missing.
