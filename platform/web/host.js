'use strict';

(async () => {
    const get = id => document.getElementById(id);
    const canvas = get('sky');
    const status = get('status');
    const controls = document.querySelector('nav');
    const play = get('play'), camera = get('camera'), full = get('full'), scene = get('scene');
    const unsupported = 'OpenFireFlower needs WebGL 2. Enable hardware acceleration or try a browser and device with WebGL 2 support.';
    if (!window.WebAssembly || !window.WebGL2RenderingContext) {
        status.textContent = !window.WebAssembly ? 'This browser needs WebAssembly support to play OpenFireFlower.' : unsupported;
        return;
    }

    const player = await createPlayer({canvas});
    if (!player._initialize()) {
        status.textContent = unsupported;
        return;
    }

    let ghosts = true, paused = false, held = false, lost = false;
    let previous = null, request = 0, timer;
    function reveal() {
        document.body.classList.remove('quiet');
        clearTimeout(timer);
        timer = setTimeout(() => {
            if (!paused && !lost && !controls.querySelector(':focus-visible'))
                document.body.classList.add('quiet');
        }, 3500);
    }

    function suspend() {
        cancelAnimationFrame(request);
        request = 0;
        previous = null;
    }
    function schedule() {
        if (!request && !document.hidden && !lost)
            request = requestAnimationFrame(draw);
    }
    function draw(now) {
        request = 0;
        if (document.hidden || lost) return;
        const width = Math.max(1, Math.round(canvas.clientWidth * devicePixelRatio));
        const height = Math.max(1, Math.round(canvas.clientHeight * devicePixelRatio));
        if (canvas.width !== width) canvas.width = width;
        if (canvas.height !== height) canvas.height = height;
        const seconds = previous === null || paused ? 0 : (now - previous) / 1000;
        previous = now;
        player._frame(seconds, width, height, held, ghosts);
        if (!paused) schedule();
    }

    canvas.addEventListener('webglcontextlost', event => {
        event.preventDefault();
        lost = true;
        suspend();
        player._release_graphics();
        status.textContent = 'Graphics interrupted. Waiting for WebGL to recover…';
        status.hidden = false;
    });
    canvas.addEventListener('webglcontextrestored', () => {
        if (!player._initialize()) {
            status.textContent = 'Graphics could not restart. Reload this page to try again.';
            return;
        }
        lost = false;
        status.hidden = true;
        schedule();
    });
    document.addEventListener('visibilitychange', () => document.hidden ? suspend() : schedule());
    document.addEventListener('freeze', suspend);
    document.addEventListener('resume', schedule);
    window.addEventListener('pagehide', suspend);
    window.addEventListener('pageshow', schedule);
    window.addEventListener('resize', schedule);

    function pause(value) {
        paused = value;
        const label = paused ? 'Resume' : 'Pause';
        play.setAttribute('aria-label', label);
        play.title = label + ' (Space)';
        play.querySelector('path').setAttribute('d', paused ? 'M8 5L19 12L8 19Z' : 'M8 5v14M16 5v14');
        suspend();
        schedule();
        reveal();
    }
    function hold(value) {
        held = value;
        camera.setAttribute('aria-pressed', String(held));
    }
    function restart() {
        player._restart(scene.selectedIndex);
        hold(false);
        pause(false);
    }
    play.onclick = () => pause(!paused);
    camera.onclick = () => hold(!held);
    scene.onchange = get('replay').onclick = restart;
    full.hidden = !document.fullscreenEnabled;
    full.onclick = async () => {
        try {
            if (document.fullscreenElement) await document.exitFullscreen();
            else await document.documentElement.requestFullscreen();
        } catch (error) {
            console.warn('Fullscreen unavailable', error);
        }
    };
    document.addEventListener('fullscreenchange', () => {
        full.setAttribute('aria-pressed', String(!!document.fullscreenElement));
        schedule();
    });
    document.addEventListener('keydown', event => {
        if (event.altKey || event.ctrlKey || event.metaKey || event.repeat) return;
        reveal();
        if (event.target === scene || (event.key === ' ' && event.target.matches('button'))) return;
        switch (event.key.toLowerCase()) {
        case ' ': pause(!paused); break;
        case 'c': hold(!held); break;
        case 'g': ghosts = !ghosts; schedule(); break;
        case 'l': player._toggle_low(); hold(false); pause(false); break;
        case 'r': restart(); break;
        case 'f': if (!full.hidden) full.click(); break;
        default:
            if (!/^[0-6]$/.test(event.key)) return;
            scene.selectedIndex = Number(event.key);
            restart();
        }
        event.preventDefault();
    });
    document.addEventListener('pointermove', reveal);
    document.addEventListener('pointerdown', reveal);
    controls.addEventListener('focusin', reveal);
    controls.addEventListener('focusout', reveal);
    status.hidden = true;
    controls.hidden = false;
    reveal();
    schedule();
})().catch(error => {
    console.error(error);
    document.getElementById('status').textContent =
        'OpenFireFlower could not load. Serve all files together over HTTP or HTTPS and reload.';
});
