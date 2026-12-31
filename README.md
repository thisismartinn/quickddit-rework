# Quickddit for Nokia N9 and N950

Alpha 6 adds an experimental built-in sign-in window for Reddit on MeeGo
Harmattan PR1.3. Quickddit starts a private [WebMee](https://github.com/zsavajji/webmee)
WPE WebKit process for authorization and closes it after the callback.
Public reading, post search and threaded comments use the native Qt 5 UI.
This version is read-only.

## Use your installed app

1. Open the bottom-right menu and choose **Settings → Reddit API settings**.
2. Enter the client ID below your installed app name on
   [Reddit](https://www.reddit.com/prefs/apps). Choose **Save and use Reddit API**.
   Quickddit requests public posts directly from Reddit. No client secret,
   password, desktop companion or SSH connection is needed.
3. Choose **Subreddits** in the menu to change communities. Tap the list
   icon for Hot, New or Top. Tap a post to see comments.
4. Choose **Search posts** in API mode. Tap the subreddit name to switch
   to **All Reddit**. Back from a discussion returns to your results.

For optional sign-in, enter your exact registered redirect URL in API settings,
for example `http://localhost:8080/`. Preserve the path and trailing slash
as registered. Public API browsing does not require the browser callback.

For a personal front page, see [optional browser sign-in](harmattan/qt5/README.md#reddit-api).
Choose **Sign in to Reddit** to use the bundled window or **Use system browser**
for the external flow. After approval, you can save sign-in through the
phone credential store and restore it from API settings next time.
The bundled WebKit 2.44.4 is outdated and runs without a browser sandbox.
Use this experimental build only if you accept that risk.

## Reading options

| Source | Requirements |
| --- | --- |
| Reddit API | An installed-app client ID with Reddit API access. Account sign-in is optional. |
| Public pages | No registration. Reddit often refuses direct anonymous requests. |
| Redlib | Opt-in third-party host redlib.hbubli.cc sees your IP address and requested pages. Availability varies. |
| Desktop login | Experimental GraphQL companion with continuous SSH and desktop sign-in. |
| Saved pages | Local HTML files, no network required. |

Choose **Menu → Settings** to switch readers. API
errors never trigger automatic requests to a third-party frontend.

**Test status** — The reader and login helpers cross-compile for ARM. Desktop tests cover OAuth with
simulated Reddit responses, JSON parsing and saved pages. An N9 user confirmed public API reading in Alpha 4. The Alpha 5 callback
passed a loopback test on port 8080. Live account sign-in and the updated
phone UI still need device testing. Redlib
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
