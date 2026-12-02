/* web/app.js — Launcher for the REAL 37-module Native39 SDL2 Colonization WASM build.
 * Mounts the user's 1994 Colonization folder/ZIP into Emscripten's /game FS
 * and invokes callMain(['--mode', 'boot', '--data-dir', '/game', '--scale', '3']).
 */
(function () {
  'use strict';

  const PATCHES = {
    null: {
      name: 'Vanilla',
      bps: null,
      note: 'Original 1994 rules and limits. Unmodified stock behavior.'
    },
    minimal: {
      name: 'Bug Fixes',
      bps: 'patches/minimal.bps',
      note: '8 verified 1994 bug fixes only. Zero balance or automation changes.'
    },
    full: {
      name: 'Full Automation',
      bps: 'patches/full.bps',
      note: 'Bug fixes, Colony Automation Menu (g), Auto-Wire Trade Routes (t), 200/400/600 warehouses.'
    }
  };

  let selectedPatch = 'full';
  let uploadedFiles = new Map(); // UPPERCASE_NAME -> Uint8Array
  let stockExeBytes = null;

  const $ = (id) => document.getElementById(id);
  const DEFAULT_TIP = 'Click the game screen to focus keyboard &amp; mouse. Hover any hotkey above for details.';

  function setError(msg) {
    $('gateMsg').textContent = msg || '';
  }

  function hasFullGameFolder() {
    return !!(stockExeBytes && uploadedFiles.size >= 10);
  }

  function updateGateButtons() {
    $('btnPlayNative').disabled = !hasFullGameFolder();
    $('btnDownloadDos').disabled = !stockExeBytes;
  }

  function baseNameUpper(path) {
    const clean = path.replace(/\\/g, '/').split('/').pop() || '';
    return clean.toUpperCase();
  }

  function ingestEntry(rawName, bytes) {
    const up = baseNameUpper(rawName);
    if (!up || up === 'MEMDUMP.BIN' || up.startsWith('.')) return;
    if (up === 'VICEROY.EXE') {
      stockExeBytes = bytes;
    }
    uploadedFiles.set(up, bytes);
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
    if (hasFullGameFolder()) {
      dz.classList.add('loaded');
      $('dropTitle').textContent = `Loaded ${uploadedFiles.size} Colonization game files`;
      $('dropHint').textContent = 'Ready to boot the real 37-module Native39 SDL2 engine in WebAssembly.';
    } else if (stockExeBytes) {
      dz.classList.add('loaded');
      $('dropTitle').textContent = `Loaded VICEROY.EXE (${stockExeBytes.length.toLocaleString()} bytes)`;
      $('dropHint').textContent = 'Ready to download patched DOS EXE. Upload the full game folder/ZIP to play in WebAssembly.';
    } else {
      dz.classList.remove('loaded');
      setError('VICEROY.EXE not found in selection.');
    }
    updateGateButtons();
  }

  async function launchNative39() {
    if (!hasFullGameFolder()) {
      setError('Please select your Colonization game folder or ZIP first.');
      return;
    }
    setError('Booting real 37-module Native39 SDL2 engine...');
    $('btnPlayNative').disabled = true;

    try {
      const canvas = $('canvas');
      const mod = await window.CreateColonizeNative39({
        canvas,
        noInitialRun: true,
        locateFile: (p) => 'dist/' + p,
        print: (txt) => console.log('[native39]', txt),
        printErr: (txt) => console.warn('[native39]', txt)
      });

      try { mod.FS.mkdir('/game'); } catch (_) {}
      for (const [name, data] of uploadedFiles.entries()) {
        mod.FS.writeFile('/game/' + name, data);
      }

      setError('');
      $('uploadGate').classList.add('hidden');
      $('gameShell').classList.remove('hidden');
      canvas.focus();

      // Boot the real 1994 ov25_program_start() -> run_game_startup() -> advance_turn()
      // Use --scale 1 so canvas is native 320x200 (CSS pixelated scales it cleanly & mouse coords stay exact 0..319 x 0..199)
      mod.callMain(['--mode', 'boot', '--data-dir', '/game', '--scale', '1']);
    } catch (err) {
      if (err && err.name === 'ExitStatus') return;
      $('gameShell').classList.add('hidden');
      $('uploadGate').classList.remove('hidden');
      $('btnPlayNative').disabled = false;
      setError('Launch failed: ' + (err && err.message ? err.message : String(err)));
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

  function initUI() {
    document.querySelectorAll('.seg-btn').forEach((btn) => {
      btn.addEventListener('click', () => {
        selectedPatch = btn.dataset.patch;
        document.querySelectorAll('.seg-btn').forEach((b) => b.classList.toggle('selected', b === btn));
        $('patchNote').textContent = PATCHES[selectedPatch].note;
      });
    });

    $('btnPickFolder').addEventListener('click', () => $('folderInput').click());
    $('btnPickFile').addEventListener('click', () => $('fileInput').click());
    $('folderInput').addEventListener('change', (e) => handleFileList(e.target.files));
    $('fileInput').addEventListener('change', (e) => handleFileList(e.target.files));

    const dz = $('dropzone');
    dz.addEventListener('dragover', (e) => { e.preventDefault(); dz.classList.add('dragover'); });
    dz.addEventListener('dragleave', () => dz.classList.remove('dragover'));
    dz.addEventListener('drop', (e) => {
      e.preventDefault();
      dz.classList.remove('dragover');
      handleFileList(e.dataTransfer.files);
    });

    $('btnPlayNative').addEventListener('click', launchNative39);
    $('btnDownloadDos').addEventListener('click', downloadPatchedExe);

    // Keep #canvas focused on any click/tab-return while game is active
    const refocus = () => {
      if (!$('gameShell').classList.contains('hidden')) {
        $('canvas').focus({ preventScroll: true });
      }
    };
    $('gameShell').addEventListener('pointerdown', refocus, true);
    window.addEventListener('focus', refocus);

    // Suppress browser default shortcuts while playing (do not stopPropagation so SDL2 receives them)
    const BLOCKED_KEYS = new Set([
      'Tab', 'Space', ' ', 'Backspace',
      'ArrowUp', 'ArrowDown', 'ArrowLeft', 'ArrowRight',
      'Home', 'End', 'PageUp', 'PageDown',
      'F1', 'F2', 'F3', 'F4', 'F5', 'F6', 'F7', 'F8', 'F9', 'F10'
    ]);
    window.addEventListener('keydown', (e) => {
      if ($('gameShell').classList.contains('hidden')) return;
      if (e.metaKey) return;
      if (BLOCKED_KEYS.has(e.key) || e.altKey) {
        e.preventDefault();
      }
    });
  }

  window.addEventListener('DOMContentLoaded', initUI);
})();
