/* web/app.js — Minimal Icon Launcher + IndexedDB Cache for Native39 SDL2 WASM */
(function () {
  'use strict';

  const BUILD_VER = '20261202d';
  const DB_NAME = 'colonize_native39_cache';
  const DB_STORE = 'files';
  const DB_SAVES = 'saves';

  const PATCHES = {
    null: { name: 'Vanilla', bps: null },
    minimal: { name: 'Fixes', bps: 'patches/minimal.bps' },
    full: { name: 'Enhanced', bps: 'patches/full.bps' }
  };

  let selectedPatch = 'full';
  let uploadedFiles = new Map(); // UPPERCASE_NAME -> Uint8Array
  let stockExeBytes = null;
  let defaultTip = 'Drop your 1994 Colonization folder or ZIP to play.';

  const $ = (id) => document.getElementById(id);

  function setTip(msg, isErr) {
    const bar = $('tipBar');
    bar.textContent = msg || defaultTip;
    bar.classList.toggle('err', !!isErr);
  }

  /* ── IndexedDB Cache (game assets + persistent .SAV/.CFG) ────────────── */
  function openDB() {
    return new Promise((resolve, reject) => {
      if (!window.indexedDB) return resolve(null);
      const req = indexedDB.open(DB_NAME, 2);
      req.onupgradeneeded = () => {
        if (!req.result.objectStoreNames.contains(DB_STORE)) {
          req.result.createObjectStore(DB_STORE);
        }
        if (!req.result.objectStoreNames.contains(DB_SAVES)) {
          req.result.createObjectStore(DB_SAVES);
        }
      };
      req.onsuccess = () => resolve(req.result);
      req.onerror = () => reject(req.error);
    });
  }

  function isSaveFile(name) {
    const up = name.toUpperCase();
    return up.endsWith('.SAV') || up.endsWith('.CFG');
  }

  async function loadSavesFromDB() {
    const files = new Map();
    let lastSlot = null;
    try {
      const db = await openDB();
      if (!db) return { files, lastSlot };
      await new Promise((resolve, reject) => {
        const tx = db.transaction(DB_SAVES, 'readonly');
        const cur = tx.objectStore(DB_SAVES).openCursor();
        cur.onsuccess = (e) => {
          const c = e.target.result;
          if (c) {
            if (c.key === '__LAST_SLOT__') {
              lastSlot = Number(c.value);
            } else {
              files.set(c.key, c.value instanceof Uint8Array ? c.value : new Uint8Array(c.value));
            }
            c.continue();
          } else {
            resolve();
          }
        };
        cur.onerror = () => reject(cur.error);
      });
    } catch (_) {}
    return { files, lastSlot };
  }

  async function persistSaveFile(name, bytes, slotNum) {
    try {
      const db = await openDB();
      if (!db) return;
      await new Promise((resolve) => {
        const tx = db.transaction(DB_SAVES, 'readwrite');
        const store = tx.objectStore(DB_SAVES);
        store.put(bytes.slice(), name.toUpperCase());
        if (slotNum !== null && slotNum !== undefined) {
          store.put(slotNum, '__LAST_SLOT__');
        }
        tx.oncomplete = resolve;
        tx.onerror = resolve;
      });
    } catch (_) {}
  }

  function saveSlotFromName(name) {
    const m = /^COLONY0([0-9])\.SAV$/i.exec(name);
    return m ? Number(m[1]) : null;
  }

  function pickAutoLoadSlot(savedFiles, lastSlot) {
    if (lastSlot !== null && savedFiles.has(`COLONY0${lastSlot}.SAV`)) return lastSlot;
    if (savedFiles.has('COLONY08.SAV')) return 8;
    for (let s = 0; s <= 9; s++) {
      if (savedFiles.has(`COLONY0${s}.SAV`)) return s;
    }
    return null;
  }

  function buildAutoLoadKeys(slot) {
    const keys = ['enter', 'down', 'down', 'down', 'enter'];
    for (let i = 0; i < slot; i++) keys.push('down');
    keys.push('enter', 'enter');
    return keys.join(',');
  }

  function quickHash(u8) {
    let h = u8.length >>> 0;
    for (let i = 0; i < u8.length; i += 7) {
      h = (Math.imul(h, 31) + u8[i]) >>> 0;
    }
    return h + ':' + u8.length;
  }

  function startSaveSync(mod) {
    const lastHashes = new Map();
    const scanAndPersist = async () => {
      const pending = [];
      try {
        const entries = mod.FS.readdir('/game');
        for (const name of entries) {
          if (name === '.' || name === '..' || !isSaveFile(name)) continue;
          const up = name.toUpperCase();
          const data = mod.FS.readFile('/game/' + name);
          const h = quickHash(data);
          if (lastHashes.get(up) !== h) {
            lastHashes.set(up, h);
            pending.push(persistSaveFile(up, data, saveSlotFromName(up)));
          }
        }
      } catch (_) {}
      if (pending.length) await Promise.all(pending);
    };
    // Seed hashes with initial restored files so we only write new changes
    try {
      for (const name of mod.FS.readdir('/game')) {
        if (name === '.' || name === '..' || !isSaveFile(name)) continue;
        lastHashes.set(name.toUpperCase(), quickHash(mod.FS.readFile('/game/' + name)));
      }
    } catch (_) {}
    const timerId = setInterval(scanAndPersist, 2000);
    window.addEventListener('beforeunload', scanAndPersist);
    document.addEventListener('visibilitychange', () => {
      if (document.visibilityState === 'hidden') scanAndPersist();
    });
    return async () => {
      clearInterval(timerId);
      await scanAndPersist();
    };
  }

  async function saveFilesToCache(filesMap) {
    try {
      const db = await openDB();
      if (!db) return;
      await new Promise((resolve, reject) => {
        const tx = db.transaction(DB_STORE, 'readwrite');
        const store = tx.objectStore(DB_STORE);
        store.clear();
        for (const [name, data] of filesMap.entries()) {
          store.put(data, name);
        }
        tx.oncomplete = resolve;
        tx.onerror = () => reject(tx.error);
      });
    } catch (_) {}
  }

  async function loadFilesFromCache() {
    try {
      const db = await openDB();
      if (!db) return false;
      const entries = await new Promise((resolve, reject) => {
        const tx = db.transaction(DB_STORE, 'readonly');
        const store = tx.objectStore(DB_STORE);
        const out = [];
        const cur = store.openCursor();
        cur.onsuccess = (e) => {
          const c = e.target.result;
          if (c) {
            out.push([c.key, c.value instanceof Uint8Array ? c.value : new Uint8Array(c.value)]);
            c.continue();
          } else {
            resolve(out);
          }
        };
        cur.onerror = () => reject(cur.error);
      });
      if (!entries.length) return false;
      uploadedFiles = new Map();
      stockExeBytes = null;
      for (const [name, data] of entries) {
        uploadedFiles.set(name, data);
        if (name === 'VICEROY.EXE') stockExeBytes = data;
      }
      return true;
    } catch (_) {
      return false;
    }
  }

  async function clearCache() {
    uploadedFiles = new Map();
    stockExeBytes = null;
    try {
      const db = await openDB();
      if (db) {
        await new Promise((resolve) => {
          const tx = db.transaction(DB_STORE, 'readwrite');
          tx.objectStore(DB_STORE).clear();
          tx.oncomplete = resolve;
          tx.onerror = resolve;
        });
      }
    } catch (_) {}
    refreshAssetStatus(false);
    setTip('Cleared cached game files.');
  }

  /* ── Asset Ingestion ─────────────────────────────────────────────────── */
  function hasFullGameFolder() {
    return !!(stockExeBytes && uploadedFiles.size >= 10);
  }

  function refreshAssetStatus(fromCache) {
    const row = $('uploadRow');
    const pill = $('assetPill');
    const txt = $('assetText');
    const clr = $('btnClearCache');

    if (hasFullGameFolder()) {
      row.classList.add('hidden');
      pill.classList.add('loaded');
      clr.classList.remove('hidden');
      defaultTip = 'Choose a preset and click Play.';
    } else if (stockExeBytes) {
      row.classList.remove('hidden');
      pill.classList.add('loaded');
      txt.textContent = fromCache ? 'Cached VICEROY.EXE' : 'VICEROY.EXE ready';
      clr.classList.remove('hidden');
      defaultTip = 'Ready for DOS EXE download. Upload full folder/ZIP to play in browser.';
    } else {
      row.classList.remove('hidden');
      pill.classList.remove('loaded');
      txt.textContent = 'No game files';
      clr.classList.add('hidden');
      defaultTip = 'Drop your 1994 Colonization folder or ZIP to play.';
    }

    $('btnPlayNative').disabled = !hasFullGameFolder();
    $('btnDownloadDos').disabled = !stockExeBytes;
    setTip(defaultTip);
  }

  function baseNameUpper(path) {
    const clean = path.replace(/\\/g, '/').split('/').pop() || '';
    return clean.toUpperCase();
  }

  function ingestEntry(rawName, bytes) {
    const up = baseNameUpper(rawName);
    if (!up || up === 'MEMDUMP.BIN' || up.startsWith('.')) return;
    if (up === 'VICEROY.EXE') stockExeBytes = bytes;
    uploadedFiles.set(up, bytes);
  }

  async function handleFileList(fileList) {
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
        setTip('Could not read ZIP: ' + err.message, true);
        return;
      }
    } else {
      for (const f of files) {
        const buf = new Uint8Array(await f.arrayBuffer());
        ingestEntry(f.webkitRelativePath || f.name, buf);
      }
    }

    if (!stockExeBytes) {
      refreshAssetStatus(false);
      setTip('VICEROY.EXE not found in selection.', true);
      return;
    }

    refreshAssetStatus(false);
    await saveFilesToCache(uploadedFiles);
  }

  /* ── Launch Native39 WASM ────────────────────────────────────────────── */
  async function launchNative39() {
    if (!hasFullGameFolder()) return;
    setTip('Booting Colonization...');
    $('btnPlayNative').disabled = true;

    let flushAndStopSaves = null;
    let exitingToMain = false;
    const returnToMainPage = async () => {
      if (exitingToMain) return;
      exitingToMain = true;
      if (flushAndStopSaves) {
        try { await flushAndStopSaves(); } catch (_) {}
      }
      window.location.reload();
    };

    try {
      const canvas = $('canvas');
      const mod = await window.CreateColonizeNative39({
        canvas,
        noInitialRun: true,
        locateFile: (p) => 'dist/' + p + '?v=' + BUILD_VER,
        onExit: () => { returnToMainPage(); },
        print: (txt) => console.log('[native39]', txt),
        printErr: (txt) => console.warn('[native39]', txt)
      });

      try { mod.FS.mkdir('/game'); } catch (_) {}
      for (const [name, data] of uploadedFiles.entries()) {
        mod.FS.writeFile('/game/' + name, data);
      }
      // Overlay persisted browser saves (.SAV / .CFG, including Autosave)
      const { files: savedGames, lastSlot } = await loadSavesFromDB();
      for (const [name, data] of savedGames.entries()) {
        mod.FS.writeFile('/game/' + name, data);
      }
      flushAndStopSaves = startSaveSync(mod);

      $('uploadGate').classList.add('hidden');
      $('gameShell').classList.remove('hidden');
      canvas.focus({ preventScroll: true });

      const args = ['--mode', 'boot', '--data-dir', '/game', '--scale', '1'];
      const autoSlot = pickAutoLoadSlot(savedGames, lastSlot);
      if (autoSlot !== null) {
        args.push('--key-delay', '15', '--keys', buildAutoLoadKeys(autoSlot));
      }
      mod.callMain(args);
    } catch (err) {
      if (err && err.name === 'ExitStatus') {
        returnToMainPage();
        return;
      }
      $('gameShell').classList.add('hidden');
      $('uploadGate').classList.remove('hidden');
      $('btnPlayNative').disabled = false;
      setTip('Launch failed: ' + (err && err.message ? err.message : String(err)), true);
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
      setTip('Patch error: ' + err.message, true);
    }
  }

  /* ── Init ────────────────────────────────────────────────────────────── */
  async function initUI() {
    document.querySelectorAll('[data-tip]').forEach((el) => {
      el.addEventListener('mouseenter', () => setTip(el.dataset.tip, false));
      el.addEventListener('mouseleave', () => setTip(defaultTip, false));
    });

    document.querySelectorAll('.seg-btn').forEach((btn) => {
      btn.addEventListener('click', () => {
        selectedPatch = btn.dataset.patch;
        document.querySelectorAll('.seg-btn').forEach((b) => b.classList.toggle('selected', b === btn));
      });
    });

    $('btnPickFolder').addEventListener('click', () => $('folderInput').click());
    $('btnPickFile').addEventListener('click', () => $('fileInput').click());
    $('btnClearCache').addEventListener('click', clearCache);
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

    // Suppress browser default shortcuts while playing (let SDL2 still receive events)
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

    // Restore cached files from IndexedDB on load
    const restored = await loadFilesFromCache();
    refreshAssetStatus(restored);
  }

  window.addEventListener('DOMContentLoaded', initUI);
})();
