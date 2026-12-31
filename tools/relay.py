"""relay.py   stands between a game and the Soundverse API, so that the API key never is inside a game.

The game asks the relay for a sound in words. The relay asks Soundverse, waits, keeps the sound as a WAV file, and hands it out. The same wish
is made and paid for once, however many players ask for it. Only Python (3.9 or newer) is needed, and ffmpeg for sounds that don't come as WAV.

  python3 -I relay.py --pretend                          without a key and without paying: every sound is a beep. Start here
  SOUNDVERSE_API_KEY=... python3 -I relay.py             real sounds, for games on this computer only
  ... --address 0.0.0.0 --list wishes.json               for your players: only the wishes on your list are ever made

  --port 8787          where it listens
  --folder sounds      where the sounds are kept
  --most-a-day 10      no more than so many new sounds in 24 hours. Every one costs money
  --license 1          the Soundverse licence the sounds are made under: 1 Royalty-Free, for building and trying ... 4 Sync, 5 Master. A released
                       game needs 4 for its made sounds. The monthly plans don't include it: write to api@soundverse.ai before you release.
                       A sound keeps the licence it was made under, so the sounds of each licence have a folder of their own: sounds/license-4
  --list wishes.json   [{"kind": "effect", "text": "a heavy wooden door slams shut", "seconds": 2}, ...]
  --anything           others can reach the relay and may still wish for whatever they like (they spend your money, up to --most-a-day)
  --check              only says whether your key opens the engine: is there a key, does Soundverse know it, does a monthly plan run on it
  --songs songs.json   songs and playlists of your own for the game's radio:
                         {"songs": [{"id": "rain", "title": "Rain", "by": "Somebody", "licence": "CC BY 4.0", "link": "https://...", "file": "rain.wav"}],
                          "playlists": [{"id": "evening", "title": "Evening", "by": "Somebody", "songs": ["rain"]}]}
                       "by" and "licence" have to be there: a song whose licence nobody knows isn't played.

What opens it: the hundred built-in sounds and the ten instruments need nothing. Everything made to order needs a Soundverse API key with a monthly plan:
  1. choose a plan    https://platform.soundverse.ai/enterprise-platform/plans
  2. make a key       https://platform.soundverse.ai/apikeys
  3. put it into SOUNDVERSE_API_KEY where this relay runs. Nothing to restart when a plan starts, changes or is renewed: the relay looks again by itself.

What the game asks:
  POST /v1/make {"kind": "effect" | "music" | "song", "text", "lyrics", "seconds", "variant"}  ->  {"id", "state": "waiting" | "ready" | "failed", "why"}
  GET  /v1/make/ID                                 the same answer again
  GET  /v1/audio/ID                                the sound, a WAV file
  GET  /v1/unlock                                  {"state": "open" | "locked", "error", "why", "link"}: whether new sounds can be made, and where to change that
  GET  /v1/songs?find=...   /v1/playlists?find=...   /v1/playlists/ID   /v1/songs/ID/audio
Whatever goes wrong comes back as {"error", "message"}, and with a "link" when a key, a plan or credit is missing."""
import argparse, calendar, hashlib, http.server, io, json, math, os, re, shutil, socket, struct, subprocess, sys, tempfile, threading, time
import urllib.error, urllib.parse, urllib.request, wave
from concurrent.futures import ThreadPoolExecutor

API = "https://apiv2.soundverse.ai"
PLANS = "https://platform.soundverse.ai/enterprise-platform/plans"      # the monthly plans: paying one of them is what opens the engine
KEYS, BILLING = "https://platform.soundverse.ai/apikeys", "https://platform.soundverse.ai/billing"
# What a wish becomes at Soundverse: the operation, the newest version of it, the longest text.
KINDS = {"effect": ("sfx_gen", "v5", 450), "music": ("generate_music", "v9", 1024), "song": ("generate_song", "v9", 1024)}
BIGGEST = 200 << 20
ID = re.compile(r"[A-Za-z0-9_-]{1,80}")


