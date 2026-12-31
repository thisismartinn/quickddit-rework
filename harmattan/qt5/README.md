# Quickddit for Nokia N9 / N950 • Qt 5 alpha 4

The Harmattan PR1.3 target uses Qt 5 and adapts Quickddit's original
header, toolbar, listing and comment delegates. It is a read-only reader.
Voting, posting, messaging, inline media playback and loading additional
comment trees are not implemented. The old Qt 4 project is separate.

The reader initially shows r/technology or the last public community.
Use **Menu → Subreddits** to open a community, the list icon to select
Hot, New or Top and the refresh icon to reload. Tap the header to scroll
to the top. In API mode tap a reply to fold its text. **Reading source**
in the main menu opens the other reading options.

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
under the name of your installed app. On the N9 open **Menu → Reddit API
settings**, type that ID and tap **Use Reddit API**. The ID is public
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

**Optional account sign-in** is for a personal front page. Set the
installed app redirect URI to exactly `http://127.0.0.1:8765/` including
the final slash. Changing an existing registration may affect other
clients that use it. Select **Sign in to Reddit** in API settings and
approve the read scope in the phone browser. The temporary callback
listener accepts connections only on the phone's loopback interface.
Return to Quickddit and choose **Front Page**. If the browser shows
the callback URL but cannot return it automatically, paste the entire
URL into the masked callback field during the same sign-in attempt.
Never share that URL. The request expires after ten minutes.

The N9 browser may be unable to render Reddit sign-in. Public API mode
works independently of the browser flow. Tokens refresh in memory and
are discarded on exit. **Forget client ID and sign out** clears the local
ID and tokens. You can also revoke access on Reddit. A saved client ID
selects API mode at the next launch. Other sources cannot use API tokens.

Host tests use simulated OAuth responses. Live approval, browser support
and the ARM UI have not been verified on hardware.

## Read through Redlib

1. Launch Quickddit and tap the bottom-right menu → **Reading source → Use Redlib**.
   The same button appears below an empty direct Reddit feed.
2. Confirm the server name. The phone will contact
   [redlib.hbubli.cc](https://redlib.hbubli.cc) over HTTPS. This is an
   independent [Redlib](https://github.com/redlib-org/redlib) instance.
   Its operator sees your IP address and the communities and threads you
   open. Quickddit sends no Reddit login or cookies in this mode.
3. Type a subreddit name such as `technology` or `nokia_n9` and tap
   **Open**. Tap a post to read up to 200 replies from the returned page.
   Use **Load more** at the bottom of the feed for another page of posts.
4. Without a saved client ID, Quickddit remembers this choice. To stop using
   Redlib, choose **Use public pages** from the menu.

No companion, SSH connection or account is needed. This is public reading
only. A community server can be unavailable, rate limited or show stale
content. The app does not automatically forward requests to other instances.
If a thread fails, go back and try another post. Opening an external link
uses the phone browser.

## Desktop login (experimental)

The Harmattan Qt 5 runtime lacks a modern WebView. A desktop running
Python 3.10+, Playwright and OpenSSH stays connected while you read.
The desktop opens a fresh browser window for Reddit sign-in, performs
read-only GraphQL requests and sends formatted posts and comments to
the N9 over SSH. No Reddit app registration or API key is required.
Use only a desktop and phone you trust. Other programs running as the
same phone user can request readable threads while connected.

1. Install the alpha 4 package and verify that you can SSH into the N9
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
4. On the phone choose **Reading source → Desktop login**.
   Tap the refresh icon to reload. Try r/technology, a post, Back and Load more.
   The first page of available comments is displayed in document order.
   The browser action opens the phone browser with its own session.
5. Choose **Use public pages** to clear the app's desktop results and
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
/home/user/MyDocs/Quickddit/ as the normal user. Choose **Reading source → Read saved pages**
in the bottom right menu, enter technology and tap Open. Tap Nokia N9
offline test. Check that the example reply appears and Back restores the
feed. Test rotation, keyboard input and edge swipes. Choose **Reading source → Use public pages**
to return to live pages. The last chosen public source is used on restart.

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

For desktop parser and reader tests use a separate shell with desktop
Qt 5.15 development tools. In tests/ run

    qmake tests.pro && make && QT_QPA_PLATFORM=offscreen ./tests
    qmake smoke.pro && make && QT_QPA_PLATFORM=offscreen ./smoke
    QT_QPA_PLATFORM=offscreen ./smoke --oauth
    QT_QPA_PLATFORM=offscreen ./smoke --redlib
    QT_QPA_PLATFORM=offscreen ./smoke --live

The Redlib test contacts redlib.hbubli.cc for two feed pages and a thread.
The last test requires a real anonymous Reddit listing and fails when Reddit
denies access. From tests/ run `python3 -B ../companion/test_reader.py ./smoke`
to exercise the desktop companion and actual Qt socket relay using simulated
Reddit responses. The test starts the relay locally without SSH. The
desktop tests passed, but live authenticated access, SSH to a real N9
and the phone UI have not been verified.
