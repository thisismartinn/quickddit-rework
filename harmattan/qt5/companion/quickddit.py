"""Read-only Quickddit desktop companion. Run with Python 3.10+."""
import argparse
import asyncio
import base64
import json
import re
import sys
import time
from urllib.parse import urlsplit

WEB = "https://www.reddit.com"
GRAPH = "https://cf.gql-fed.reddit.com/"
# Reddit persisted operation identifiers and field switches documented by
# dmilin1/hydra, revision 239fc54, api/gql/{Posts,PostDetail}.ts.
QUERIES = {
    "SubredditFeedSdui": "45faffc9969af3d623a079e279c9d9a535b6f877809426a9a8ed203f046a23f0",
    "PopularFeedSdui": "effee8db2d66287bea4e08a3ccf3a5fcb2db245c363be6fe50a3ba01e9962a24",
    "PostsByIds": "b210ea1d852cdc2c25d9bff2d9fa8a406e1a968f36392798812f336694ac27f4",
    "PostComments": "8a25ae56c1d4813102f4eded0c427b99f46f6a63f77630e78767f27ef5186f1f",
}


def switches(on, off):
    return {"include" + field: enabled for fields, enabled in ((on, True), (off, False))
            for field in fields.split()}


POST = dict(switches("""
    Awards SubredditInPosts PcpV2InPosts PostStats DeletedPosts StillMediaAltText
    ExtraStillResolutions PlaybackMp4s MuxedMp4s DevvitData CommunityStatus
    IsModRemovedContentReadAllowed UnavailablePostReason PredictedRemovalReasons
    SubredditBackgroundColor OverlayData CtaEnrichedPageTitle PlaCards
    WebviewPrefetchField AdBrowserDestinationField CollectionsHeroCard GalleryAdUrl
    CtaMediaColor FollowedForNotificationsStatus RedditHandleInfo VerificationStatus
    IsActiveComments MediaSynthesis PostTombstone
""", """
    CurrentUserAwards ExtendedVideoAsset VideoPlaybackInComments CommentId
    PlaCardThumbnail IsReceivingPostReplies LinkPreviewTitle InterestTags AutomatedFeedback
"""), commentId="", skipModerationInfo=False, skipRedditPlayPlaybackMp4s=True)

COMMENTS = dict(switches("Awards ExtendedVideoAsset PlaybackMp4s MuxedMp4s", """
    CommentsHtmlField IsGildable ModerationInfo VideoPlaybackInComments CommentViewStats
    PremiumAvatarTreatment CommentFollowedForNotificationsStatus CommentEntityHighlights
    RedditHandleInfo VerificationStatus AdEligibility ConsistencyToken
"""), subredditUserPostEditingAllowed=False, maxDepth=10, count=200, isUserMod=False,
    skipPostInfoFragment=True, callerContext={"referrer": "FEED"})


class Failure(Exception):
    """Only static, non-sensitive messages may be sent to the phone."""


def claims(value):
    # Local consistency check only. Reddit authenticates every request.
    try:
        payload = value.split(".")[1]
        result = json.loads(base64.urlsafe_b64decode(payload + "==="))
        return result if isinstance(result, dict) else {}
    except (ValueError, IndexError):
        return {}


class Reddit:
    def __init__(self, context):
        self.context = context
        self.account = None

    async def session(self):
        jar = {c["name"]: c["value"] for c in await self.context.cookies(WEB)
               if c["name"] in ("reddit_session", "token_v2")}
        account = claims(jar.get("reddit_session", "")).get("sub")
        if not account or (self.account and self.account != account):
            raise Failure("Sign in again in a new desktop companion.")
        self.account = account
        token = jar.get("token_v2", "")
        info = claims(token)
        if info.get("lid") == account and info.get("exp", 0) > time.time() + 60:
            return token
        return None

    async def authorize(self):
        token = await self.session()
        if token:
            return token
        # Only the new, isolated login context participates. Never read a
        # system browser profile, save cookies or send a token over SSH.
        await self.context.clear_cookies(name="token_v2")
        for method, path, body in [("HEAD", "/", None), ("POST", "/svc/shreddit/graphql", {})]:
            response = await self.context.request.fetch(
                WEB + path, method=method, data=body, max_redirects=0, timeout=12000,
                headers={"Origin": WEB, "Referer": WEB + "/", "Accept": "application/json"})
            status = response.status
            await response.dispose()
            if status == 429:
                raise Failure("Reddit rate limit. Try later.")
            # Reddit can set the web token even on a missing-operation 400.
            if status != 200 and not (method == "POST" and status == 400):
                raise Failure("Reddit declined the web session. Check desktop sign-in.")
        token = await self.session()
        if not token:
            raise Failure("No matching Reddit web session. Sign in again on desktop.")
        return token

    async def query(self, name, variables):
        token = await self.authorize()
        response = await self.context.request.post(
            GRAPH, max_redirects=0, timeout=12000,
            headers={"Authorization": "Bearer " + token, "Accept": "application/json"},
            data={"operationName": name, "variables": variables,
                  "extensions": {"persistedQuery": {"version": 1, "sha256Hash": QUERIES[name]}}})
        try:
            if response.status == 429:
                raise Failure("Reddit rate limit. Try later.")
            if response.status in (401, 403):
                raise Failure("Reddit denied access. Check desktop sign-in.")
            if not response.ok:
                raise Failure("Reddit request failed. Try later.")
            result = await response.json()
            if not isinstance(result.get("data"), dict):
                raise Failure("Reddit rejected the saved query. Check for updates.")
            return result["data"]
        finally:
            await response.dispose()


