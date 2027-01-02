# Quickddit for Nokia N9 and N950

[Alpha 15 handoff and N9 test checklist](HANDOFF.md)

Alpha 15 keeps the last 200 opened threads in **History** and dims their titles.
Use the thread menu to **Bookmark** a discussion. History and bookmarks stay on this phone.
Find both lists in the home menu. History can be paused or cleared independently.

Use **Next parent** in Reddit API threads to skip nested replies. Swipe between
full-screen gallery photos at normal zoom. Pinch to zoom, drag to pan or double-tap to reset.
Open the Comments menu to **Share thread** through the Nokia share menu or **Copy link**.
Reddit API threads start with replies collapsed. Tap a parent to show or hide its replies.
Turn off **Collapse replies by default** in Settings to start with every loaded reply visible.

Quickddit retries a refused connection once after **Finish sign-in**. It verifies saved Reddit sign-ins and restores them on the first Reddit API request.
The reader stays in portrait.
Tap a photo in a discussion to open a full-screen view that can rotate.
Back returns to portrait. Videos still open externally.

To sign in with another phone, choose **QR code** in Settings. After
approval, tap **Paste link** at bottom right. Back returns to the same
QR code. **Paste from clipboard** replaces the entire masked field.

On MeeGo Harmattan PR1.3, public
reading, post search and threaded comments use the native Qt 5 UI. The
standard package has no WebKit dependency. This version is read-only.

## Use your installed app

