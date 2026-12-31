# Quickddit for Nokia N9 and N950

This fork adds a read-only Qt 5 reader for MeeGo Harmattan PR1.3. Alpha 3
can read public posts and comments on the phone without SSH, a computer,
a Reddit login or an API key.

**On the N9**, open the bottom-right menu, tap **Use Redlib** and confirm.
Enter a subreddit such as `nokia_n9` and tap **Open**. Quickddit remembers
this setting. The independent service `redlib.hbubli.cc` can see your IP
address and the pages you request. Choose **Use public pages** to switch
back to Reddit directly.

## Do I need to sign in to read live Reddit?

**Only Desktop login requires a Reddit account.** On first launch Quickddit starts in public
mode and tries to load live posts directly on the phone. Reddit may refuse
anonymous requests even when your internet connection works.

| Mode | Reddit login | Desktop connection | What you can read |
| --- | --- | --- | --- |
| Use Redlib | No | No | Public posts and comments via a third-party Redlib server |
| Public pages (default) | No | No | Live posts and comments when Reddit serves readable public pages or feeds |
| Desktop login | Yes | Required throughout browsing | Live posts and comments requested through Reddit's GraphQL service |
| Read saved pages | No | No | HTML files already on the phone, even offline |

In **Desktop login**, the companion makes every Reddit request. Signing in
once and disconnecting the computer will stop new posts and comments from
loading in that mode. Choose **Use public pages** to go back to direct
browsing. Stop the companion with Ctrl+C to end its session.

**Test status** — The Qt reader loaded live posts, a second page and
comments through Redlib on desktop. Direct anonymous requests to Reddit
were denied during development. The
companion passed tests with simulated responses. Live signed-in browsing
and operation on a physical N9 remain unverified.

[Install on the N9](harmattan/qt5/README.md#install) ·
[Read through Redlib](harmattan/qt5/README.md#read-through-redlib) ·
[Set up optional desktop login](harmattan/qt5/README.md#desktop-login-experimental) ·
[Try saved pages](harmattan/qt5/README.md#saved-pages-and-device-smoke-test)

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