class No(Exception):
    """Why something can't be done. bLater: it may work in a moment."""
    def __init__(self, code, error, message, later=False, link=""):
        super().__init__(message); self.code, self.error, self.later, self.link = code, error, later, link


def clean(wish):
    """A wish as it is kept, or No. Two wishes for the same thing come out the same."""
    if not isinstance(wish, dict) or set(wish) - {"kind", "text", "lyrics", "seconds", "variant"}:
        raise No(400, "BadWish", "a wish has kind, text, lyrics, seconds and variant, and nothing else")
    kind = wish.get("kind", "effect")
    if not isinstance(kind, str) or kind not in KINDS:
        raise No(400, "BadWish", "kind is effect, music or song")
    text, lyrics = wish.get("text"), wish.get("lyrics", "")
    if not isinstance(text, str) or not text.strip() or len(text.strip()) > KINDS[kind][2]:
        raise No(400, "BadWish", f"text says what it should sound like, in up to {KINDS[kind][2]} characters")
    if not isinstance(lyrics, str) or len(lyrics) > 3000 or bool(lyrics.strip()) != (kind == "song"):
        raise No(400, "BadWish", "a song needs lyrics of up to 3000 characters, and nothing else has any")
    seconds, variant = wish.get("seconds", 0), wish.get("variant", 1)
    if isinstance(seconds, bool) or not isinstance(seconds, (int, float)) or not math.isfinite(seconds) or seconds < 0:
        raise No(400, "BadWish", "seconds is a number")
    if isinstance(variant, bool) or not isinstance(variant, int) or not 1 <= variant <= 99:
        raise No(400, "BadWish", "variant is a whole number from 1 to 99")
    if kind == "effect":
        seconds = round(min(30.0, max(0.5, float(seconds or 5))), 1)
    else:
        seconds = 0 if kind == "song" else int(min(300, seconds))
    return {"kind": kind, "text": " ".join(text.split()), "lyrics": lyrics.strip(), "seconds": seconds, "variant": variant}


def name_of(wish):
    return hashlib.sha256(json.dumps(wish, sort_keys=True).encode()).hexdigest()[:32]


class NoWay(urllib.request.HTTPRedirectHandler):
    """The key goes to Soundverse and nowhere else, so nobody may send us on."""
    def redirect_request(self, *a):
        return None


class NoKey:
    """No key, no new sounds: Soundverse refuses every call without one, so none is made."""
    def plan(self):
        raise No(401, "NeedsKey", "needs a Soundverse API key with a monthly plan: put yours into SOUNDVERSE_API_KEY where the relay runs, never into the game", link=PLANS)


