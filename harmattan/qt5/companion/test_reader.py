"""Run with python -B test_reader.py [path-to-desktop-smoke]. No Reddit account needed."""
import asyncio
import base64
import json
import os
from pathlib import Path
import sys
import tempfile
import time
import unittest
from unittest.mock import AsyncMock

import quickddit as q


def fixture(**values):
    return "test." + base64.urlsafe_b64encode(json.dumps(values).encode()).decode() + ".test"


def context():
    ctx = AsyncMock()
    ctx.cookies.return_value = [
        {"name": "reddit_session", "value": fixture(sub="t2_test")},
        {"name": "token_v2", "value": fixture(lid="t2_test", exp=time.time() + 900)},
    ]
    return ctx


async def post(url, *, data, headers, max_redirects, timeout):
    assert url == q.GRAPH and max_redirects == 0
    assert headers["Authorization"].startswith("Bearer test.")
    name = data["operationName"]
    assert len(data["extensions"]["persistedQuery"]["sha256Hash"]) == 64
    args = data["variables"]
    if name == "SubredditFeedSdui":
        assert args["subredditName"] == "technology" and args["sort"] == "HOT"
        ident = "t3_a"
        if "after" in args:
            assert base64.b64decode(args["after"]) == b"t3_a"
            ident = "t3_b"
        data = {"feed": {"elements": {"edges": [
            {"node": {"groupId": ident}}, {"node": {"groupId": ident}},
            {"node": {"adPayload": {"id": 1}, "id": "t3_ad"}}]}}}
    elif name == "PostsByIds":
        data = {"postsInfoByIds": [{"id": ident, "__typename": "SubredditPost",
                "postTitle": "First" if ident == "t3_a" else "Second", "url": "file:///tmp/x",
                "authorInfo": {"name": "example"}, "subreddit": {"name": "technology"}}
                for ident in args["ids"]]}
    elif name == "PostComments":
        assert args["id"] == "t3_a"
        data = {"postInfoById": {"commentForest": {"trees": [
            {"node": {"__typename": "Comment", "content": {"markdown": "Reply"}, "id": "t1_c"}},
            {"node": None}]}}}
    else:
        raise AssertionError(name)
    response = AsyncMock(status=200, ok=True)
    response.json.return_value = {"data": data}
    return response


class Tests(unittest.IsolatedAsyncioTestCase):
    async def test_routes(self):
        ctx = context()
        ctx.request.post = post
        api = q.Reddit(ctx)
        feed = await q.read(api, {"path": "/r/technology/"})
        self.assertEqual(len(feed["rows"]), 1)
        self.assertEqual(feed["rows"][0]["url"], "")
        self.assertNotIn("test.", json.dumps(feed))
        with self.assertRaises(q.Failure):
            await q.read(api, {"path": "https://example.org/"})
        with self.assertRaises(q.Failure):
            await q.read(api, {"path": "/r/x/", "after": "bad"})

    async def test_diagnostic(self):
        ctx = context()
        ctx.request.post = post
        await q.check_live(q.Reddit(ctx))

    async def test_refresh(self):
        ctx = context()
        fresh = ctx.cookies.return_value
        ctx.cookies.side_effect = [fresh[:1], fresh]
        ctx.request.fetch.side_effect = [AsyncMock(status=200), AsyncMock(status=400)]
        self.assertEqual(await q.Reddit(ctx).authorize(), fresh[1]["value"])
        self.assertEqual(ctx.request.fetch.await_count, 2)

    async def test_logout_and_rate_limit(self):
        ctx = context()
        api = q.Reddit(ctx)
        ctx.request.post.return_value = AsyncMock(status=429)
        with self.assertRaisesRegex(q.Failure, "rate limit"):
            await api.query("PostsByIds", {})
        ctx.request.post.assert_awaited_once()
        ctx.cookies.return_value = []
        with self.assertRaises(q.Failure):
            await api.authorize()

    async def test_relay(self):
        if not binary:
            self.skipTest("supply the smoke executable to exercise real Qt sockets")
        ctx = context()
        ctx.request.post = post
        with tempfile.TemporaryDirectory() as folder:
            env = dict(os.environ, HOME=folder, QT_QPA_PLATFORM="offscreen")
            proc = await asyncio.create_subprocess_exec(
                binary, "--relay", env=env, stdin=asyncio.subprocess.PIPE, stdout=asyncio.subprocess.PIPE)
            task = asyncio.create_task(q.serve(q.Reddit(ctx), proc))
            try:
                socket = Path(folder, ".quickddit-reader.sock")
                for _ in range(100):
                    if socket.exists():
                        break
                    await asyncio.sleep(.02)
                self.assertEqual(socket.stat().st_mode & 0o077, 0)
                reader = await asyncio.create_subprocess_exec(binary, "--paired", env=env)
                self.assertEqual(await reader.wait(), 0)
            finally:
                proc.stdin.close()
                await asyncio.wait_for(proc.wait(), 5)
                await task


binary = None
if __name__ == "__main__":
    if len(sys.argv) == 2:
        binary = str(Path(sys.argv.pop()).resolve())
    unittest.main(verbosity=2)
