/* web/app.js — Minimal Icon Launcher + IndexedDB Cache for Native39 SDL2 WASM */
(function () {
  'use strict';

  const BUILD_VER = '20261203d';
  const DB_NAME = 'colonize_native39_cache';
  const DB_STORE = 'files';
  const DB_SAVES = 'saves';
  const DEFAULT_RELAY_URL = 'https://colonization.app';

  const PATCHES = {
    null: { name: 'Original', bps: null },
    full: { name: 'Patched', bps: 'patches/full.bps' }
  };

  let selectedPatch = 'full';
  let broadcastEnabled = false;
  let pendingWatchCode = null;
  let pendingSaveId = null;
  let hasLocalSave = false;
  let isWatchingOrConnecting = false;
  let cachedSaveIdentity = null;
  let uploadedFiles = new Map(); // UPPERCASE_NAME -> Uint8Array
  let stockExeBytes = null;
  let defaultTip = 'Drop your 1994 Colonization folder or ZIP to play.';

  function sanitizeSlot(raw) {
    const n = Number(raw);
    return Number.isInteger(n) && n >= 0 && n <= 9 ? n : 8;
  }

  function getOwnedGamesMap() {
    try {
      const raw = localStorage.getItem('colonize_owned_games');
      const obj = raw ? JSON.parse(raw) : {};
      return (obj && typeof obj === 'object') ? obj : {};
    } catch (_) {
      return {};
    }
  }

  function rememberOwnedGame(id, token) {
    if (!id || !token) return;
    const up = String(id).toUpperCase();
    try {
      const map = getOwnedGamesMap();
      map[up] = token;
      localStorage.setItem('colonize_owned_games', JSON.stringify(map));
      localStorage.setItem('colonize_save_id', up);
      localStorage.setItem('colonize_save_token', token);
    } catch (_) {}
  }

  function getOwnedGameToken(id) {
    const up = String(id || '').toUpperCase();
    if (!up) return '';
    const map = getOwnedGamesMap();
    if (map[up]) return String(map[up]);
    try {
      if ((localStorage.getItem('colonize_save_id') || '').toUpperCase() === up) {
        return localStorage.getItem('colonize_save_token') || '';
      }
    } catch (_) {}
    return '';
  }

  function getOrCreateSaveIdentity() {
    if (cachedSaveIdentity) return cachedSaveIdentity;
    let id = '';
    let token = '';
    try {
      id = localStorage.getItem('colonize_save_id') || '';
      token = localStorage.getItem('colonize_save_token') || '';
    } catch (_) {}
    if (!id) {
      id = makeRoomCode() + makeRoomCode().slice(0, 2);
      token = makeRoomCode() + makeRoomCode() + makeRoomCode();
    } else if (!token) {
      token = makeRoomCode() + makeRoomCode() + makeRoomCode();
    }
    rememberOwnedGame(id, token);
    cachedSaveIdentity = { id: id.toUpperCase(), token };
    return cachedSaveIdentity;
  }

  function showCurtain(msg) {
    $('loadingCurtainText').textContent = msg || 'Loading...';
    $('loadingCurtain').classList.remove('hidden');
  }

  function hideCurtain() {
    $('loadingCurtain').classList.add('hidden');
  }

  async function uploadSaveToRelay(slot, bytes, meta) {
    const relay = getRelayBaseUrl();
    if (!relay || !bytes) return null;
    const { id, token } = getOrCreateSaveIdentity();
    const payload = {
      slot: sanitizeSlot(slot),
      b64: bytesToBase64(bytes),
      writeToken: token
    };
    if (meta) {
      payload.year = meta.year;
      payload.turn = meta.turn;
      payload.colonies = meta.colonies;
      payload.pop = meta.pop;
    }
    try {
      const resp = await fetch(`${relay}/api/save/${id}`, {
        method: 'PUT',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify(payload)
      });
      if (resp.ok) return id;
    } catch (_) {}
    return null;
  }

  function getRelayBaseUrl() {
    const q = new URLSearchParams(window.location.search).get('relay');
    if (q) {
      const clean = q.replace(/\/+$/, '');
      try { localStorage.setItem('colonize_relay_url', clean); } catch (_) {}
      return clean;
    }
    const host = window.location.hostname || '';
    if (host === 'colonization.app' || host === 'www.colonization.app' || host.endsWith('.workers.dev')) {
      return window.location.origin;
    }
    try {
      const saved = localStorage.getItem('colonize_relay_url');
      if (saved) return saved.replace(/\/+$/, '');
    } catch (_) {}
    return DEFAULT_RELAY_URL.replace(/\/+$/, '');
  }

  function toWsUrl(httpBase, pathAndQuery) {
    const wsBase = httpBase.replace(/^http:\/\//i, 'ws://').replace(/^https:\/\//i, 'wss://');
    return wsBase + pathAndQuery;
  }

  function makeRoomCode() {
    const chars = 'ABCDEFGHJKLMNPQRSTUVWXYZ23456789';
    let out = '';
    for (let i = 0; i < 6; i++) out += chars[Math.floor(Math.random() * chars.length)];
    return out;
  }

  function bytesToBase64(u8) {
    let bin = '';
    const chunk = 0x8000;
    for (let i = 0; i < u8.length; i += chunk) {
      bin += String.fromCharCode.apply(null, u8.subarray(i, i + chunk));
    }
    return btoa(bin);
  }

  function base64ToBytes(b64) {
    const bin = atob(b64);
    const out = new Uint8Array(bin.length);
    for (let i = 0; i < bin.length; i++) out[i] = bin.charCodeAt(i);
    return out;
  }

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
    const valid = (s) => {
      const d = savedFiles.get(`COLONY0${s}.SAV`);
      return !!(d && d.length >= 256);
    };
    if (lastSlot !== null && Number.isInteger(lastSlot) && lastSlot >= 0 && lastSlot <= 9 && valid(lastSlot)) {
      return lastSlot;
    }
    if (valid(8)) return 8;
    for (let s = 0; s <= 9; s++) {
      if (valid(s)) return s;
    }
    return null;
  }

  function buildAutoLoadKeys(slot) {
    const safeSlot = sanitizeSlot(slot);
    const keys = ['enter', 'down', 'down', 'down', 'enter'];
    for (let i = 0; i < safeSlot; i++) keys.push('down');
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

  function startSaveSync(mod, onSaveChanged, persistLocal) {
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
            const slot = saveSlotFromName(up);
            if (persistLocal !== false) {
              pending.push(persistSaveFile(up, data, slot));
            }
            if (onSaveChanged && slot !== null) {
              try {
                const res = onSaveChanged(slot, data);
                if (res && typeof res.then === 'function') pending.push(res);
              } catch (_) {}
            }
          }
        }
      } catch (_) {}
      if (pending.length) {
        await Promise.race([
          Promise.allSettled(pending),
          new Promise((r) => setTimeout(r, 1500))
        ]);
      }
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
      defaultTip = hasLocalSave
        ? 'Resume your saved game, start a new one, or copy a permanent save link.'
        : 'Choose a preset and click Play.';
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

    const ready = hasFullGameFolder();
    $('btnPlayNative').disabled = !ready;
    $('btnBroadcast').disabled = !ready;
    $('btnDownloadDos').disabled = !stockExeBytes;
    $('btnNewGame').classList.toggle('hidden', !(ready && hasLocalSave));
    $('btnShareSave').classList.toggle('hidden', !(ready && hasLocalSave));
    $('playBtnLabel').textContent = broadcastEnabled
      ? (hasLocalSave ? 'Resume Live' : 'Go Live')
      : (hasLocalSave ? 'Resume' : 'Play');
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
    const staged = new Map();
    let stagedExe = null;
    const stageEntry = (rawName, bytes) => {
      const up = baseNameUpper(rawName);
      if (!up || up === 'MEMDUMP.BIN' || up.startsWith('.')) return;
      if (up === 'VICEROY.EXE') stagedExe = bytes;
      staged.set(up, bytes);
    };

    const files = Array.from(fileList);
    if (files.length === 1 && files[0].name.toLowerCase().endsWith('.zip')) {
      try {
        const zipBytes = new Uint8Array(await files[0].arrayBuffer());
        const entries = await window.ColonizeZip.readZip(zipBytes);
        for (const e of entries) stageEntry(e.name, e.data);
      } catch (err) {
        setTip('Could not read ZIP: ' + err.message, true);
        return;
      }
    } else {
      for (const f of files) {
        const buf = new Uint8Array(await f.arrayBuffer());
        stageEntry(f.webkitRelativePath || f.name, buf);
      }
    }

    if (!stagedExe) {
      setTip('VICEROY.EXE not found in selection.', true);
      return;
    }

    uploadedFiles = staged;
    stockExeBytes = stagedExe;
    refreshAssetStatus(false);
    await saveFilesToCache(uploadedFiles);
    if (pendingWatchCode && hasFullGameFolder()) {
      const code = pendingWatchCode;
      pendingWatchCode = null;
      watchLiveRoom(code);
    } else if (pendingSaveId && hasFullGameFolder()) {
      const sid = pendingSaveId;
      pendingSaveId = null;
      openSharedSave(sid);
    }
  }

  /* ── Live Spectator / Broadcast Helpers ──────────────────────────────── */
  function showStreamBadge(text, opts) {
    const badge = $('streamBadge');
    $('streamText').textContent = text;
    $('btnCopyRoom').classList.toggle('hidden', !(opts && opts.copyUrl));
    $('btnLeaveStream').classList.toggle('hidden', !(opts && opts.showLeave));
    if (opts && opts.copyUrl) {
      $('btnCopyRoom').onclick = async () => {
        try {
          await navigator.clipboard.writeText(opts.copyUrl);
          $('btnCopyRoom').textContent = 'Copied!';
          setTimeout(() => { $('btnCopyRoom').textContent = 'Copy Link'; }, 1500);
        } catch (_) {
          window.prompt('Share this spectator link:', opts.copyUrl);
        }
      };
    }
    if (opts && opts.onLeave) {
      $('btnLeaveStream').onclick = opts.onLeave;
    }
    badge.classList.remove('hidden');
  }

  async function refreshLobby() {
    const relay = getRelayBaseUrl();
    const box = $('lobbyBox');
    const list = $('lobbyList');
    if (!relay) {
      box.classList.add('hidden');
      return;
    }
    try {
      const resp = await fetch(relay + '/api/rooms');
      if (!resp.ok) throw new Error('HTTP ' + resp.status);
      const data = await resp.json();
      const rooms = Array.isArray(data.rooms) ? data.rooms : [];
      if (!rooms.length) {
        box.classList.add('hidden');
        return;
      }
      list.innerHTML = '';
      for (const r of rooms) {
        const btn = document.createElement('button');
        btn.type = 'button';
        btn.className = 'lobby-row';
        const left = document.createElement('span');
        left.textContent = `${r.hostName || 'Viceroy'} (${r.code})`;
        const right = document.createElement('span');
        right.className = 'lobby-meta';
        right.textContent = `${r.year || 1492} · ${r.colonies || 0} col · ${r.viewers || 0} watching`;
        btn.appendChild(left);
        btn.appendChild(right);
        btn.addEventListener('click', () => watchLiveRoom(r.code));
        list.appendChild(btn);
      }
      box.classList.remove('hidden');
    } catch (_) {
      box.classList.add('hidden');
    }
  }

  /* ── Launch Native39 WASM (Solo, Resume, New Game, Permalink, or Host) ─ */
  async function launchNative39(opts) {
    if (!hasFullGameFolder()) return;
    const resume = opts && opts.resume !== undefined ? !!opts.resume : hasLocalSave;
    const remoteSave = (opts && opts.remoteSave) || null;

    const relay = broadcastEnabled ? getRelayBaseUrl() : '';
    if (broadcastEnabled && !relay) {
      const entered = window.prompt('Enter your Cloudflare Worker relay URL (e.g. https://colonize-relay.yourname.workers.dev):', '');
      if (!entered) return;
      try { localStorage.setItem('colonize_relay_url', entered.trim().replace(/\/+$/, '')); } catch (_) {}
    }

    setTip(remoteSave ? 'Loading shared save...' : (broadcastEnabled ? 'Starting live broadcast...' : 'Booting Colonization...'));
    $('btnPlayNative').disabled = true;

    let flushAndStopSaves = null;
    let hostWs = null;
    let pingTimer = null;
    let curtainFallback = null;
    let exitingToMain = false;
    const cleanupSession = async () => {
      if (pingTimer) { clearInterval(pingTimer); pingTimer = null; }
      if (curtainFallback) { clearTimeout(curtainFallback); curtainFallback = null; }
      if (hostWs) { try { hostWs.close(); } catch (_) {} hostWs = null; }
      window.__colOnInput = null;
      window.__colOnMeta = null;
      window.__colOnScriptDone = null;
      if (flushAndStopSaves) {
        const fn = flushAndStopSaves;
        flushAndStopSaves = null;
        try { await fn(); } catch (_) {}
      }
    };
    const returnToMainPage = async () => {
      if (exitingToMain) return;
      exitingToMain = true;
      await cleanupSession();
      window.location.href = window.location.pathname;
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

      let autoSlot = null;
      if (remoteSave && remoteSave.b64) {
        // Sandboxed shared save: never mix with or overwrite user's own local saves
        const slot = sanitizeSlot(remoteSave.slot);
        mod.FS.writeFile(`/game/COLONY0${slot}.SAV`, base64ToBytes(remoteSave.b64));
        autoSlot = slot;
      } else {
        const { files: savedGames, lastSlot } = await loadSavesFromDB();
        for (const [name, data] of savedGames.entries()) {
          mod.FS.writeFile('/game/' + name, data);
        }
        if (resume) {
          autoSlot = pickAutoLoadSlot(savedGames, lastSlot);
        }
      }

      const seed = (Math.floor(Math.random() * 0x7FFFFFFE) + 1) >>> 0;
      let seq = 0;
      let latestMeta = { year: 1492, turn: 0, colonies: 0, pop: 0 };
      const pendingHostMsgs = [];

      const sendHostMsg = (obj) => {
        const raw = JSON.stringify(obj);
        if (hostWs && hostWs.readyState === WebSocket.OPEN) {
          hostWs.send(raw);
        } else if (hostWs && hostWs.readyState === WebSocket.CONNECTING) {
          pendingHostMsgs.push(raw);
        }
      };

      const sendRoomCheckpoint = (slot, bytes, ckptSeq) => {
        sendHostMsg({
          t: 'ckpt',
          seq: ckptSeq,
          slot: sanitizeSlot(slot),
          year: latestMeta.year,
          turn: latestMeta.turn,
          colonies: latestMeta.colonies,
          pop: latestMeta.pop,
          b64: bytesToBase64(bytes)
        });
      };

      const liveHostActive = !remoteSave || broadcastEnabled;
      const onSaveUpdated = (slot, bytes) => {
        if (liveHostActive) {
          sendRoomCheckpoint(slot, bytes, seq);
        }
        if (!remoteSave) {
          return uploadSaveToRelay(slot, bytes, latestMeta);
        }
        return null;
      };

      if (liveHostActive) {
        const activeRelay = getRelayBaseUrl();
        const ident = !remoteSave ? getOrCreateSaveIdentity() : { id: makeRoomCode(), token: makeRoomCode() + makeRoomCode() };
        const code = ident.id;
        if (!remoteSave) {
          try {
            const u = new URL(window.location.href);
            u.searchParams.delete('watch');
            u.searchParams.delete('save');
            u.searchParams.set('g', code);
            window.history.replaceState(null, '', u.pathname + u.search);
          } catch (_) {}
        }
        const shareUrl = `${window.location.origin}${window.location.pathname}?g=${code}` +
          (activeRelay !== window.location.origin && activeRelay !== DEFAULT_RELAY_URL
            ? `&relay=${encodeURIComponent(activeRelay)}` : '');
        const pubFlag = broadcastEnabled ? 1 : 0;
        const wsUrl = toWsUrl(activeRelay, `/api/room/${code}?role=host&name=Viceroy&seed=${seed}&public=${pubFlag}&token=${encodeURIComponent(ident.token)}`);
        hostWs = new WebSocket(wsUrl);
        let viewerCount = 0;
        const updateHostBadge = () => {
          if (broadcastEnabled || viewerCount > 0) {
            showStreamBadge(`LIVE · ${code} · ${viewerCount} watching`, { copyUrl: shareUrl });
          } else {
            hideStreamBadge();
          }
        };
        if (broadcastEnabled) {
          showStreamBadge(`Connecting (${code})...`, { copyUrl: shareUrl });
        }

        hostWs.addEventListener('open', () => {
          updateHostBadge();
          if (autoSlot !== null) {
            try {
              const initBytes = mod.FS.readFile(`/game/COLONY0${autoSlot}.SAV`);
              sendRoomCheckpoint(autoSlot, initBytes, 0);
            } catch (_) {}
          }
          while (pendingHostMsgs.length) {
            try { hostWs.send(pendingHostMsgs.shift()); } catch (_) { break; }
          }
          pingTimer = setInterval(() => {
            if (hostWs && hostWs.readyState === WebSocket.OPEN) {
              hostWs.send(JSON.stringify({ t: 'ping' }));
            }
          }, 25000);
        });
        hostWs.addEventListener('message', (ev) => {
          try {
            const msg = JSON.parse(ev.data);
            if (msg.t === 'viewers' || msg.t === 'hosted' || msg.t === 'pong') {
              viewerCount = Number(msg.count ?? msg.viewers ?? viewerCount);
              updateHostBadge();
            } else if (msg.t === 'error' && broadcastEnabled) {
              showStreamBadge(`Broadcast error: ${msg.message || 'failed'}`, { showLeave: false });
            }
          } catch (_) {}
        });
        const onHostDrop = () => {
          if (!exitingToMain && broadcastEnabled) showStreamBadge(`Broadcast disconnected (${code})`, {});
        };
        hostWs.addEventListener('close', onHostDrop);
        hostWs.addEventListener('error', onHostDrop);

        window.__colOnInput = (tok) => {
          seq++;
          sendHostMsg({ t: 'in', seq, tok });
        };
        window.__colOnMeta = (year, turn, colonies, pop) => {
          latestMeta = { year, turn, colonies, pop };
          sendHostMsg({ t: 'meta', year, turn, colonies, pop });
        };
        mod.ccall('native39_set_broadcast', null, ['number'], [1]);
      }

      if (!remoteSave || broadcastEnabled) {
        flushAndStopSaves = startSaveSync(mod, onSaveUpdated, !remoteSave);
      }

      $('uploadGate').classList.add('hidden');
      $('gameShell').classList.remove('hidden');

      const args = ['--mode', 'boot', '--data-dir', '/game', '--scale', '1', '--seed', String(seed)];
      if (autoSlot !== null) {
        mod.ccall('native39_set_instant_load_slot', null, ['number'], [autoSlot]);
      }
      document.addEventListener('visibilitychange', () => {
        try {
          mod.ccall('native39_set_muted', null, ['number'], [document.visibilityState === 'hidden' ? 1 : 0]);
        } catch (_) {}
      });
      canvas.focus({ preventScroll: true });
      mod.callMain(args);
    } catch (err) {
      hideCurtain();
      if (err && err.name === 'ExitStatus') {
        returnToMainPage();
        return;
      }
      await cleanupSession();
      $('gameShell').classList.add('hidden');
      $('uploadGate').classList.remove('hidden');
      $('btnPlayNative').disabled = false;
      setTip('Launch failed: ' + (err && err.message ? err.message : String(err)), true);
    }
  }

  async function openSharedSave(saveId) {
    if (!hasFullGameFolder()) {
      pendingSaveId = saveId;
      setTip(`Upload your 1994 Colonization files first to open save ${saveId}.`, true);
      return;
    }
    const relay = getRelayBaseUrl();
    if (!relay) {
      setTip('No relay URL configured.', true);
      return;
    }
    setTip(`Fetching shared save ${saveId}...`);
    try {
      const resp = await fetch(`${relay}/api/save/${encodeURIComponent(saveId)}`);
      if (!resp.ok) throw new Error('Save not found');
      const data = await resp.json();
      if (!data || !data.b64) throw new Error('Invalid save data');
      await launchNative39({ resume: false, remoteSave: data });
    } catch (err) {
      setTip('Could not load shared save: ' + err.message, true);
    }
  }

  /* ── Watch a Live Game (Spectator Mode) ──────────────────────────────── */
  async function watchLiveRoom(rawCode) {
    if (isWatchingOrConnecting) return;
    if (!hasFullGameFolder()) {
      pendingWatchCode = rawCode;
      setTip(`Upload your 1994 Colonization files first to watch room ${rawCode}.`, true);
      return;
    }
    const relay = getRelayBaseUrl();
    if (!relay) {
      setTip('No relay URL configured. Click the eye icon to set one.', true);
      return;
    }
    const code = String(rawCode || '').toUpperCase().replace(/[^A-Z0-9-]/g, '');
    if (!code) return;

    isWatchingOrConnecting = true;
    setTip(`Connecting to room ${code}...`);
    $('btnPlayNative').disabled = true;

    const wsUrl = toWsUrl(relay, `/api/room/${code}?role=spectator`);
    const ws = new WebSocket(wsUrl);
    let mod = null;
    let hostName = 'Viceroy';
    let readyForLiveInputs = false;
    let fb = null;
    const queuedTokens = [];
    let booted = false;

    const leave = () => {
      if (fb) { clearTimeout(fb); fb = null; }
      window.__colOnScriptDone = null;
      hideCurtain();
      try { ws.close(); } catch (_) {}
      window.location.href = window.location.pathname;
    };

    ws.addEventListener('error', () => {
      if (!booted) {
        isWatchingOrConnecting = false;
        $('btnPlayNative').disabled = false;
        setTip(`Could not connect to relay for room ${code}.`, true);
      } else {
        showStreamBadge(`Disconnected (${code})`, { showLeave: true, onLeave: leave });
      }
    });

    ws.addEventListener('close', () => {
      if (!booted) {
        isWatchingOrConnecting = false;
        $('btnPlayNative').disabled = false;
      } else {
        showStreamBadge(`Stream closed (${code})`, { showLeave: true, onLeave: leave });
      }
    });

    ws.addEventListener('message', async (ev) => {
      let msg;
      try { msg = JSON.parse(ev.data); } catch (_) { return; }

      if (msg.t === 'error') {
        isWatchingOrConnecting = false;
        $('btnPlayNative').disabled = false;
        setTip(msg.message || `Room ${code} is not live.`, true);
        return;
      }

      if (msg.t === 'init' && !booted) {
        booted = true;
        hostName = msg.hostName || 'Viceroy';
        const viewers = Number(msg.viewers || 1);
        showStreamBadge(`WATCHING · ${hostName} · ${viewers} watching`, { showLeave: true, onLeave: leave });

        try {
          const canvas = $('canvas');
          mod = await window.CreateColonizeNative39({
            canvas,
            noInitialRun: true,
            locateFile: (p) => 'dist/' + p + '?v=' + BUILD_VER,
            onExit: leave,
            print: (txt) => console.log('[native39-spec]', txt),
            printErr: (txt) => console.warn('[native39-spec]', txt)
          });

          try { mod.FS.mkdir('/game'); } catch (_) {}
          for (const [name, data] of uploadedFiles.entries()) {
            mod.FS.writeFile('/game/' + name, data);
          }

          const recentInputs = [];
          if (msg.ckpt && msg.ckpt.b64) {
            const slot = sanitizeSlot(msg.ckpt.slot);
            mod.FS.writeFile(`/game/COLONY0${slot}.SAV`, base64ToBytes(msg.ckpt.b64));
            mod.ccall('native39_set_instant_load_slot', null, ['number'], [slot]);
          }
          if (Array.isArray(msg.inputs)) {
            for (const item of msg.inputs) {
              if (item && item.tok) recentInputs.push(item.tok);
            }
          }
          while (queuedTokens.length) recentInputs.push(queuedTokens.shift());

          mod.ccall('native39_set_spectator', null, ['number'], [1]);

          $('uploadGate').classList.add('hidden');
          $('gameShell').classList.remove('hidden');

          const args = ['--mode', 'boot', '--data-dir', '/game', '--scale', '1', '--seed', String(msg.seed || 1)];
          mod.ccall('native39_set_key_delay', null, ['number'], [0]);
          if (recentInputs.length) {
            args.push('--key-delay', '0', '--keys', recentInputs.join(','));
          }
          readyForLiveInputs = true;
          mod.callMain(args);
        } catch (err) {
          if (fb) { clearTimeout(fb); fb = null; }
          window.__colOnScriptDone = null;
          hideCurtain();
          if (err && err.name === 'ExitStatus') { leave(); return; }
          isWatchingOrConnecting = false;
          $('gameShell').classList.add('hidden');
          $('uploadGate').classList.remove('hidden');
          $('btnPlayNative').disabled = false;
          setTip('Spectator launch failed: ' + (err && err.message ? err.message : String(err)), true);
        }
        return;
      }

      if (msg.t === 'in' && msg.tok) {
        if (mod && readyForLiveInputs) {
          mod.ccall('native39_inject_token', null, ['string'], [msg.tok]);
        } else {
          queuedTokens.push(msg.tok);
        }
      } else if (msg.t === 'viewers') {
        showStreamBadge(`WATCHING · ${hostName} · ${Number(msg.count || 1)} watching`, { showLeave: true, onLeave: leave });
      } else if (msg.t === 'ended') {
        showStreamBadge(`Stream ended (${hostName})`, { showLeave: true, onLeave: leave });
      }
    });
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
    $('folderInput').addEventListener('change', (e) => { handleFileList(e.target.files); e.target.value = ''; });
    $('fileInput').addEventListener('change', (e) => { handleFileList(e.target.files); e.target.value = ''; });

    const dz = $('dropzone');
    dz.addEventListener('dragover', (e) => { e.preventDefault(); dz.classList.add('dragover'); });
    dz.addEventListener('dragleave', () => dz.classList.remove('dragover'));
    dz.addEventListener('drop', (e) => {
      e.preventDefault();
      dz.classList.remove('dragover');
      handleFileList(e.dataTransfer.files);
    });

    $('btnPlayNative').addEventListener('click', () => launchNative39({ resume: hasLocalSave }));
    $('btnNewGame').addEventListener('click', () => launchNative39({ resume: false }));
    $('btnShareSave').addEventListener('click', async () => {
      const { files: savedGames, lastSlot } = await loadSavesFromDB();
      const slot = pickAutoLoadSlot(savedGames, lastSlot);
      if (slot === null) {
        setTip('No saved game yet — play at least one turn or save in-game first.', true);
        return;
      }
      setTip('Syncing save link...');
      const id = await uploadSaveToRelay(slot, savedGames.get(`COLONY0${slot}.SAV`), null);
      if (!id) {
        setTip('Could not upload save — redeploy relay with SaveDO first.', true);
        return;
      }
      const activeRelay = getRelayBaseUrl();
      const url = `${window.location.origin}${window.location.pathname}?g=${id}` +
        (activeRelay !== window.location.origin && activeRelay !== DEFAULT_RELAY_URL
          ? `&relay=${encodeURIComponent(activeRelay)}` : '');
      try {
        await navigator.clipboard.writeText(url);
        setTip(`Copied shareable live + save link: ?g=${id}`);
      } catch (_) {
        window.prompt('Shareable link to your game (live when playing, latest save when offline):', url);
      }
    });
    $('btnDownloadDos').addEventListener('click', downloadPatchedExe);
    $('btnBroadcast').addEventListener('click', () => {
      broadcastEnabled = !broadcastEnabled;
      $('btnBroadcast').classList.toggle('active', broadcastEnabled);
      $('playBtnLabel').textContent = broadcastEnabled
        ? (hasLocalSave ? 'Resume Live' : 'Go Live')
        : (hasLocalSave ? 'Resume' : 'Play');
      setTip(broadcastEnabled
        ? 'Broadcast armed — click to go live and get a shareable spectator link.'
        : defaultTip);
    });
    $('btnWatchCode').addEventListener('click', () => {
      const currentRelay = getRelayBaseUrl();
      if (!currentRelay) {
        const r = window.prompt('Enter your Cloudflare Worker relay URL (e.g. https://colonize-relay.yourname.workers.dev):', '');
        if (!r) return;
        try { localStorage.setItem('colonize_relay_url', r.trim().replace(/\/+$/, '')); } catch (_) {}
        refreshLobby();
      }
      const code = window.prompt('Enter a 6-character room code to spectate (leave blank to refresh live lobby):', '');
      if (code && code.trim()) {
        watchLiveRoom(code.trim());
      } else {
        refreshLobby();
      }
    });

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
      if (BLOCKED_KEYS.has(e.key) || e.altKey ||
          (e.ctrlKey && (e.key === 'p' || e.key === 'P' || e.key === 'e' || e.key === 'E'))) {
        e.preventDefault();
      }
    });

    // Restore cached files + check for local saves on load
    const restored = await loadFilesFromCache();
    const { files: cachedSaves, lastSlot: cachedSlot } = await loadSavesFromDB();
    hasLocalSave = pickAutoLoadSlot(cachedSaves, cachedSlot) !== null;
    refreshAssetStatus(restored);

    refreshLobby();
    setInterval(() => {
      if (!$('uploadGate').classList.contains('hidden')) refreshLobby();
    }, 15000);

    const qs = new URLSearchParams(window.location.search);
    const gameParam = qs.get('g');
    const watchParam = qs.get('watch');
    const saveParam = qs.get('save');
    if (gameParam && gameParam.trim()) {
      const code = gameParam.trim().toUpperCase();
      const ownedToken = getOwnedGameToken(code);
      const relay = getRelayBaseUrl();
      let isLive = false;
      try {
        const resp = await fetch(`${relay}/api/room/${code}/status`);
        if (resp.ok) {
          const st = await resp.json();
          isLive = !!st.live;
        }
      } catch (_) {}
      if (isLive) {
        // If this game is currently live (even in another tab of the same browser), watch it live!
        watchLiveRoom(code);
      } else if (ownedToken) {
        // Offline & you own the secret token in localStorage -> resume as host
        cachedSaveIdentity = { id: code, token: ownedToken };
        setTip(`Your game (?g=${code}) — click Resume to play, or share this URL anytime.`);
      } else {
        // Offline & visitor -> inspect/play a sandboxed copy of their latest synced save
        openSharedSave(code);
      }
    } else if (watchParam && watchParam.trim()) {
      watchLiveRoom(watchParam.trim());
    } else if (saveParam && saveParam.trim()) {
      openSharedSave(saveParam.trim());
    }
  }

  window.addEventListener('DOMContentLoaded', initUI);
})();
