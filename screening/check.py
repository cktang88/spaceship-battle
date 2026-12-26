"""Exercise the assembled screening room against the local MP4s in Chromium.

The browser stays offline. Playwright fulfils the player's byte-range requests
from disk. This also works on machines where Chromium blocks file: navigation.
"""
import argparse
from pathlib import Path
import re
import shutil
from urllib.parse import urlsplit

from playwright.sync_api import sync_playwright

ORIGIN = "https://screening.invalid/"


def verify(page, player, snapshots, checkout=False):
    errors = []
    missing = set()
    streams = set()
    page.on("pageerror", lambda error: errors.append(str(error)))

    def serve(route):
        request = route.request
        name = urlsplit(request.url).path.lstrip("/")
        if not request.url.startswith(ORIGIN) or "/" in name:
            errors.append("Unexpected request " + request.url[:100])
            return route.abort()
        if name == player.name:
            return route.fulfill(body=player.read_bytes(), content_type="text/html; charset=utf-8")
        path = player.parent / name
        if name in missing or path.suffix != ".mp4" or not path.is_file():
            return route.fulfill(status=404, body="Missing")
        size = path.stat().st_size
        match = re.fullmatch(r"bytes=(\d+)-(\d*)", request.headers.get("range", "bytes=0-"))
        if not match or int(match[1]) >= size:
            return route.fulfill(status=416, headers={"Content-Range": f"bytes */{size}"})
        start = int(match[1])
        end = min(size - 1, int(match[2] or size - 1), start + 524287)
        with path.open("rb") as src:
            src.seek(start)
            data = src.read(end - start + 1)
        streams.add(name)
        return route.fulfill(status=206, body=data, headers={
            "Content-Type": "video/mp4", "Accept-Ranges": "bytes",
            "Content-Range": f"bytes {start}-{end}/{size}", "Content-Length": str(len(data)),
        })

    page.route("**/*", serve)
    page.goto(ORIGIN + player.name, wait_until="domcontentloaded")
    page.evaluate("document.fonts.ready")
    pack = page.evaluate("JSON.parse(document.getElementById('pack').textContent)")
    fps, count = pack["fps"], pack["count"]
    files = pack["files"]
    masters = {files["print"], files["neutral"]}
    if checkout:
        missing.update(masters)
    print_file = files["review" if checkout else "print"]
    print_name = "Review" if checkout else "Print"

    def picture(frame, edition, words=False):
        page.wait_for_function("""([target, fps]) => {
          const f = document.querySelector('#film')
          return !document.querySelector('#failure').hidden ||
            (f.paused && !f.seeking && f.readyState >= 2 &&
             Math.floor(f.currentTime * fps) === target &&
             +document.querySelector('#scrub').value === target)
        }""", arg=[frame, fps])
        assert page.locator("#failure").is_hidden(), page.locator("#trouble").text_content()
        assert page.locator("#" + edition).get_attribute("aria-pressed") == "true"
        if edition == "print":
            assert page.locator("#print").text_content() == print_name
            assert page.locator("#film").evaluate("f => f.currentSrc").endswith("/" + print_file)
            assert page.locator("#film").get_attribute("aria-label") == "TARE · " + print_name
            assert print_name in page.locator("#details").text_content()
        assert page.locator("#film").evaluate("""f =>
           Array.from(f.textTracks).every(track => track.mode !== 'showing')""")
        assert page.locator("#subs").evaluate("s => !s.hidden") == words
        shot = next(s for s in reversed(pack["shots"]) if s["start"] <= frame)
        expected = f"#{shot['slug']}:{frame - shot['start']}"
        assert page.locator("#inspect").get_attribute("href").endswith(expected)
        print(edition, frame, expected)

    def capture(name):
        if snapshots:
            page.screenshot(path=snapshots / f"{name}.jpg", quality=86)

    def viewport(w, h):
        page.set_viewport_size({"width": w, "height": h})
        assert page.evaluate("""() => ['keys','editions','view','clock','stage'].every(id => {
            const r = document.getElementById(id).getBoundingClientRect()
            return r.left >= 0 && r.right <= innerWidth && r.top >= 0 && r.bottom <= innerHeight
        })"""), (w, h)

    loc = page.locator
    key = page.keyboard.press
    assert not streams, "An MP4 loaded before the viewer chose a film"
    assert loc("#print").text_content() == "Film"
    capture("cover")
    # Test the initial Play film gesture before opening any other media.
    loc("#start").click()
    page.wait_for_function("""() => {
        const f = document.querySelector('#film')
        return !document.querySelector('#failure').hidden ||
          (!f.paused && f.readyState >= 2 && f.currentTime > 0.2)
    }""")
    assert loc("#failure").is_hidden(), loc("#trouble").text_content()
    key("k")
    key("Home")
    picture(0, "print")
    assert streams == {print_file}
    print("Initial play", print_file)
    loc("#clips").click()
    for i, clip in enumerate(pack["clips"]):
        loc("#selection button").nth(i).click()
        page.wait_for_function("""duration => {
           const f = document.querySelector('#clip')
           return f.duration === duration && !f.paused && f.currentTime > 0.25
        }""", arg=clip["frames"] / fps)
        loc("#clip").evaluate("f => f.pause()")
        capture("clip-" + clip["name"])
        print("Played", clip["file"])
    key("Escape")
    page.wait_for_function("() => !document.querySelector('#clip').hasAttribute('src')")
    picture(0, "print")

    loc("#index").click()
    for tab in ["chapters", "shots", "records"]:
        loc("#" + tab).click()
        assert loc("#rows button").count() == len(pack[tab])
    key("Escape")
    key("Home")
    picture(0, "print")
    loc("#clock").click()
    key(".")
    picture(1, "print")
    key(",")
    picture(0, "print")
    loc("#index").click()
    loc("#records").click()
    loc("#rows button").first.click()
    cue = pack["records"][0]
    f = cue["legible"]
    picture(f, "print")
    assert loc("#speech").text_content() == "\n".join(cue["lines"])
    capture("print")
    key("2")
    if checkout:
        loc("#failure").wait_for()
        assert files["neutral"] in loc("#trouble").text_content()
        key("1")
        picture(f, "print")
    else:
        picture(f, "neutral")
        key("v")
        picture(f, "neutral", True)
        capture("neutral")
    key("f")
    page.wait_for_function("() => document.documentElement.classList.contains('theatre')")
    capture("theatre")
    key("f")
    page.wait_for_function("() => !document.documentElement.classList.contains('theatre')")
    key("m")
    assert loc("#film").evaluate("f => f.muted")
    key("m")
    assert loc("#film").evaluate("f => !f.muted")
    for w, h in [(320, 568), (390, 844), (480, 320), (568, 320), (844, 390),
                 (1024, 560), (1366, 720), (1920, 1080)]:
        viewport(w, h)
        if w <= 390:
            assert loc("#speech").evaluate("""(node, records) => {
              const orig = node.textContent
              const fits = records.every(record => {
                node.textContent = record.lines.join('\\n')
                return node.scrollHeight <= node.clientHeight &&
                  node.scrollWidth <= node.clientWidth
              })
              node.textContent = orig
              return fits
            }""", pack["records"]), "Clipped port record on phone"
        if w < 570:
            capture(f"{'review' if checkout else 'neutral'}-{w}")
    viewport(1280, 720)
    key("3")
    picture(f, "layout")
    key("1")
    picture(f, "print")
    key("3")
    key(".")
    picture(f - f % 3 + 3, "layout")
    key(",")
    picture(f - f % 3, "layout")
    loc("#index").click()
    loc("#shots").click()
    target = next(i for i, s in enumerate(pack["shots"]) if s["slug"] == "18")
    loc("#rows button").nth(target).click()
    shot = pack["shots"][target]
    picture(shot["start"], "layout")
    capture("layout")
    if not checkout:
        key("2")
        picture(shot["start"], "neutral")
    key("1")
    picture(shot["start"], "print")
    capture("outrider")
    key("]")
    picture(pack["shots"][target + 1]["start"], "print")
    key("[")
    picture(shot["start"], "print")
    key("k")
    page.wait_for_function("""t => {
      const f = document.querySelector('#film')
      return !f.paused && f.currentTime > t + .35
    }""", arg=shot["start"] / fps)
    loc("#clips").click()
    assert loc("#film").evaluate("f => f.paused")
    loc("#close").click()
    page.wait_for_function("() => !document.querySelector('#film').paused")
    key("k")
    page.wait_for_function("""fps => {
       const f = document.querySelector('#film')
       return f.paused && !f.seeking && Math.floor(f.currentTime * fps) ===
        +document.querySelector('#scrub').value
    }""", arg=fps)
    f = int(loc("#scrub").input_value())
    other = "layout" if checkout else "neutral"
    key("3" if checkout else "2")
    picture(f, other)
    key("End")
    picture(count - 1, other)
    key("1")
    picture(count - 1, "print")
    key("Home")
    loc("#index").click()
    loc("#rows button").nth(1).click()
    picture(pack["chapters"][1]["start"], "print")
    loc("#studies").click()
    with page.expect_download() as saved:
        loc("#files a").last.click()
    text = saved.value.path().read_bytes()
    srt = Path(__file__).resolve().parents[1] / "movie/subtitles/Port-records.en.srt"
    assert text == srt.read_bytes()
    key("Escape")
    print("Subtitle file matches", srt.name)

    # Retrieving a missing edition must be reversible. The launcher cannot
    # silently substitute an excerpt or another cut with the same duration.
    missing.add(pack["files"]["layout"])
    opening = pack["clips"][0]["file"]
    missing.add(opening)
    page.reload(wait_until="domcontentloaded")
    loc("#clips").click()
    loc("#clipError").wait_for()
    loc("#clipPick").set_input_files(player.parent / opening)
    page.wait_for_function("() => document.querySelector('#clip').currentTime > 0.1")
    key("Escape")
    page.wait_for_function("() => !document.querySelector('#clip').hasAttribute('src')")
    loc("#layout").click()
    loc("#start").click()
    loc("#failure").wait_for()
    loc("#pick").set_input_files(player.parent / pack["clips"][1]["file"])
    loc("#trouble").filter(has_text="different running time").wait_for()
    loc("#pick").set_input_files(player.parent / pack["files"]["layout"])
    picture(0, "layout")
    assert not errors, errors
    expected = {print_file, files["layout"], *(clip["file"] for clip in pack["clips"])}
    if not checkout:
        expected.add(files["neutral"])
    assert streams == expected, streams
    print(print_name, "playback, comparison, index, text, keyboard, phone layouts and recovery passed.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--player", type=Path, default=Path("movie/Screening.html"))
    parser.add_argument("--chromium", default=shutil.which("chromium"))
    parser.add_argument("--snapshots", type=Path)
    parser.add_argument("--checkout", action="store_true",
                        help="Hide both optional masters to test the four-file public checkout")
    args = parser.parse_args()
    if args.snapshots:
        args.snapshots.mkdir(parents=True, exist_ok=True)
    with sync_playwright() as playwright:
        browser = playwright.chromium.launch(
            executable_path=args.chromium, headless=True,
            args=["--disable-background-networking", "--disable-component-update",
                  "--disable-webgl", "--num-raster-threads=1"])
        try:
            page = browser.new_page(offline=True, reduced_motion="reduce",
                                    viewport={"width": 1280, "height": 720})
            page.set_default_timeout(120000)
            player = args.player.resolve()
            checkout = args.checkout or not all((player.parent / name).is_file()
                                                 for name in ("TARE.mp4", "TARE-Neutral.mp4"))
            verify(page, player, args.snapshots, checkout)
        finally:
            browser.close()


if __name__ == "__main__":
    main()