class Soundverse:
    """The four calls this needs of the Soundverse API."""
    def __init__(self, key, license=1, base=API):
        self.key, self.license, self.base = key, license, base
        self.ids, self.door = {}, urllib.request.build_opener(NoWay)

    def call(self, method, path, body=None, **more):
        head = {"Authorization": "Bearer " + self.key, "Accept": "application/json", "User-Agent": "soundverse-audio-relay/0.1", **more}
        if body is not None:
            head["Content-Type"] = "application/json"
        q = urllib.request.Request(self.base + path, None if body is None else json.dumps(body).encode(), head, method=method)
        try:
            with self.door.open(q, timeout=60) as r:
                return json.loads(r.read(8 << 20))
        except urllib.error.HTTPError as e:
            try:
                said = json.loads(e.read(1 << 16))
            except ValueError:
                said = {}
            said = said if isinstance(said, dict) else {}
            if e.code == 401:
                raise No(401, "NeedsKey", "needs a Soundverse API key: Soundverse refused the one this relay has", link=KEYS) from None
            if e.code == 402:
                raise No(402, "NeedsCredit", "Soundverse: " + str(said.get("message") or "the credit is used up")[:300], link=BILLING) from None
            raise No(502, str(said.get("error") or e.code), "Soundverse: " + str(said.get("message") or f"answered {e.code}")[:300], e.code in (429, 502, 503, 504))
        except (OSError, ValueError) as e:
            raise No(502, "NoAnswer", "Soundverse can't be reached just now", True) from e

    def plan(self):
        """Until when the account's monthly plan runs, in seconds since 1970; 0 = there is none. A plan's credit has a day it ends on, money paid in once has none."""
        ends = self.call("GET", "/v1/account/balance").get("base_expires_at")
        try:
            return calendar.timegm(time.strptime(str(ends)[:19], "%Y-%m-%dT%H:%M:%S")) if ends else 0
        except ValueError:
            raise No(502, "BadAnswer", "Soundverse's answer about the plan makes no sense", True) from None

    def tool(self, kind, again=False):
        """The number of the tool, looked up and never written down here."""
        if again or kind not in self.ids:
            said = self.call("GET", "/v1/tools")
            tools = said if isinstance(said, list) else next((v for v in said.values() if isinstance(v, list)), [])
            what, version, _ = KINDS[kind]
            self.ids[kind] = next((t["id"] for t in tools if isinstance(t, dict) and t.get("operation") == what and t.get("model") == version and t.get("id")), None)
        if not self.ids[kind]:
            raise No(502, "UnknownTool", f"Soundverse doesn't offer {KINDS[kind][0]} {KINDS[kind][1]} to this account")
        return self.ids[kind]

    def start(self, wish, once):
        """Costs money. The same `once` within a day never costs it twice."""
        if wish["kind"] == "effect":
            what = {"description": wish["text"], "duration_seconds": wish["seconds"]}
        elif wish["kind"] == "music":
            what = {"prompt": wish["text"], "duration_seconds": wish["seconds"], "versions": 1}
        else:
            what = {"prompt": wish["text"], "lyrics": wish["lyrics"], "versions": 1}
        for again in (False, True):
            body = {"tool_id": self.tool(wish["kind"], again), "license": self.license, "payload_json": json.dumps(what)}
            order = once if self.license == 1 else f"{once}-license-{self.license}"      # the same wish under another licence is another order
            try:
                return str(self.call("POST", "/v1/generations", body, **{"Idempotency-Key": order, "X-Soundverse-Strict-Inputs": "true"})["task_id"])
            except No as e:
                if e.error != "UnknownTool" or again:
                    raise
            except (KeyError, TypeError) as e:
                raise No(502, "BadAnswer", "Soundverse's answer makes no sense") from e

    def look(self, task):
        """None as long as it is being made, then where the sound is. No(...) when it failed."""
        said = self.call("GET", "/v1/generations/" + urllib.parse.quote(task, safe=""))
        if said.get("status") == "failed":
            raise No(502, "Failed", "Soundverse could not make it: " + str(said.get("error_message") or "no reason given")[:300])
        if said.get("status") != "completed":
            return None
        for a in (said.get("output") or {}).get("assets") or []:
            if a.get("file_id"):
                return str(a["file_id"])
        raise No(502, "BadAnswer", "Soundverse finished without a sound")

    def fetch(self, file):
        url = str(self.call("GET", "/v1/files/" + urllib.parse.quote(file, safe="") + "/url").get("url") or "")
        if not url.startswith("https://") and not (self.base.startswith("http://127.0.0.1") and url.startswith("http://127.0.0.1")):
            raise No(502, "BadAnswer", "Soundverse gave no address for the sound")
        try:
            with urllib.request.urlopen(url, timeout=120) as r:      # a link that is good for ten minutes; the key stays out of it
                data = r.read(BIGGEST + 1)
        except OSError as e:
            raise No(502, "NoAnswer", "the sound could not be fetched", True) from e
        if len(data) > BIGGEST:
            raise No(502, "TooBig", "the sound is too big")
        return data


