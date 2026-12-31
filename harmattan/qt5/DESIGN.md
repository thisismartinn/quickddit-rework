# Quickddit reader

The Qt 5 feed and discussion reuse the original Harmattan page header,
toolbar layout, theme colors, link metadata, badges, thumbnails and colored
thread guides. The API view uses the adapted LinkDelegate and CommentDelegate.
Other sources retain simple text rows because they lack reliable scores,
timestamps and nesting. Tapping a comment folds its body.

The list button changes sort order and the refresh button reloads. The menu
opens Subreddits, Front Page, Reddit API settings and Reading source.
Back stays at the lower left on secondary pages. The header scrolls to the
top. The account page separates public client ID setup from optional browser
authorization. It contains no password or client secret field.

Verify the on-screen keyboard, theme assets, layout in both orientations,
browser callback, task switching and edge swipes on the N9.
