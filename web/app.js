/* web/app.js — Thin Web-Native 320x200 VGA Canvas Host for Colonization C99 WASM.
 * Mounts the user's 1994 Colonization assets into Emscripten's in-memory FS,
 * loads the selected C99 WASM build (Vanilla / Bug Fixes / Full Automation),
 * blits the 320x200 VGA framebuffer to <canvas>, and forwards input events.
 */
(function () {
  'use strict';

  const PATCHES = {
    null: {
      name: 'Vanilla',
      wasm: 'dist/colonize_null.js',
      bps: null,
      note: 'Original 1994 rules and limits. Unmodified stock behavior.'
    },
    minimal: {
      name: 'Bug Fixes',
      wasm: 'dist/colonize_minimal.js',
      bps: 'patches/minimal.bps',
      note: '8 verified 1994 bug fixes only. Zero balance or automation changes.'
    },
    full: {
      name: 'Full Automation',
      wasm: 'dist/colonize_full.js',
      bps: 'patches/full.bps',
      note: 'Bug fixes, Colony Automation Menu (g), Auto-Wire Trade Routes (t), 200/400/600 warehouses.'
    }
  };

  const REQUIRED_ASSETS = ['VICEROY.PAL', 'TERRAIN.SS', 'ICONS.SS'];

  let selectedPatch = 'full';
  let uploadedFiles = new Map(); // UPPERCASE_NAME -> Uint8Array
  let stockExeBytes = null;
  let wasmMod = null;
  let rafId = null;
  let lastTick = 0;

  const $ = (id) => document.getElementById(id);
  const DEFAULT_TIP = 'Hover any hotkey above to see what it does, click a colony on the map, or press <b>g</b> for the Automation Menu.';

  function setError(msg) {
    $('gateMsg').textContent = msg || '';
  }

  function hasRequiredAssets() {
    return REQUIRED_ASSETS.every((k) => uploadedFiles.has(k));
  }

  function updateGateButtons() {
    $('btnPlayNative').disabled = !hasRequiredAssets();
    $('btnDownloadDos').disabled = !stockExeBytes;
  }

  function baseNameUpper(path) {
    const clean = path.replace(/\\/g, '/').split('/').pop() || '';
    return clean.toUpperCase();
  }

  function ingestEntry(rawName, bytes) {
    const up = baseNameUpper(rawName);
    if (!up) return;
    if (up === 'VICEROY.EXE') {
      stockExeBytes = bytes;
    }
    if (/\.(PAL|SS|PIK|FF|TXT|EXE)$/.test(up)) {
      uploadedFiles.set(up, bytes);
    }
  }

  async function handleFileList(fileList) {
    setError('');
    if (!fileList || !fileList.length) return;
    uploadedFiles = new Map();
    stockExeBytes = null;

    const files = Array.from(fileList);
    if (files.length === 1 && files[0].name.toLowerCase().endsWith('.zip')) {
      try {
        const zipBytes = new Uint8Array(await files[0].arrayBuffer());
        const entries = await window.ColonizeZip.readZip(zipBytes);
        for (const e of entries) ingestEntry(e.name, e.data);
      } catch (err) {
        setError('Could not read ZIP: ' + err.message);
        return;
      }
    } else {
      for (const f of files) {
        const buf = new Uint8Array(await f.arrayBuffer());
        ingestEntry(f.webkitRelativePath || f.name, buf);
      }
    }

    const dz = $('dropzone');
    if (hasRequiredAssets()) {
      dz.classList.add('loaded');
      $('dropTitle').textContent = `Loaded ${uploadedFiles.size} Colonization asset files`;
      $('dropHint').textContent = stockExeBytes
        ? 'Ready for Native WebAssembly & DOS EXE patching.'
        : 'Ready for Native WebAssembly (drop VICEROY.EXE to also enable DOS EXE download).';
    } else if (stockExeBytes) {
      dz.classList.add('loaded');
      $('dropTitle').textContent = `Loaded VICEROY.EXE (${stockExeBytes.length.toLocaleString()} bytes)`;
      $('dropHint').textContent = 'Ready to download patched DOS EXE. Upload the full game folder/ZIP to play in WebAssembly.';
    } else {
      dz.classList.remove('loaded');
      setError('Missing Colonization assets (need VICEROY.PAL, TERRAIN.SS, ICONS.SS).');
    }
    updateGateButtons();
  }

  function loadScriptOnce(src) {
    return new Promise((resolve, reject) => {
      const s = document.createElement('script');
      s.src = src + '?v=' + Date.now();
      s.onload = () => resolve();
      s.onerror = () => reject(new Error('Failed to load ' + src));
      document.head.appendChild(s);
    });
  }

  function blitCanvas() {
    if (!wasmMod) return;
    const ptr = wasmMod._web_get_rgba_ptr();
    const canvas = $('vgaCanvas');
    const ctx = canvas.getContext('2d');
    const view = new Uint8ClampedArray(wasmMod.HEAPU8.buffer, ptr, 320 * 200 * 4);
    const img = new ImageData(view, 320, 200);
    ctx.putImageData(img, 0, 0);
  }

  function startRenderLoop() {
    if (rafId) cancelAnimationFrame(rafId);
    lastTick = performance.now();
    const frame = (now) => {
      if (!wasmMod) return;
      if (now - lastTick >= 66) { // ~15 Hz authentic cursor blink / tick
        wasmMod._web_tick();
        blitCanvas();
        lastTick = now;
      }
      rafId = requestAnimationFrame(frame);
    };
    rafId = requestAnimationFrame(frame);
  }

  async function launchNativeWasm() {
    if (!hasRequiredAssets()) {
      setError('Please upload your Colonization game folder or ZIP first.');
      return;
    }
    const cfg = PATCHES[selectedPatch];
    setError('Loading Web-Native C99 engine...');

    try {
      await loadScriptOnce(cfg.wasm);
      const factory = window.CreateColonizeModule;
      if (!factory) throw new Error('WASM module factory not found');

      wasmMod = await factory({
        locateFile: (p) => 'dist/' + p
      });

      try { wasmMod.FS.mkdir('/game'); } catch (_) {}
      for (const [name, data] of uploadedFiles.entries()) {
        wasmMod.FS.writeFile('/game/' + name, data);
      }

      const rc = wasmMod.ccall('web_init', 'number', ['string'], ['/game']);
      if (rc !== 0) {
        throw new Error('Native engine failed to load assets (rc=' + rc + ')');
      }

      setError('');
      $('activePatchLabel').textContent = cfg.name;
      $('uploadGate').classList.add('hidden');
      $('gameShell').classList.remove('hidden');
      blitCanvas();
      startRenderLoop();
      $('vgaCanvas').focus();
    } catch (err) {
      setError('Launch failed: ' + err.message);
    }
  }

  async function downloadPatchedExe() {
    if (!stockExeBytes) return;
    const cfg = PATCHES[selectedPatch];
    try {
      let outBytes = stockExeBytes;
      if (cfg.bps) {
        const resp = await fetch(cfg.bps);
        if (!resp.ok) throw new Error('Failed to fetch ' + cfg.bps);
        const patchBytes = new Uint8Array(await resp.arrayBuffer());
        outBytes = window.ColonizeBPS.applyBPS(stockExeBytes, patchBytes);
      }
      const blob = new Blob([outBytes], { type: 'application/octet-stream' });
      const url = URL.createObjectURL(blob);
      const a = document.createElement('a');
      a.href = url;
      a.download = selectedPatch === 'null' ? 'VICEROY_VANILLA.EXE' : `VICEROY_${selectedPatch.toUpperCase()}.EXE`;
      a.click();
      setTimeout(() => URL.revokeObjectURL(url), 4000);
    } catch (err) {
      setError('Patch error: ' + err.message);
    }
  }

  function canvasCoords(ev) {
    const canvas = $('vgaCanvas');
    const r = canvas.getBoundingClientRect();
    const x = Math.floor(((ev.clientX - r.left) / r.width) * 320);
    const y = Math.floor(((ev.clientY - r.top) / r.height) * 200);
    return { x: Math.max(0, Math.min(319, x)), y: Math.max(0, Math.min(199, y)) };
  }

  function initUI() {
    // Patch selector
    document.querySelectorAll('.seg-btn').forEach((btn) => {
      btn.addEventListener('click', () => {
        selectedPatch = btn.dataset.patch;
        document.querySelectorAll('.seg-btn').forEach((b) => b.classList.toggle('selected', b === btn));
        $('patchNote').textContent = PATCHES[selectedPatch].note;
      });
    });

    // File & folder pickers
    $('btnPickFolder').addEventListener('click', () => $('folderInput').click());
    $('btnPickFile').addEventListener('click', () => $('fileInput').click());
    $('folderInput').addEventListener('change', (e) => handleFileList(e.target.files));
    $('fileInput').addEventListener('change', (e) => handleFileList(e.target.files));

    // Drag & drop
    const dz = $('dropzone');
    dz.addEventListener('dragover', (e) => { e.preventDefault(); dz.classList.add('dragover'); });
    dz.addEventListener('dragleave', () => dz.classList.remove('dragover'));
    dz.addEventListener('drop', (e) => {
      e.preventDefault();
      dz.classList.remove('dragover');
      handleFileList(e.dataTransfer.files);
    });

    $('btnPlayNative').addEventListener('click', launchNativeWasm);
    $('btnDownloadDos').addEventListener('click', downloadPatchedExe);
    $('btnDownloadDosLive').addEventListener('click', downloadPatchedExe);
    $('btnBackToGate').addEventListener('click', () => {
      if (rafId) { cancelAnimationFrame(rafId); rafId = null; }
      wasmMod = null;
      $('gameShell').classList.add('hidden');
      $('uploadGate').classList.remove('hidden');
    });

    // Canvas mouse + keyboard
    const canvas = $('vgaCanvas');
    canvas.addEventListener('mousemove', (ev) => {
      if (!wasmMod) return;
      const p = canvasCoords(ev);
      wasmMod._web_mouse_move(p.x, p.y);
      blitCanvas();
    });
    canvas.addEventListener('mousedown', (ev) => {
      if (!wasmMod) return;
      canvas.focus();
      const p = canvasCoords(ev);
      wasmMod._web_mouse_down(p.x, p.y, ev.button);
      blitCanvas();
    });
    window.addEventListener('keydown', (ev) => {
      if (!wasmMod || $('gameShell').classList.contains('hidden')) return;
      let code = 0;
      if (ev.key === 'Escape') code = 27;
      else if (ev.key === 'Enter') code = 13;
      else if (ev.key === ' ') code = 32;
      else if (ev.key === 'ArrowLeft') code = 37;
      else if (ev.key === 'ArrowUp') code = 38;
      else if (ev.key === 'ArrowRight') code = 39;
      else if (ev.key === 'ArrowDown') code = 40;
      else if (ev.key.length === 1) code = ev.key.charCodeAt(0);
      if (code) {
        ev.preventDefault();
        wasmMod._web_key_down(code);
        blitCanvas();
      }
    });

    // Hover tooltips + clickable hotkeys on top bar
    const ribbon = $('tipRibbon');
    document.querySelectorAll('#hotkeyBar .hk').forEach((el) => {
      el.addEventListener('mouseenter', () => { ribbon.textContent = el.dataset.tip; });
      el.addEventListener('mouseleave', () => { ribbon.innerHTML = DEFAULT_TIP; });
      el.addEventListener('click', () => {
        if (!wasmMod || !el.dataset.key) return;
        wasmMod._web_key_down(el.dataset.key.charCodeAt(0));
        blitCanvas();
      });
    });
  }

  window.addEventListener('DOMContentLoaded', initUI);
})();