class Pretend:
    """No Soundverse at all: a beep whose pitch depends on the wish, so that you can tell them apart."""
    wait = 0.5

    def plan(self):
        return time.time() + 86400

    def start(self, wish, once):
        return json.dumps([wish["seconds"] or 8, once, time.time()])

    def look(self, task):
        return task if time.time() - json.loads(task)[2] > self.wait else None

    def fetch(self, file):
        long, once, _ = json.loads(file)
        rate, hz = 44100, 220 * 2 ** (int(hashlib.sha256(once.encode()).hexdigest()[:4], 16) % 25 / 12)
        n, out = int(long * rate), io.BytesIO()
        with wave.open(out, "wb") as w:
            w.setnchannels(1); w.setsampwidth(2); w.setframerate(rate)
            w.writeframes(b"".join(struct.pack("<h", int(9000 * math.sin(2 * math.pi * hz * i / rate) * min(1, i / 200, (n - i) / 2000))) for i in range(n)))
        return out.getvalue()


def to_wav(data):
    """Any sound file as a 16 bit WAV file."""
    if data[:4] == b"RIFF" and data[8:12] == b"WAVE":
        return data
    tool = os.environ.get("FFMPEG") or shutil.which("ffmpeg")
    if not tool:
        raise No(500, "NoFfmpeg", "this sound isn't a WAV file, and the relay has no ffmpeg to turn it into one")
    with tempfile.TemporaryDirectory() as d:
        a, b = os.path.join(d, "in"), os.path.join(d, "out.wav")
        with open(a, "wb") as f:
            f.write(data)
        done = subprocess.run([tool, "-nostdin", "-v", "error", "-protocol_whitelist", "file", "-i", a, "-vn", "-ac", "2", "-ar", "44100", "-c:a", "pcm_s16le", b], capture_output=True, timeout=300)
        if done.returncode or not os.path.exists(b):
            raise No(502, "BadSound", "ffmpeg can't read this sound")
        with open(b, "rb") as f:
            return f.read()


def write(path, data):
    """All of it or nothing, also when the light goes out."""
    with open(path + ".new", "wb") as f:
        f.write(data)
    os.replace(path + ".new", path)


class Gate:
    """Closed until a monthly plan runs on the key. Looks again every hour, and every minute while closed: whoever pays has it open a minute later."""
    open_for, closed_for = 3600.0, 60.0

    def __init__(self, maker):
        self.maker, self.lock, self.until, self.no = maker, threading.Lock(), 0.0, None

    def look(self):
        """None = open, or else the No that says what is missing."""
        with self.lock:
            now = time.time()
            if now >= self.until:
                try:
                    ends = self.maker.plan()
                    self.no = None if ends > now else No(402, "NeedsPlan", "needs a monthly plan at Soundverse, and none runs on this relay's key", link=PLANS)
                    self.until = now + self.closed_for if self.no else min(ends, now + self.open_for)
                except No as e:
                    # A key that is missing or refused closes it. Soundverse being away for a moment changes nothing: it stays as it was.
                    if not e.later:
                        self.no = e
                    self.until = now + self.closed_for
            return self.no


