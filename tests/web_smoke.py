"""Optional browser checks. Pass the directory containing OpenFireFlower/."""
import argparse
import functools
import http.server
import math
import threading
from pathlib import Path

from playwright.sync_api import sync_playwright


def exercise(browser, url):
    page = browser.new_page(has_touch=True, device_scale_factor=2,
                            viewport={"width": 600, "height": 400})
    errors = []
    page.on("pageerror", lambda error: errors.append(str(error)))
    page.set_default_timeout(15000)
    # Observe the real WebGL calls without depending on minified Wasm symbols.
    page.add_init_script("""
        window.framesDrawn = 0;
        window.pictures = new Set();
        const proto = WebGL2RenderingContext.prototype;
        const original = proto.drawArraysInstanced;
        proto.drawArraysInstanced = function(...args) {
            ++window.framesDrawn;
            original.apply(this, args);
            if (pictures.size < 2) {
                const w = this.drawingBufferWidth, h = this.drawingBufferHeight;
                const pixels = new Uint8Array(w*h*4);
                this.readPixels(0, 0, w, h, this.RGBA, this.UNSIGNED_BYTE, pixels);
                let hash = 0;
                for (let i = 0; i < pixels.length; i += 4)
                    hash = (Math.imul(hash, 31) + pixels[i] + pixels[i+1] + pixels[i+2]) | 0;
                if (hash) pictures.add(hash);
            }
        };
    """)
    page.goto(url)
    page.wait_for_selector("nav")
    page.wait_for_function("sky.width === 1200 && sky.height === 800")
    page.keyboard.press("1")
    page.wait_for_function("framesDrawn > 4 && pictures.size === 2")
    page.keyboard.press("Space")
    page.wait_for_selector('[aria-label="Resume"]')
    page.locator("#camera").tap()
    assert page.locator("#camera").get_attribute("aria-pressed") == "true"
    page.locator("#play").tap()
    page.locator("#full").tap()
    page.wait_for_function("!!document.fullscreenElement")
    page.keyboard.press("f")
    page.wait_for_function("!document.fullscreenElement")
    page.set_viewport_size({"width": 350, "height": 610})
    page.wait_for_function("sky.width === 700 && sky.height === 1220")

    def moving():
        count = page.evaluate("framesDrawn")
        page.wait_for_function("n => framesDrawn > n + 3", arg=count)

    moving()
    page.evaluate("""() => {
        pictures.clear();
        window.loss = sky.getContext('webgl2').getExtension('WEBGL_lose_context');
        loss.loseContext();
    }""")
    page.wait_for_selector("#status")
    page.evaluate("loss.restoreContext()")
    page.wait_for_selector("#status", state="hidden")
    moving()
    page.wait_for_function("pictures.size === 2")
    # Headless tabs can all report visible. Exercise both visibility branches.
    page.evaluate("""() => {
        Object.defineProperty(document, 'hidden', {value:true, configurable:true});
        document.dispatchEvent(new Event('visibilitychange'));
    }""")
    count = page.evaluate("framesDrawn")
    page.wait_for_timeout(350)
    assert page.evaluate("framesDrawn") == count
    page.evaluate("""() => {
        delete document.hidden;
        document.dispatchEvent(new Event('visibilitychange'));
    }""")
    moving()
    session = page.context.new_cdp_session(page)
    page.evaluate("window.frozen = false; document.onfreeze = () => window.frozen = true")
    session.send("Page.setWebLifecycleState", {"state": "frozen"})
    page.wait_for_timeout(350)
    session.send("Page.setWebLifecycleState", {"state": "active"})
    assert page.evaluate("window.frozen")
    moving()
    assert not errors, errors
    page.close()


def profile(browser, url):
    page=browser.new_page(viewport={"width": 1920, "height": 1080})
    page.add_init_script("""
    let start,last;
    window.samples=[];
    const raf=window.requestAnimationFrame.bind(window);
    window.requestAnimationFrame=cb=>raf(t=>{
      let a=performance.now(); cb(t);
      start ??= a;
      if(a-start>=10000 && a-start<70000) samples.push([a-last,performance.now()-a]);
      last=a;
    });
    """)
    page.goto(url)
    page.wait_for_selector("nav")
    page.wait_for_timeout(72000)
    print(browser.version, page.evaluate("[sky.width, sky.height]"))
    rows = page.evaluate("samples")
    assert rows, "No animation callbacks recorded"
    for label, values in zip(("interval", "callback"), zip(*rows)):
        ordered = sorted(values)
        print(label, len(rows), "median/p95/p99 ms",
              [ordered[math.ceil(p * len(rows)) - 1] for p in (.5, .95, .99)])
    page.close()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("build", type=Path)
    parser.add_argument("--chrome", type=Path)
    parser.add_argument("--profile", action="store_true")
    args = parser.parse_args()
    handler = functools.partial(http.server.SimpleHTTPRequestHandler, directory=str(args.build))
    with http.server.ThreadingHTTPServer(("127.0.0.1", 0), handler) as server, sync_playwright() as pw:
        threading.Thread(target=server.serve_forever, daemon=True).start()
        url = f"http://127.0.0.1:{server.server_port}/OpenFireFlower/"
        chrome = str(args.chrome.resolve()) if args.chrome else None
        browser = pw.chromium.launch(executable_path=chrome, args=["--enable-unsafe-swiftshader"])
        if args.profile:
            profile(browser, url)
            browser.close()
            server.shutdown()
            return
        exercise(browser, url)
        browser.close()
        browser = pw.chromium.launch(executable_path=chrome, args=["--disable-webgl"])
        page = browser.new_page()
        page.goto(url)
        page.get_by_text("OpenFireFlower needs WebGL 2").wait_for(timeout=10000)
        browser.close()
        server.shutdown()
    print("WebGL playback, controls, lifecycle, restoration and fallback passed")


if __name__ == "__main__":
    main()
