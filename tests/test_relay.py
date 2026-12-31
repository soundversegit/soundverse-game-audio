"""Checks tools/relay.py against a Soundverse that is only pretended: a small server on this computer that answers the way the documents say.
No key, no money, no network.   python3 -I tests/test_relay.py [examples/made_to_order, built]"""
import http.server, importlib.util, io, json, os, subprocess, sys, tempfile, threading, time, urllib.error, urllib.request, wave

HERE = os.path.dirname(os.path.abspath(__file__)); RELAY = os.path.join(HERE, "..", "tools", "relay.py")
sys.dont_write_bytecode = True
spec = importlib.util.spec_from_file_location("relay", RELAY); relay = importlib.util.module_from_spec(spec); spec.loader.exec_module(relay)
KEY = "sksoundverse_not_a_real_key"
good = bad = 0


def check(ok, what, value=""):
    global good, bad
    good, bad = good + bool(ok), bad + (not ok)
    print("ok  " if ok else "FAIL", what, value if value != "" else "")


def tone(seconds=0.2):
    out = io.BytesIO()
    with wave.open(out, "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(8000); w.writeframes(b"\x10\x20" * int(8000 * seconds))
    return out.getvalue()


class Fake(http.server.BaseHTTPRequestHandler):
    """Soundverse: what it was asked is kept in `log`, what goes wrong next is in `trouble`."""
    log, trouble, tasks, once, polls, plan = [], [], {}, {}, 1, "2999-08-01T00:00:00Z"

    def log_message(self, *a):
        pass

    def say(self, code, what, kind="application/json"):
        data = what if isinstance(what, bytes) else json.dumps(what).encode()
        self.send_response(code); self.send_header("Content-Type", kind); self.send_header("Content-Length", str(len(data))); self.end_headers(); self.wfile.write(data)

    def took(self):
        body = self.rfile.read(int(self.headers.get("Content-Length") or 0))
        Fake.log.append((self.command, self.path, dict(self.headers), json.loads(body) if body else None))
        if self.path.startswith("/signed/"):
            return False
        if self.headers.get("Authorization") != "Bearer " + KEY:
            self.say(401, {"error": "Unauthorized", "message": "no key", "retryable": False}); return True
        if Fake.trouble and Fake.trouble[0][0] == self.command:
            _, code, what = Fake.trouble.pop(0); self.say(code, what); return True
        return False

    def do_GET(self):
        if self.took():
            return
        part = self.path.strip("/").split("/")
        if self.path == "/v1/tools":
            self.say(200, {"tools": [{"id": "old", "operation": "sfx_gen", "model": "v4"}, {"id": "fx", "operation": "sfx_gen", "model": "v5"},
                                     {"id": "mu", "operation": "generate_music", "model": "v9"}, {"id": "so", "operation": "generate_song", "model": "v9"}]})
        elif self.path == "/v1/account/balance":
            self.say(200, {"total_effective": 12500, "base_effective": 10000, "extra_cents": 2500, **({"base_expires_at": Fake.plan} if Fake.plan else {})})
        elif part[:2] == ["v1", "generations"]:
            t = Fake.tasks[part[2]]; t["seen"] += 1
            if "a bad one" in t["body"]["payload_json"]:
                self.say(200, {"task_id": part[2], "status": "failed", "error_message": "the model said no"})
            elif t["seen"] <= Fake.polls:
                self.say(200, {"task_id": part[2], "status": "processing"})
            else:
                self.say(200, {"task_id": part[2], "status": "completed", "output": {"assets": [{"file_id": "file-" + part[2]}]}})
        elif part[:2] == ["v1", "files"]:
            self.say(200, {"url": f"http://127.0.0.1:{self.server.server_address[1]}/signed/{part[2]}?sig=abc"})
        elif part[0] == "signed":
            self.say(200, tone(), "audio/wav")
        else:
            self.say(404, {"error": "NotFound", "message": "?"})

    def do_POST(self):
        if self.took():
            return
        k, body = self.headers["Idempotency-Key"], Fake.log[-1][3]
        if k not in Fake.once:
            Fake.once[k] = f"task{len(Fake.tasks)}"; Fake.tasks[Fake.once[k]] = {"body": body, "seen": 0}
        self.say(201, {"task_id": Fake.once[k], "status": "queued"})


def start(server):
    threading.Thread(target=server.serve_forever, daemon=True).start(); return server.server_address[1]


def ask(port, method, path, body=None, raw=None, **head):
    data = raw if raw is not None else None if body is None else json.dumps(body).encode()
    try:
        with urllib.request.urlopen(urllib.request.Request(f"http://127.0.0.1:{port}{path}", data, head, method=method), timeout=20) as r:
            got = r.read(); return r.status, json.loads(got) if r.headers["Content-Type"] == "application/json" else got
    except urllib.error.HTTPError as e:
        return e.code, json.loads(e.read() or b"{}")


def until(port, id, seconds=15):
    end = time.time() + seconds
    while time.time() < end:
        said = ask(port, "GET", "/v1/make/" + id)[1]
        if said["state"] != "waiting":
            return said
        time.sleep(0.02)
    return {"state": "still waiting"}


def made():
    return [r for r in Fake.log if r[0] == "POST"]


def settled(seconds=10):
    """How many orders there were, once none is on its way any more: a wish is answered before its order leaves."""
    n, since, end = len(made()), time.time(), time.time() + seconds
    while time.time() < min(end, since + 0.5):
        time.sleep(0.02)
        if len(made()) != n:
            n, since = len(made()), time.time()
    return n


def main():
    relay.Shelf.every = 0.02
    api = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Fake); base = f"http://127.0.0.1:{start(api)}"
    with tempfile.TemporaryDirectory() as home:
        folder = os.path.join(home, "sounds")
        new = lambda most=100, only=None, songs=None, where=folder: start(relay.serve("127.0.0.1", 0, relay.Shelf(relay.Soundverse(KEY, 1, base), where, most, only), songs or relay.NoSongs()))
        p = new()

        # ---- one sound, from the wish to the file
        wish = {"kind": "effect", "text": "a heavy  wooden door ", "seconds": 2.04, "variant": 1}
        code, said = ask(p, "POST", "/v1/make", wish); id = said.get("id", "")
        check(code == 200 and said["state"] in ("waiting", "ready") and relay.ID.fullmatch(id), "a wish gets a number at once", id)
        check(until(p, id)["state"] == "ready", "and is ready a while later")
        code, sound = ask(p, "GET", "/v1/audio/" + id); check(code == 200 and sound == tone(), "the sound is handed out")
        sent = made()[0]
        check(sent[1] == "/v1/generations" and sent[3]["tool_id"] == "fx" and sent[3]["license"] == 1 and isinstance(sent[3]["payload_json"], str), "asked for the way the documents say")
        check(json.loads(sent[3]["payload_json"]) == {"description": "a heavy wooden door", "duration_seconds": 2.0}, "with the words and the length", sent[3]["payload_json"])
        check(sent[2].get("X-Soundverse-Strict-Inputs") == "true" and sent[2]["Idempotency-Key"].startswith(id), "and so that asking twice never costs twice")
        signed = [r for r in Fake.log if r[1].startswith("/signed/")]
        check(len(signed) == 1 and "Authorization" not in signed[0][2], "the key stays out of the link to the file")
        kept = "".join(open(os.path.join(folder, f), errors="replace").read() for f in os.listdir(folder)) + json.dumps(said)
        check(KEY not in kept, "the key is in no file and in no answer")

        # ---- the same wish, from many at once
        n = len(made()); same = {"text": "rain on a tin roof", "seconds": 3}; ids = []
        crowd = [threading.Thread(target=lambda: ids.append(ask(p, "POST", "/v1/make", same)[1].get("id"))) for _ in range(20)]
        [t.start() for t in crowd]; [t.join() for t in crowd]; until(p, ids[0])
        check(len(set(ids)) == 1 and len(made()) == n + 1, "twenty players, one sound, paid for once", len(made()) - n)
        ask(p, "POST", "/v1/make", {"text": "a heavy wooden door", "seconds": 2}); check(len(made()) == n + 1, "said a little differently it is still the same")
        two = ask(p, "POST", "/v1/make", {**same, "variant": 2})[1]["id"]; until(p, two); check(two != ids[0] and len(made()) == n + 2, "another take is another sound")

        # ---- the same wish under Sync, for the finished game: another order, in another folder
        sync = relay.shelf_folder(folder, 4); n = len(made())
        q = start(relay.serve("127.0.0.1", 0, relay.Shelf(relay.Soundverse(KEY, 4, base), sync, 100), relay.NoSongs()))
        again = ask(q, "POST", "/v1/make", wish)[1]["id"]
        check(until(q, again)["state"] == "ready" and again == id and len(made()) == n + 1 and made()[-1][3]["license"] == 4, "under Sync it is made anew, as licence 4", len(made()) - n)
        check(made()[-1][2]["Idempotency-Key"] not in {r[2]["Idempotency-Key"] for r in made()[:-1]}, "and as an order of its own, so the old sound never comes back for it")
        check(os.path.dirname(sync) == folder and os.path.exists(os.path.join(sync, id + ".wav")) and relay.shelf_folder("s") == "s" and relay.shelf_folder("s", 4, True) == os.path.join("s", "pretend"), "every licence keeps its sounds apart")

        # ---- music and songs
        m = ask(p, "POST", "/v1/make", {"kind": "music", "text": "slow violin", "seconds": 40})[1]["id"]; until(p, m)
        check(made()[-1][3]["tool_id"] == "mu" and json.loads(made()[-1][3]["payload_json"]) == {"prompt": "slow violin", "duration_seconds": 40, "versions": 1}, "music")
        s = ask(p, "POST", "/v1/make", {"kind": "song", "text": "a lullaby", "lyrics": "sleep\nnow"})[1]["id"]; until(p, s)
        check(made()[-1][3]["tool_id"] == "so" and json.loads(made()[-1][3]["payload_json"]) == {"prompt": "a lullaby", "lyrics": "sleep\nnow", "versions": 1}, "a song with its words")

        # ---- trouble
        n = len(made()); Fake.trouble = [("POST", 429, {"error": "RateLimited", "message": "slow down", "retryable": True}), ("POST", 503, {})]
        b = ask(p, "POST", "/v1/make", {"text": "busy"})[1]["id"]
        check(until(p, b)["state"] == "ready" and len(made()) == n + 3 and len({r[2]["Idempotency-Key"] for r in made()[n:]}) == 1, "busy twice: asked again as the same order", len(made()) - n)
        Fake.trouble = [("POST", 402, {"error": "InsufficientBalance", "message": "Your balance is too low", "retryable": False})]
        b = until(p, ask(p, "POST", "/v1/make", {"text": "too dear"})[1]["id"]); check(b["state"] == "failed" and "balance is too low" in b["why"], "no money: says so", b.get("why"))
        b = until(p, ask(p, "POST", "/v1/make", {"text": "a bad one"})[1]["id"]); check(b["state"] == "failed" and "the model said no" in b["why"], "it could not be made: says why", b.get("why"))
        n = len(made()); ask(p, "POST", "/v1/make", {"text": "a bad one"}); check(len(made()) == n, "and isn't tried again at once")
        Fake.trouble = [("POST", 404, {"error": "UnknownTool", "message": "gone", "retryable": False})]
        b = ask(p, "POST", "/v1/make", {"text": "moved"})[1]["id"]; check(until(p, b)["state"] == "ready", "a tool with a new number is looked up again")

        # ---- what it refuses
        n, wrong = settled(), 0
        for w in ({}, [], "x", {"text": ""}, {"text": "x" * 2000}, {"text": 5}, {"text": "x", "kind": "film"}, {"text": "x", "kind": []}, {"text": "x", "kind": "song"}, {"text": "x", "lyrics": "la"}, {"text": "x", "seconds": "2"},
                  {"text": "x", "seconds": -1}, {"text": "x", "seconds": float("nan")}, {"text": "x", "variant": 0}, {"text": "x", "variant": True}, {"text": "x", "license": 5}):
            wrong += ask(p, "POST", "/v1/make", w)[0] != 400
        check(wrong == 0 and len(made()) == n, "wishes that make no sense", wrong)
        check(ask(p, "POST", "/v1/make", raw=b"{")[0] == 400 and ask(p, "POST", "/v1/make", raw=b"x" * 30000)[0] == 413, "not JSON, and far too much")
        check(ask(p, "POST", "/v1/make", {"text": "sneaky"}, Origin="https://elsewhere.example")[0] == 403 and len(made()) == n, "a web page can't spend the money")
        ways = ["/", "/v1", "/v1/audio/..%2f..%2fetc%2fpasswd", "/v1/audio/../../x", "/v1/songs/../x/audio", "/v1/make/nobody", "/v1/audio/nobody", "/sounds", "/v1/audio/" + "a" * 500]
        check(all(ask(p, "GET", w)[0] == 404 for w in ways), "addresses that lead nowhere")
        code, said = ask(p, "GET", "/v1/songs"); check(code == 501 and "Soundverse" in said["message"], "no songs: says why", code)

        # ---- a limit for the day, and a list
        n = len(made()); q = new(most=2, where=os.path.join(home, "few"))
        codes = [ask(q, "POST", "/v1/make", {"text": f"number {i}"})[0] for i in range(4)]; check(codes == [200, 200, 402, 402], "no more than so many a day", codes)
        listed = new(where=os.path.join(home, "listed"), only={relay.name_of(relay.clean({"text": "a bell", "seconds": 1}))})
        check(ask(listed, "POST", "/v1/make", {"text": "a bell", "seconds": 1})[0] == 200 and ask(listed, "POST", "/v1/make", {"text": "a gong"})[0] == 403, "only what is on the game's list")

        # ---- what opens it: a key with a monthly plan
        n = settled(); shut = start(relay.serve("127.0.0.1", 0, relay.Shelf(relay.NoKey(), folder, 100), relay.NoSongs()))
        code, said = ask(shut, "POST", "/v1/make", {"text": "a gate"}); check(code == 401 and said["error"] == "NeedsKey" and said["link"] == relay.PLANS, "no key: locked, with the link to the plans", code)
        check(ask(shut, "POST", "/v1/make", wish)[1]["state"] == "ready" and ask(shut, "GET", "/v1/audio/" + id)[0] == 200, "what was made before still plays")
        relay.Gate.closed_for = 0.0
        shelf = relay.Shelf(relay.Soundverse("wrong", 1, base), os.path.join(home, "wrong")); code, said = ask(start(relay.serve("127.0.0.1", 0, shelf, relay.NoSongs())), "GET", "/v1/unlock")
        check(said["state"] == "locked" and said["error"] == "NeedsKey" and said["link"] == relay.KEYS, "a key Soundverse doesn't know: locked, with the link to the keys", said.get("why"))
        for Fake.plan, what in (("", "a key without a plan"), ("2020-01-01T00:00:00Z", "a plan that has run out")):
            g = new(where=os.path.join(home, "gate")); code, said = ask(g, "POST", "/v1/make", {"text": "a gate"})
            check(code == 402 and said["error"] == "NeedsPlan" and said["link"] == relay.PLANS and ask(g, "GET", "/v1/unlock")[1]["state"] == "locked" and len(made()) == n, what + ": locked, and nothing is ordered", code)
        Fake.plan = "2999-08-01T00:00:00Z"; check(ask(g, "GET", "/v1/unlock")[1] == {"state": "open"}, "the plan is paid: open, without a restart")
        b = ask(g, "POST", "/v1/make", {"text": "a gate"})[1]; check(until(g, b["id"])["state"] == "ready" and len(made()) == n + 1, "and the sound is made")
        g = new(where=os.path.join(home, "away")); Fake.trouble = [("GET", 503, {})]; check(ask(g, "GET", "/v1/unlock")[1]["state"] == "open", "Soundverse away for a moment locks nobody out"); Fake.trouble = []

        # ---- switched off and on again
        time.sleep(0.3); n = len(made()); again = new(); check(ask(again, "GET", "/v1/make/" + id)[1]["state"] == "ready" and ask(again, "GET", "/v1/audio/" + id)[0] == 200 and len(made()) == n, "after a restart the sounds are still there")
        half = os.path.join(home, "half"); os.makedirs(half); w = relay.clean({"text": "half done"}); h = relay.name_of(w)
        Fake.tasks["old"] = {"body": {"payload_json": ""}, "seen": 0}
        with open(os.path.join(half, h + ".json"), "w") as f:
            json.dump({"wish": w, "state": "waiting", "asked": [time.time()], "task": "old"}, f)
        r = new(where=half); check(until(r, h)["state"] == "ready" and len(made()) == n, "one that was under way is fetched, not paid for again")

        # ---- songs of your own
        os.makedirs(os.path.join(home, "music"))
        with open(os.path.join(home, "music", "rain.wav"), "wb") as f:
            f.write(tone(1))
        book = {"songs": [{"id": "rain", "title": "Rain", "by": "Somebody", "licence": "CC BY 4.0", "file": "rain.wav", "secret": "x"}], "playlists": [{"id": "night", "title": "Night", "by": "Somebody", "songs": ["rain"]}]}
        path = os.path.join(home, "music", "songs.json")

        def write(what):
            with open(path, "w") as f:
                json.dump(what, f)
        write(book); r = new(songs=relay.Songs(path, folder))
        want = {"id": "rain", "title": "Rain", "by": "Somebody", "licence": "CC BY 4.0"}
        check(ask(r, "GET", "/v1/songs?find=RAI")[1] == {"songs": [want]} and ask(r, "GET", "/v1/songs?find=snow")[1] == {"songs": []}, "songs are found by their name, and show their licence")
        check(ask(r, "GET", "/v1/playlists")[1]["playlists"][0]["id"] == "night" and ask(r, "GET", "/v1/playlists/night")[1]["songs"] == [want], "a playlist and its songs")
        check(ask(r, "GET", "/v1/songs/rain/audio") == (200, tone(1)) and ask(r, "GET", "/v1/songs/snow/audio")[0] == 404, "a song can be heard")
        refused = 0
        for change in ({"licence": ""}, {"by": None}, {"file": "../sounds/" + id + ".wav"}, {"file": "/etc/hosts"}, {"id": "../x"}):
            write({"songs": [{**book["songs"][0], **change}]})
            try:
                relay.Songs(path, folder)
            except SystemExit:
                refused += 1
        check(refused == 5, "no licence, no name, or a file from somewhere else: refused", refused)

        # ---- as a program
        env = {k: v for k, v in os.environ.items() if k != "SOUNDVERSE_API_KEY"}
        run = lambda *a, **e: subprocess.run([sys.executable, "-I", RELAY, *a], env={**env, **e}, capture_output=True, text=True, timeout=30, cwd=home)
        done = run("--check"); check(done.returncode == 1 and "SOUNDVERSE_API_KEY" in done.stdout and relay.PLANS in done.stdout, "without a key it says what to do, with the link to the plans")
        check("--list" in run("--address", "0.0.0.0", SOUNDVERSE_API_KEY=KEY).stderr, "open to others only with a list")
        write(book); t = subprocess.Popen([sys.executable, "-I", RELAY, "--pretend", "--port", "0", "--songs", path], env=env, stdout=subprocess.PIPE, text=True, cwd=home)
        try:
            line = t.stdout.readline(); port = int(line.split("127.0.0.1:")[1].split()[0]); n = len(Fake.log)
            a = ask(port, "POST", "/v1/make", {"text": "one", "seconds": 1})[1]["id"]; check(until(port, a)["state"] == "ready", "pretending works without a key")
            got = ask(port, "GET", "/v1/audio/" + a)[1]
            with wave.open(io.BytesIO(got)) as w:
                check(w.getnframes() == 44100 and max(got[44:]) > 0 and len(Fake.log) == n, "and gives a beep of the right length")
            if len(sys.argv) > 1:
                done = subprocess.run([os.path.abspath(sys.argv[1]), home, str(port)], capture_output=True, text=True, timeout=60); print(done.stdout)
                with wave.open(os.path.join(home, "made_to_order.wav")) as w:
                    check(done.returncode == 0 and "Rain, by Somebody (CC BY 4.0)" in done.stdout and w.getnframes() == 24 * 48000, "the example makes a door and plays a playlist through the engine", w.getnframes())
        finally:
            t.terminate(); t.wait(); t.stdout.close()
    print(f"{good} good, {bad} bad"); return bad != 0


if __name__ == "__main__":
    sys.exit(main())