class Shelf:
    """The wishes: what each one is, how far it is, and the sound once it is there. A folder of files, read again after a restart."""
    every, patience = 3.0, 900.0

    def __init__(self, maker, folder, most=10, only=None):
        self.maker, self.folder, self.most, self.only, self.gate = maker, folder, most, only, Gate(maker)
        self.lock, self.team, self.all = threading.Lock(), ThreadPoolExecutor(4), {}
        os.makedirs(folder, exist_ok=True)
        for f in sorted(os.listdir(folder)):
            if f.endswith(".json") and ID.fullmatch(f[:-5]):
                with open(os.path.join(folder, f), encoding="utf-8") as h:
                    self.all[f[:-5]] = json.load(h)
        for id, w in self.all.items():
            if w["state"] == "ready" and not os.path.exists(self.wav(id)):
                w.update(state="failed", why="its file is gone")
            elif w["state"] == "waiting":
                self.team.submit(self.work, id)      # was under way when the relay stopped

    def wav(self, id):
        return os.path.join(self.folder, id + ".wav")

    def keep(self, id):
        write(os.path.join(self.folder, id + ".json"), json.dumps(self.all[id], indent=1).encode())

    def tell(self, id):
        w = self.all[id]
        return {"id": id, "state": w["state"], **({"why": w["why"]} if w["state"] == "failed" else {})}

    def make(self, wish):
        wish = clean(wish); id, now = name_of(wish), time.time()
        def there():
            old = self.all.get(id); return old and not (old["state"] == "failed" and now - old["asked"][-1] > 600)      # a failure may be tried again, ten minutes later
        if there():
            return self.tell(id)      # what was made once stays yours, with a plan and without
        if self.only is not None and id not in self.only:
            raise No(403, "NotOnTheList", "this sound isn't on the game's list")
        no = self.gate.look()
        if no:
            raise No(no.code, no.error, str(no), link=no.link)
        with self.lock:
            old = self.all.get(id)
            if there():      # somebody else was quicker
                return self.tell(id)
            if sum(now - t < 86400 for w in self.all.values() for t in w["asked"]) >= self.most:
                raise No(402, "EnoughForToday", f"{self.most} new sounds a day is the most this relay makes")
            self.all[id] = {"wish": wish, "state": "waiting", "asked": (old["asked"] if old else []) + [now]}
            self.keep(id)
        self.team.submit(self.work, id)
        return self.tell(id)

    def look(self, id):
        if id not in self.all:
            raise No(404, "NotFound", "nobody has wished for that")
        return self.tell(id)

    def patient(self, what, *a):
        """Busy or away for a moment: again, after a longer and longer wait."""
        for n in range(7):
            try:
                return what(*a)
            except No as e:
                if not e.later or n == 6:
                    raise
                time.sleep(min(60, self.every * 2 ** n))

    def work(self, id):
        w = self.all[id]
        try:
            if "task" not in w:
                w["task"] = self.patient(self.maker.start, w["wish"], f"{id}-{len(w['asked'])}")
                self.keep(id)
            end = time.time() + self.patience
            while True:
                file = self.patient(self.maker.look, w["task"])
                if file:
                    break
                if time.time() > end:
                    raise No(504, "TooLong", "Soundverse took too long")
                time.sleep(self.every)
            write(self.wav(id), to_wav(self.patient(self.maker.fetch, file)))
            w["state"] = "ready"
        except No as e:
            w.update(state="failed", why=str(e))
        except Exception as e:
            print("relay:", id, repr(e), file=sys.stderr); w.update(state="failed", why="something broke in the relay")
        self.keep(id)


class Songs:
    """Songs and playlists out of a file of your own."""
    def __init__(self, path, folder):
        self.folder, self.lock = folder, threading.Lock()
        home = os.path.realpath(os.path.dirname(os.path.abspath(path)))
        with open(path, encoding="utf-8") as f:
            said = json.load(f)
        self.songs, self.files, self.lists = {}, {}, {}
        for s in said.get("songs", []):
            file = os.path.realpath(os.path.join(home, str(s.get("file"))))
            if not ID.fullmatch(str(s.get("id"))) or not s.get("title") or not s.get("by") or not s.get("licence"):
                sys.exit(f"{path}: a song needs id (letters, digits, - and _), title, by and licence: {s}")
            if os.path.commonpath([home, file]) != home or not os.path.isfile(file):
                sys.exit(f"{path}: {s['id']}: its file has to be in the folder of this list")
            self.songs[s["id"]] = {k: s[k] for k in ("id", "title", "by", "licence", "link", "seconds") if k in s}; self.files[s["id"]] = file
        for p in said.get("playlists", []):
            if not ID.fullmatch(str(p.get("id"))) or not p.get("title") or [s for s in p.get("songs", []) if s not in self.songs]:
                sys.exit(f"{path}: a playlist needs id, title, and songs that are in the list of songs: {p}")
            self.lists[p["id"]] = p

    @staticmethod
    def has(find, *texts):
        return all(w in " ".join(texts).lower() for w in find.lower().split())

    def find_songs(self, find):
        return {"songs": [s for s in self.songs.values() if self.has(find, s["title"], s["by"])][:100]}

    def find_lists(self, find):
        return {"playlists": [{k: p.get(k, "") for k in ("id", "title", "by")} for p in self.lists.values() if self.has(find, p["title"], p.get("by", ""))][:100]}

    def playlist(self, id):
        if id not in self.lists:
            raise No(404, "NotFound", "there is no such playlist")
        p = self.lists[id]
        return {"id": id, "title": p["title"], "by": p.get("by", ""), "songs": [self.songs[s] for s in p["songs"]]}

    def audio(self, id):
        """Where the song is as a WAV file; turned into one the first time somebody wants it."""
        if id not in self.files:
            raise No(404, "NotFound", "there is no such song")
        file = self.files[id]
        with open(file, "rb") as f:
            if f.read(4) == b"RIFF":
                return file
        out = os.path.join(self.folder, "song-" + id + ".wav")
        with self.lock:
            if not os.path.exists(out) or os.path.getmtime(out) < os.path.getmtime(file):
                with open(file, "rb") as f:
                    write(out, to_wav(f.read(BIGGEST)))
        return out