def row(node, community, comment=False):
    ident = node["id"]
    url = node.get("url") or ""
    sub = (node.get("subreddit") or {}).get("name") or community
    return {
        "id": ident,
        "author": (node.get("authorInfo") or {}).get("name") or "[deleted]",
        "body": ((node.get("content") or {}).get("markdown") or "")[:40000],
        "title": "" if comment else node.get("postTitle") or node.get("title") or "[deleted]",
        "path": "" if comment else f"/r/{sub}/comments/{ident[3:]}/",
        "url": url if not comment and not node.get("isSelfPost") and urlsplit(url).scheme == "https" else "",
    }


async def read(api, request):
    route = re.fullmatch(r"/r/([a-zA-Z0-9_]{1,32})/(?:(new|top)/|comments/([a-zA-Z0-9]+)/)?",
                         request["path"])
    after = request.get("after", "")
    if not route or (after and not re.fullmatch(r"t3_[a-zA-Z0-9]+", after)):
        raise Failure("Invalid Quickddit request.")
    community, sort, post = route.groups()
    if post:
        ids = ["t3_" + post]
    else:
        variables = {"sort": (sort or "hot").upper()}
        if after:
            variables["after"] = base64.b64encode(after.encode()).decode()
        operation = "PopularFeedSdui"
        if community.lower() != "popular":
            operation = "SubredditFeedSdui"
            variables["subredditName"] = community
        data = await api.query(operation, variables)
        root = next((v for v in data.values() if isinstance(v, dict) and v.get("elements")), None)
        if not root:
            raise Failure("No readable feed for this community.")
        ids = []
        for edge in root["elements"]["edges"]:
            node = edge.get("node") or {}
            ident = node.get("groupId") or node.get("id") or ""
            if not node.get("adPayload") and re.fullmatch(r"t3_[a-zA-Z0-9]+", ident) and ident not in ids:
                ids.append(ident)
            if len(ids) == 25:
                break
        if not ids or ids[-1] == after:
            return {"rows": [], "next": ""}
    data = await api.query("PostsByIds", dict(POST, ids=ids))
    posts = {p["id"]: p for p in data["postsInfoByIds"] if p and p.get("__typename") in
             ("SubredditPost", "ProfilePost", "DeletedSubredditPost")}
    rows = [row(posts[i], community) for i in ids if i in posts]
    if not rows:
        raise Failure("Reddit returned no accessible posts.")
    if post:
        data = await api.query("PostComments", dict(COMMENTS, id=ids[0]))
        forest = (data.get("postInfoById") or {}).get("commentForest") or {}
        for tree in forest.get("trees") or []:
            node = tree.get("node") or {}
            if node.get("__typename") == "Comment" and node.get("id") and not node.get("isRemoved"):
                comment = row(node, community, True)
                if comment["body"]:
                    rows.append(comment)
    return {"rows": rows, "next": "" if post else ids[-1]}


async def serve(api, proc):
    while line := await proc.stdout.readline():
        try:
            result = await asyncio.wait_for(read(api, json.loads(line)), 50)
        except Failure as exc:
            result = {"error": str(exc)}
        except Exception:
            result = {"error": "Desktop request failed. Check the connection and companion version."}
        payload = json.dumps(result, ensure_ascii=False, separators=(",", ":")).encode()
        if len(payload) > 5 * 1024 * 1024:
            payload = b'{"error":"Reddit page too large."}'
        proc.stdin.write(payload + b"\n")
        await proc.stdin.drain()


async def check_live(api):
    feed = await read(api, {"path": "/r/technology/"})
    if not feed["rows"]:
        raise Failure("Reddit returned an empty test feed.")
    thread = await read(api, {"path": feed["rows"][0]["path"]})
    print(f"Received {len(feed['rows'])} posts and {len(thread['rows']) - 1} comments.")


async def main(args):
    from playwright.async_api import async_playwright
    async with async_playwright() as pw:
        browser = await pw.chromium.launch(headless=False, channel=args.channel)
        context = await browser.new_context()
        page = await context.new_page()
        await page.goto(WEB + "/login/", wait_until="domcontentloaded")
        await asyncio.to_thread(input, "Sign in on Reddit in the new window, then press Enter here. ")
        api = Reddit(context)
        await api.authorize()
        if args.check:
            await check_live(api)
            return
        proc = await asyncio.create_subprocess_exec(
            "ssh", "-T", "-o", "ForwardAgent=no", "-o", "ClearAllForwardings=yes",
            "--", args.phone, "/opt/quickddit/bin/quickddit --relay",
            stdin=asyncio.subprocess.PIPE, stdout=asyncio.subprocess.PIPE)
        try:
            print("Select Desktop login on the N9. Press Ctrl+C here to end the session.")
            await serve(api, proc)
            if await proc.wait():
                raise Failure("SSH relay stopped. Check the phone and installed version.")
        finally:
            if proc.returncode is None:
                proc.terminate()
                await proc.wait()
            await context.close()
            await browser.close()


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("phone", nargs="?", help="SSH destination, e.g. user@192.168.2.15")
    parser.add_argument("--channel", choices=["chrome", "msedge"])
    parser.add_argument("--check", action="store_true", help="test live posts and comments without SSH")
    options = parser.parse_args()
    if not options.phone and not options.check:
        parser.error("provide the N9 SSH destination or --check")
    try:
        asyncio.run(main(options))
    except KeyboardInterrupt:
        pass
    except Failure as error:
        sys.exit(str(error))
    except Exception:
        sys.exit("Companion stopped. Check browser installation, sign-in and SSH access.")