1. Open the bottom-right menu and choose **Settings → Source → Reddit API → Set up Reddit API**.
2. Enter the client ID below your installed app name on
   [Reddit](https://www.reddit.com/prefs/apps). Choose **Save**.
   Quickddit requests public posts directly from Reddit. No client secret,
   password, desktop companion or SSH connection is needed.
3. Choose **Subreddits** in the menu to change communities. Tap the list
   icon for Hot, New or Top. Tap a post to see comments.
4. Choose **Search posts** in API mode. Tap the subreddit name to switch
   to **All Reddit**. Back from a discussion returns to your results.

For optional sign-in, enter your exact registered redirect URL in API settings,
for example `http://localhost:8080/`. Preserve the path and trailing slash
as registered. Public API browsing does not require the browser callback.

New sign-ins request `read` and `identity` to show your Reddit username.
Existing read-only sessions still work and show **Signed in**. To see
your username, sign out and authorize again. **Sign out** keeps your app
settings and removes the saved sign-in from this phone.

Choose **QR code** to use another phone. For automatic
return over Wi-Fi, use the Alpha 15 helper. Older helpers reject the new permissions.
To start it, run [wifi_login.py](harmattan/qt5/companion/wifi_login.py)
with Python 3 and the OpenSSL command line tool on a computer on the same
private Wi-Fi network. Select **Wi-Fi sign-in** in Quickddit, enter the
address shown and compare the pairing codes. Approve Reddit in the
computer browser. The callback returns automatically and the helper exits.
There is no SSH setup. [Full instructions and QR fallback](harmattan/qt5/README.md#automatic-wi-fi-sign-in).

Choose **Save sign-in on this phone** once. Wait for **Sign-in saved and verified**.
On the next launch with Reddit API selected, check **Settings → Reddit account**.
If automatic restore fails, the account section shows the error and offers a retry when a saved entry exists. The experimental WebMee build option remains
unverified.

## Reading options

| Source | Requirements |
| --- | --- |
| Reddit API | An installed-app client ID with Reddit API access. Account sign-in is optional. |
| Public Reddit | No registration. Reddit often refuses direct anonymous requests. |
| Redlib | Opt-in third-party host redlib.hbubli.cc sees your IP address and requested pages. Availability varies. |
| Desktop companion | Experimental GraphQL companion with continuous SSH and desktop sign-in. |
| Saved pages | Local HTML files, no network required. |

Choose **Menu → Settings → Source** to switch readers. API
errors never trigger automatic requests to a third-party frontend.

**Test status** — The lightweight ARM package builds. Desktop tests cover OAuth with
simulated Reddit responses, JSON parsing and saved pages. An N9 user confirmed public API reading in Alpha 4. The port 8080 loopback test passed, as did the TLS handoff between
the helper and a desktop build using simulated authorization. The user confirmed Alpha 9 worked on the N9. Alpha 15 still needs a live username, status bar and UI check. Redlib
worked in desktop tests but timed out or cancelled on a phone.

[Installation and setup](harmattan/qt5/README.md) ·
[Build and test](harmattan/qt5/README.md#build-and-test)

## Original Quickddit clients

The following documentation and feature table describe the historical
clients. The Qt 5 Harmattan alpha does not support voting, posting or messaging.

Quickddit is a free and open source Reddit client for mobile phones. Quickddit is **not** an official client
of Reddit and is not affiliated with Reddit in any way.

Quickddit is developed using Qt and currently available for MeeGo Harmattan (Qt 4.7.4), Sailfish OS (Qt 5.6) and Ubuntu-touch (Qt 5.9).
The logic part is developed in C++ while the UI is developed in QML.

The Harmattan port has been left at 1.0.0 feature level, and will not receive new features.

Features
========
| Feature                | SailfishOS | Ubuntu Touch | Nokia Harmattan (N9) |
|------------------------|:----------:|:------------:|:--------------------:|
| Browse anonymously     | Y | Y | Y |
| Sign into Reddit       | Y | Y | Y |
| Multi account          | Y | Y | Y |
| Submit/edit new links and self-posts | Y | Y | Y |
| add, reply, edit, delete comments | Y | Y | Y |
| Browse your messages   | Y | Y | Y |
| Send messages          | Y | Y | Y |
| Vote on comments and posts | Y | Y | Y |
| Save comments and posts | Y | Y | Y |
| Multireddit support    | partial | partial | partial |
| integrated image viewer | Y | Y | Y |
| integrated reddit gallery viewer | Y | Y | |
| integrated Imgur album viewer | Y | Y | Y |
| integrated video player | Y | Y | |
| integrated webviewer   | Y | Y | |
| search posts           | Y | | Y |
| search subreddits      | Y | Y | Y |
| inbox notifications    | Y | | Y |
| watch clipboard for reddit links | Y | | Y |
| TOR                    | Y | | Y |
| Post flair             | partial | partial | |
| User flair             | | | |
| Friends                | | | |
| Moderator features     | | | |

Reddit API client id and secret
----------------------------------

If you want to build Quickddit with OAuth support, remember to [get your own Reddit API client
id and secret](https://github.com/reddit/reddit/wiki/OAuth2) and fill it up in
[src/quickdditmanager.cpp](src/quickdditmanager.cpp) or define `REDDIT_CLIENT_ID`,
`REDDIT_CLIENT_SECRET` and `REDDIT_REDIRECT_URL` in project file or QtCreator.

Optionally you can also define `IMGUR_CLIENT_ID` with your own Imgur API client id.

TODO
-----

- (Local) browse history
- bookmark users, locally or using reddit 'friend' feature.
- Add more filtering options, e.g. by flair
- Reddit Live and/or a method of 'live' following a post

Download
--------
- MeeGo Harmattan (Nokia N9/N950): [OpenRepos](https://openrepos.net/content/accumulator/quickddit)
- SailfishOS (Jolla): [OpenRepos](https://openrepos.net/content/accumulator/quickddit-0)
- Ubuntu-touch: [OpenStore](https://open-store.io/app/quickddit) or build with `clickable -c ubuntu-touch/clickable.json`

License
-------
All files in this project are licensed under the GNU GPLv3+, unless otherwise stated.

    Quickddit - Reddit client for mobile phones
    Copyright (C) 2013-2014  Dickson Leong
    Copyright (C) 2015-2020  Sander van Grieken

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see [http://www.gnu.org/licenses/].

## N9 draft builds

Run [N9 draft build](https://github.com/thisismartinn/quickddit-rework/actions/workflows/n9.yml) manually on `master` when authorized to accept the Nokia Qt SDK 1.2.1 license for that build. Leave the box unchecked to skip the job. A source push alone does not start a build.

The runner builds the ARM toolchain, Qt Base, Qt Declarative and Quickddit in a fresh container. Allow several hours. After checking the package architecture and Harmattan signature list, it uploads the app and SHA-256 checksum to a new **draft** under [Releases](https://github.com/thisismartinn/quickddit-rework/releases). The Qt runtime packages are separate. This workflow uses no Actions artifact or compiler cache. Release files still occupy storage until removed.