class NoSongs:
    """Soundverse has no public way yet to look through its public songs and playlists from another app. When it has, this is where it goes."""
    def no(self, *a):
        raise No(501, "NoSongs", "this relay has no songs: Soundverse doesn't open its public songs and playlists to other apps yet, and there is no --songs list")
    find_songs = find_lists = playlist = audio = no


class Door(http.server.BaseHTTPRequestHandler):
    protocol_version, server_version, sys_version = "HTTP/1.1", "relay", ""
    timeout = 60

    def log_message(self, *a):
        pass

    def answer(self, code, what):
        data = json.dumps(what).encode()
        self.send_response(code); self.send_header("Content-Type", "application/json"); self.send_header("Content-Length", str(len(data))); self.end_headers()
        self.wfile.write(data)

    def file(self, path):
        with open(path, "rb") as f:
            self.send_response(200); self.send_header("Content-Type", "audio/wav"); self.send_header("Content-Length", str(os.fstat(f.fileno()).st_size)); self.end_headers()
            shutil.copyfileobj(f, self.wfile, 1 << 18)

    def go(self, work):
        try:
            work()
        except No as e:
            if e.code >= 500 or self.command == "POST":
                self.close_connection = True
            self.answer(e.code, {"error": e.error, "message": str(e), **({"link": e.link} if e.link else {})})
        except (BrokenPipeError, ConnectionResetError, socket.timeout):
            self.close_connection = True

    def do_POST(self):
        self.go(self.post)

    def do_GET(self):
        self.go(self.get)

    def post(self):
        long = self.headers.get("Content-Length", "")
        if not long.isdigit() or int(long) > 20000:
            raise No(413, "TooBig", "a wish is short")
        data = self.rfile.read(int(long))
        if self.path != "/v1/make":
            raise No(404, "NotFound", "there is nothing here")
        if self.headers.get("Origin"):
            raise No(403, "NotFromAPage", "a web page can't wish for sounds here")      # or any page you visit could spend your money
        try:
            wish = json.loads(data)
        except ValueError:
            raise No(400, "BadWish", "that isn't JSON") from None
        self.answer(200, self.server.shelf.make(wish))

    def get(self):
        at = urllib.parse.urlsplit(self.path); part = at.path.strip("/").split("/")
        find = urllib.parse.parse_qs(at.query).get("find", [""])[0][:200]
        shelf, songs = self.server.shelf, self.server.songs
        if part[0] != "v1" or not all(ID.fullmatch(p) for p in part):
            raise No(404, "NotFound", "there is nothing here")
        if part[1:2] == ["make"] and len(part) == 3:
            self.answer(200, shelf.look(part[2]))
        elif part[1:2] == ["audio"] and len(part) == 3:
            if shelf.look(part[2])["state"] != "ready":
                raise No(404, "NotReady", "this sound isn't ready")
            self.file(shelf.wav(part[2]))
        elif part[1:] == ["unlock"]:
            no = shelf.gate.look()
            self.answer(200, {"state": "locked", "error": no.error, "why": str(no), "link": no.link} if no else {"state": "open"})
        elif part[1:] == ["songs"]:
            self.answer(200, songs.find_songs(find))
        elif part[1:] == ["playlists"]:
            self.answer(200, songs.find_lists(find))
        elif part[1:2] == ["playlists"] and len(part) == 3:
            self.answer(200, songs.playlist(part[2]))
        elif part[1:2] == ["songs"] and len(part) == 4 and part[3] == "audio":
            self.file(songs.audio(part[2]))
        else:
            raise No(404, "NotFound", "there is nothing here")


