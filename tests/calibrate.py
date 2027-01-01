"""Compare deterministic desktop and WebGL frames without capturing page controls."""
import argparse
import base64
import functools
import http.server
import io
import subprocess
import tempfile
import threading
from pathlib import Path

import numpy as np
from PIL import Image
from playwright.sync_api import sync_playwright

SIZES = [(640, 480), (960, 540), (540, 960)]
# Scene, tick, Low, ghosts
CASES = [(scene, tick, 0, 1) for scene, tick in [
    (0, 300), (1, 149), (1, 150), (1, 168), (1, 174), (2, 190),
    (3, 190), (4, 190), (5, 120), (5, 240), (5, 243), (5, 246), (6, 100)
]] + [(1, tick, 0, 0) for tick in (150, 168, 174)] + [(1, 150, 1, 0), (1, 150, 1, 1)]


def compare(args, page, folder):
    requests = [size + case for size in SIZES for case in CASES]
    commands = ''.join(' '.join(map(str, row)) + '\n' for row in requests)
    subprocess.run([args.capture.resolve()], input=commands, text=True,
                   cwd=folder, check=True, stdout=subprocess.DEVNULL)
    # Drive the real module in fixed steps instead of the page's wall-clock loop.
    page.route('**/host.js', lambda route: route.fulfill(body='', content_type='text/javascript'))
    page.goto(args.url)
    page.evaluate("""async () => {
        window.mod = await createPlayer({canvas: sky});
        if (!mod._initialize()) throw Error('WebGL initialization failed');
        window.low = 0;
    }""")
    print('width,height,scene,tick,low,ghosts,desktop_sum,web_sum,desktop_clipped,web_clipped,mae,max_delta')
    reference = {}
    for index, row in enumerate(requests):
        w, h, scene, tick, low, ghosts = row
        data = page.evaluate("""([w,h,scene,tick,low,ghosts]) => {
            sky.width = w;
            sky.height = h;
            if (window.low !== low) mod._toggle_low();
            window.low = low;
            mod._restart(scene);
            while (tick > 6) {
                mod._frame(0.1,1,1,0,ghosts);
                tick -= 6;
            }
            mod._frame(tick/60,w,h,0,ghosts);
            return sky.toDataURL();
        }""", row)
        png = base64.b64decode(data.split(',')[1])
        web = np.array(Image.open(io.BytesIO(png)).convert('RGB'))
        raw = np.fromfile(folder / f'{index}.rgba', dtype=np.uint8)
        desktop = raw.reshape(h, w, 4)[::-1, :, :3]
        delta = np.abs(desktop.astype(np.int16) - web)
        print(*row, desktop.sum(), web.sum(), (desktop == 255).any(2).sum(),
              (web == 255).any(2).sum(), f'{delta.mean():.6f}', delta.max(), sep=',', flush=True)
        if args.output:
            name = '-'.join(map(str, row))
            Image.fromarray(desktop).save(args.output / f'{name}-desktop.png')
            (args.output / f'{name}-web.png').write_bytes(png)
        if not desktop.any() or not web.any():
            raise RuntimeError(f"Black frame at {row}")
        if scene == 1 and tick >= 150:
            key = (w, tick, low)
            if key not in reference:
                reference[key] = desktop, web
            else:
                for original, current in zip(reference.pop(key), (desktop, web)):
                    expected_change = not low and tick < 174
                    if np.array_equal(original, current) == expected_change:
                        raise RuntimeError(f"Unexpected ghost contribution at {row}")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('capture', type=Path)
    parser.add_argument('build', type=Path)
    parser.add_argument('--chrome', type=Path)
    parser.add_argument('--output', type=Path)
    args = parser.parse_args()
    if args.output:
        args.output.mkdir(parents=True, exist_ok=True)
    handler = functools.partial(http.server.SimpleHTTPRequestHandler, directory=str(args.build))
    with http.server.ThreadingHTTPServer(('127.0.0.1', 0), handler) as server, sync_playwright() as pw:
        threading.Thread(target=server.serve_forever, daemon=True).start()
        args.url = f'http://127.0.0.1:{server.server_port}/OpenFireFlower/'
        browser = pw.chromium.launch(executable_path=str(args.chrome.resolve()) if args.chrome else None,
                                     args=['--enable-unsafe-swiftshader'])
        with tempfile.TemporaryDirectory() as tmp:
            compare(args, browser.new_page(), Path(tmp))
        browser.close()
        server.shutdown()


if __name__ == '__main__':
    main()
