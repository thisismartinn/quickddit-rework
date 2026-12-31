# Quickddit reader

The Qt 5 feed and discussion reuse the original Harmattan page header,
toolbar layout, theme colors, link metadata, badges, thumbnails and colored
thread guides. The API view uses the adapted LinkDelegate and CommentDelegate.
Other sources retain simple text rows because they lack reliable scores,
timestamps and nesting. Tapping a comment folds its body.

The list button changes sort order and the refresh button reloads. The rightmost menu opens Subreddits and Settings, plus Front Page and
Search posts in API mode. Settings groups the installed-app configuration
and the other sources. The home toolbar contains sort, refresh and menu.
Search has its own list so returning from a discussion keeps the results.
Back stays at the lower left on secondary pages. The header scrolls to the
top. The account page separates public client ID setup from optional browser
authorization. It contains no password or client secret field.

Verify the on-screen keyboard, theme assets, layout in both orientations,
browser callback, task switching and edge swipes on the N9.