def shelf_folder(folder, license=1, pretend=False):
    """Beeps never get in among the real ones, and a sound made under one licence never passes for one made under another."""
    return os.path.join(folder, "pretend") if pretend else folder if license == 1 else os.path.join(folder, f"license-{license}")


def serve(address, port, shelf, songs):
    s = http.server.ThreadingHTTPServer((address, port), Door)
    s.daemon_threads, s.shelf, s.songs = True, shelf, songs
    return s


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument("--address", default="127.0.0.1"); a.add_argument("--port", type=int, default=8787); a.add_argument("--folder", default="sounds")
    a.add_argument("--most-a-day", type=int, default=10); a.add_argument("--license", type=int, default=1, choices=range(1, 6))
    a.add_argument("--list"); a.add_argument("--anything", action="store_true"); a.add_argument("--songs"); a.add_argument("--pretend", action="store_true"); a.add_argument("--check", action="store_true")
    o = a.parse_args()
    key = os.environ.pop("SOUNDVERSE_API_KEY", "")      # and ffmpeg doesn't get to see it either
    if not key and not o.pretend:
        print(f"locked: there is no key. The hundred built-in sounds and the ten instruments work without one. For everything else choose a monthly plan at {PLANS}, "
              f"make a key at {KEYS} and put it into SOUNDVERSE_API_KEY. To try it without: --pretend", flush=True)
    if o.check:
        if not key:
            return 1
        try:
            ends = Soundverse(key).plan()
        except No as e:
            print(f"locked: {e}" if e.link else f"not known just now: {e}", e.link); return 1
        print(time.strftime("open: a monthly plan runs until %d %B %Y", time.gmtime(ends)) if ends > time.time() else f"locked: the key works, but no monthly plan runs on it. Choose one: {PLANS}")
        return 0 if ends > time.time() else 1
    if o.address not in ("127.0.0.1", "localhost", "::1") and not o.list and not o.anything and not o.pretend:
        sys.exit("Others can reach this relay, so it needs --list: the wishes your game really has. (--anything if you mean it)")
    only = None
    if o.list:
        with open(o.list, encoding="utf-8") as f:
            only = {name_of(clean(w)) for w in json.load(f)}
    folder = shelf_folder(o.folder, o.license, o.pretend)
    shelf = Shelf(Pretend() if o.pretend else Soundverse(key, o.license) if key else NoKey(), folder, 1000 if o.pretend else o.most_a_day, only)
    s = serve(o.address, o.port, shelf, Songs(o.songs, folder) if o.songs else NoSongs())
    print(f"relay: http://{o.address}:{s.server_address[1]}  sounds in {os.path.abspath(folder)}" + ("  only pretending: beeps, no key, no money" if o.pretend else f"  at most {o.most_a_day} new sounds a day"), flush=True)
    if key and not o.pretend and o.license < 4:
        print(f"made under licence {o.license}, for building and trying. A released game needs 4, Sync: write to api@soundverse.ai before you release", flush=True)
    try:
        s.serve_forever()
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    sys.exit(main())
