/* web/app.js — Interactive JS frontend for Colonization WebAssembly Native Port
 * + Client-Side Multi-Patch-Set BPS Patcher.
 */
(function () {
  'use strict';

  const STOCK_SHA256 = 'a17ed64c27671e5e95236e54a7ddc85803a96ba822fbed05e1dad34d3917e2e3';
  const UNIT_NAMES = {
    0: 'Colonist', 1: 'Soldier', 2: 'Pioneer', 3: 'Missionary', 4: 'Dragoon',
    5: 'Scout', 12: 'Wagon Train', 13: 'Caravel', 14: 'Merchantman', 15: 'Galleon',
    16: 'Privateer', 17: 'Frigate', 18: 'Man-O-War'
  };
  const ROLE_NAMES = { 0: 'MAN', 16: 'FEED', 32: 'HUB', 48: 'PORT' };

  let uploadedExeBytes = null;
  let selectedPatchSet = 'full';
  let activeModule = null;
  let state = null;
  let selectedUnitId = -1;
  let selectedColonyId = 0;
  let autoPlayTimer = null;
  const wasmCache = {};

  // Camera centered on starter region (cols 18..48, rows 22..46)
  const VIEW_X0 = 18;
  const VIEW_Y0 = 22;
  const TILE_PX = 24;

  const $ = (id) => document.getElementById(id);

  function logEvent(msg) {
    const box = $('eventLog');
    const div = document.createElement('div');
    div.textContent = '[' + (state ? 'T' + state.turn : 'SYS') + '] ' + msg;
    box.prepend(div);
    while (box.children.length > 40) box.removeChild(box.lastChild);
  }

  function formatBadge(aux8f) {
    const cfg = (aux8f & 0x40) ? aux8f : (0x4F | (aux8f & 0x30));
    const b = (cfg & 1) ? 'B' : '-';
    const w = (cfg & 2) ? 'W' : '-';
    const s = (cfg & 4) ? 'S' : '-';
    const r = (cfg & 8) ? 'R' : '-';
    const role = ROLE_NAMES[cfg & 0x30] || 'MAN';
    return '(' + b + w + s + r + ':' + role + ')';
  }

  async function sha256Hex(bytes) {
    const hashBuf = await crypto.subtle.digest('SHA-256', bytes);
    return Array.from(new Uint8Array(hashBuf))
      .map((b) => b.toString(16).padStart(2, '0'))
      .join('');
  }

  async function handleExeFile(file) {
    if (!file) return;
    const buf = new Uint8Array(await file.arrayBuffer());
    if (buf.length < 400000 || buf[0] !== 0x4D || buf[1] !== 0x5A) {
      $('gateMsg').textContent = 'Invalid file: expected 16-bit DOS MZ executable VICEROY.EXE.';
      return;
    }
    const hash = await sha256Hex(buf);
    uploadedExeBytes = buf;
    const exactStock = (hash === STOCK_SHA256);
    $('dropTitle').textContent = file.name + ' (' + buf.length.toLocaleString() + ' bytes) loaded';
    $('dropHint').textContent = exactStock
      ? 'Exact 1994 stock VICEROY.EXE verified (SHA-256: ' + hash.slice(0, 16) + '...)'
      : 'MZ executable verified (SHA-256: ' + hash.slice(0, 16) + '...)';
    $('exeStatus').textContent = exactStock ? 'VICEROY.EXE Verified (1994 Stock)' : 'VICEROY.EXE Loaded';
    $('exeStatus').classList.add('ok');
    $('btnPlayWasm').disabled = false;
    $('btnDownloadDos').disabled = !exactStock && selectedPatchSet !== 'null';
    $('gateMsg').textContent = exactStock
      ? 'Ready to launch WebAssembly engine or download patched 16-bit DOS EXE.'
      : 'Ready to launch WebAssembly engine (note: BPS DOS patching requires exact stock 494,910-byte VICEROY.EXE).';
  }

  function updatePatchSelection(patch) {
    selectedPatchSet = patch;
    document.querySelectorAll('.patch-card').forEach((el) => {
      el.classList.toggle('selected', el.dataset.patch === patch);
    });
    const labelMap = { null: 'Null (Vanilla 1994)', minimal: 'Minimal (Bug Fixes)', full: 'Full Automation' };
    $('patchStatus').textContent = 'Patch Set: ' + (labelMap[patch] || patch);
    $('livePatchSwitch').value = patch;
  }

  async function loadWasmModule(patchSet) {
    if (wasmCache[patchSet]) return wasmCache[patchSet];
    const factoryMap = {
      null: window.ColonizeNull,
      minimal: window.ColonizeMinimal,
      full: window.ColonizeFull
    };
    const factory = factoryMap[patchSet];
    if (!factory) throw new Error('WASM module not loaded for patch set: ' + patchSet);
    const mod = await factory({ locateFile: (p) => 'dist/' + p });
    wasmCache[patchSet] = mod;
    return mod;
  }

  async function launchGame(patchSet) {
    if (!uploadedExeBytes) return;
    $('gateMsg').textContent = 'Initializing WebAssembly (' + patchSet + ')...';
    const mod = await loadWasmModule(patchSet);
    activeModule = mod;

    const ptr = mod._malloc(uploadedExeBytes.length);
    mod.HEAPU8.set(uploadedExeBytes, ptr);
    const rc = mod._wasm_load_viceroy_exe(ptr, uploadedExeBytes.length);
    mod._free(ptr);
    if (rc < 0) {
      $('gateMsg').textContent = 'WASM rejected VICEROY.EXE (code ' + rc + ').';
      return;
    }

    mod._wasm_new_game(3, 1492);
    $('uploadGate').classList.add('hidden');
    $('gameShell').classList.remove('hidden');
    $('btnAutoWire').disabled = (patchSet !== 'full');
    $('btnOpenMenu').disabled = (patchSet !== 'full');
    $('btnOptimize').disabled = (patchSet !== 'full');
    logEvent('Launched WebAssembly [' + patchSet.toUpperCase() + '] using user VICEROY.EXE DGROUP tables.');
    refreshState();
  }

  function refreshState() {
    if (!activeModule) return;
    const ptr = activeModule._wasm_get_state_json();
    state = JSON.parse(activeModule.UTF8ToString(ptr));
    if (selectedUnitId < 0 && state.units.length > 0) selectedUnitId = state.selectedUnit;
    if (selectedColonyId >= state.colonies.length) selectedColonyId = 0;

    $('hudYear').textContent = ((state.turn % 2 === 0) ? 'Spring ' : 'Autumn ') + state.year + ' (T' + state.turn + ')';
    $('hudGold').textContent = 'Gold: ' + state.gold;
    $('hudCap').textContent = 'Warehouse Cap: ' + state.warehouseCap0;

    renderColonyList();
    renderRouteList();
    renderUnitInfo();
    renderMap();
  }

  function renderColonyList() {
    const el = $('colonyList');
    $('colonyCount').textContent = '(' + state.colonies.length + ')';
    el.innerHTML = '';
    state.colonies.forEach((c) => {
      const div = document.createElement('div');
      div.className = 'list-item' + (c.id === selectedColonyId ? ' active' : '');
      const badge = state.patchSet === 'full' ? '<span class="hud-badge">' + formatBadge(c.aux_8f) + '</span>' : '';
      div.innerHTML =
        '<div><strong>' + c.name + '</strong> <span style="color:#b8a88c;">pop ' + c.pop + ' &bull; ' + c.hammers + 'h</span></div>' +
        badge;
      div.onclick = () => {
        selectedColonyId = c.id;
        renderColonyList();
        renderMap();
      };
      div.ondblclick = () => {
        selectedColonyId = c.id;
        if (state.patchSet === 'full') openAutomationModal();
      };
      el.appendChild(div);
    });
  }

  function renderRouteList() {
    const el = $('routeList');
    $('routeCount').textContent = '(' + state.routes.length + ')';
    el.innerHTML = '';
    if (state.routes.length === 0) {
      el.innerHTML = '<div style="font-size:12px;color:#b8a88c;">No active routes. Press <b>t</b> (or Auto-Wire) in Full Automation mode.</div>';
      return;
    }
    state.routes.forEach((r) => {
      const s0 = state.colonies[r.s0] ? state.colonies[r.s0].name : ('Col ' + r.s0);
      const s1 = (r.s1 === -1 || r.s1 === 999) ? 'Europe' : (state.colonies[r.s1] ? state.colonies[r.s1].name : ('Col ' + r.s1));
      const div = document.createElement('div');
      div.className = 'list-item';
      div.innerHTML = '<span>#' + r.id + ': <strong>' + s0 + '</strong> &rarr; <strong>' + s1 + '</strong></span><span style="color:#69c969;">' + r.stops + ' stops</span>';
      el.appendChild(div);
    });
  }

  function renderUnitInfo() {
    const u = state.units.find((x) => x.id === selectedUnitId);
    if (!u) {
      $('unitInfo').textContent = 'No unit selected. Click a unit on the map.';
      return;
    }
    const ord = u.order === 2 ? ('Trade Route #' + u.route + ' (stop ' + u.stop + ')') : 'Ready';
    $('unitInfo').innerHTML =
      '<strong>' + (UNIT_NAMES[u.type] || ('Unit #' + u.type)) + '</strong> at (' + u.x + ',' + u.y + ') &bull; ' +
      ord + ' &bull; Holds: ' + u.holds;
  }

  function renderMap() {
    const canvas = $('mapCanvas');
    const ctx = canvas.getContext('2d');
    ctx.fillStyle = '#0c1526';
    ctx.fillRect(0, 0, canvas.width, canvas.height);
    if (!state || !state.map) return;

    const cols = Math.floor(canvas.width / TILE_PX);
    const rows = Math.floor(canvas.height / TILE_PX);

    for (let ry = 0; ry < rows; ry++) {
      const ty = VIEW_Y0 + ry;
      if (ty < 0 || ty >= 72) continue;
      for (let rx = 0; rx < cols; rx++) {
        const tx = VIEW_X0 + rx;
        if (tx < 0 || tx >= 58) continue;
        const ch = state.map[ty * 58 + tx];
        let color = '#10213d';
        if (ch === '~') color = '#0e2854';
        else if (ch === '.') color = '#1c4480';
        else if (ch === 'G') color = '#5e8c45';
        else if (ch === 'T') color = '#2f5f2c';
        else if (ch === ' ') color = '#090e17';
        else if (ch === 'g') color = '#26381d';
        else if (ch === 't') color = '#152914';

        ctx.fillStyle = color;
        ctx.fillRect(rx * TILE_PX, ry * TILE_PX, TILE_PX - 1, TILE_PX - 1);
      }
    }

    // Draw animated trade route lines
    ctx.lineWidth = 2.5;
    state.routes.forEach((r) => {
      const c0 = state.colonies[r.s0];
      if (!c0) return;
      const x0 = (c0.x - VIEW_X0 + 0.5) * TILE_PX;
      const y0 = (c0.y - VIEW_Y0 + 0.5) * TILE_PX;
      let x1 = canvas.width - 14, y1 = y0;
      if (r.s1 >= 0 && r.s1 !== 999 && state.colonies[r.s1]) {
        const c1 = state.colonies[r.s1];
        x1 = (c1.x - VIEW_X0 + 0.5) * TILE_PX;
        y1 = (c1.y - VIEW_Y0 + 0.5) * TILE_PX;
      }
      ctx.strokeStyle = (r.s1 === -1 || r.s1 === 999) ? '#66c2ff' : '#f0c96d';
      ctx.setLineDash([6, 4]);
      ctx.beginPath();
      ctx.moveTo(x0, y0);
      ctx.lineTo(x1, y1);
      ctx.stroke();
      ctx.setLineDash([]);
    });

    // Draw colonies
    state.colonies.forEach((c) => {
      const px = (c.x - VIEW_X0) * TILE_PX;
      const py = (c.y - VIEW_Y0) * TILE_PX;
      ctx.fillStyle = c.id === selectedColonyId ? '#f0c96d' : '#c87e3b';
      ctx.fillRect(px + 2, py + 2, TILE_PX - 5, TILE_PX - 5);
      ctx.strokeStyle = '#1b1108';
      ctx.lineWidth = 1.5;
      ctx.strokeRect(px + 2, py + 2, TILE_PX - 5, TILE_PX - 5);

      ctx.fillStyle = '#ffffff';
      ctx.font = 'bold 11px monospace';
      ctx.fillText(String(c.pop), px + 8, py + 15);

      ctx.fillStyle = '#fff5d6';
      ctx.font = '11px sans-serif';
      const label = state.patchSet === 'full'
        ? c.name + ' ' + formatBadge(c.aux_8f)
        : c.name;
      ctx.fillText(label, px - 6, py + TILE_PX + 11);
    });

    // Draw units
    state.units.forEach((u) => {
      const px = (u.x - VIEW_X0) * TILE_PX;
      const py = (u.y - VIEW_Y0) * TILE_PX;
      const isShip = u.type >= 13 && u.type <= 18;
      const isWagon = u.type === 12;
      ctx.fillStyle = isShip ? '#58a6ff' : (isWagon ? '#f0c96d' : '#ff7b72');
      ctx.beginPath();
      ctx.arc(px + TILE_PX / 2, py + TILE_PX / 2, 6, 0, Math.PI * 2);
      ctx.fill();
      if (u.id === selectedUnitId) {
        ctx.strokeStyle = '#ffffff';
        ctx.lineWidth = 2;
        ctx.strokeRect(px + 1, py + 1, TILE_PX - 3, TILE_PX - 3);
      }
    });
  }

  function openAutomationModal() {
    if (!state || state.patchSet !== 'full') return;
    const c = state.colonies[selectedColonyId];
    if (!c) return;
    const cfg = (c.aux_8f & 0x40) ? c.aux_8f : (0x4F | (c.aux_8f & 0x30));
    $('modalColName').textContent = c.name;
    $('chkBuild').checked = !!(cfg & 1);
    $('chkWorkers').checked = !!(cfg & 2);
    $('chkSpoil').checked = !!(cfg & 4);
    $('chkReserve').checked = !!(cfg & 8);
    const roleVal = String(cfg & 0x30);
    document.querySelectorAll('input[name="colRole"]').forEach((r) => {
      r.checked = (r.value === roleVal);
    });
    $('chkOptNow').checked = false;
    $('chkApplyAll').checked = false;
    $('chkAutowire').checked = false;
    $('autoModal').classList.remove('hidden');
  }

  function saveAutomationModal() {
    if (!activeModule || !state) return;
    let aux = 0x40;
    if ($('chkBuild').checked) aux |= 1;
    if ($('chkWorkers').checked) aux |= 2;
    if ($('chkSpoil').checked) aux |= 4;
    if ($('chkReserve').checked) aux |= 8;
    const checkedRole = document.querySelector('input[name="colRole"]:checked');
    if (checkedRole) aux |= parseInt(checkedRole.value, 10);

    activeModule._wasm_set_colony_auto(selectedColonyId, aux);
    if ($('chkOptNow').checked) {
      activeModule._wasm_optimize_colony(selectedColonyId);
      logEvent('Optimized workers in ' + state.colonies[selectedColonyId].name + '.');
    }
    if ($('chkApplyAll').checked) {
      activeModule._wasm_apply_policy_all(selectedColonyId);
      logEvent('Applied automation policy to all colonies.');
    }
    if ($('chkAutowire').checked) {
      const n = activeModule._wasm_autowire_routes();
      logEvent('Auto-wired ' + n + ' trade route(s) from colony roles.');
    }
    $('autoModal').classList.add('hidden');
    refreshState();
  }

  async function downloadPatchedDosExe() {
    if (!uploadedExeBytes) return;
    let outBytes = uploadedExeBytes;
    if (selectedPatchSet !== 'null') {
      const bpsUrl = 'patches/' + selectedPatchSet + '.bps';
      const resp = await fetch(bpsUrl);
      if (!resp.ok) throw new Error('Failed to fetch ' + bpsUrl);
      const bpsBytes = new Uint8Array(await resp.arrayBuffer());
      outBytes = window.ColonizeBPS.applyBPS(uploadedExeBytes, bpsBytes);
    }
    const blob = new Blob([outBytes], { type: 'application/octet-stream' });
    const a = document.createElement('a');
    a.href = URL.createObjectURL(blob);
    a.download = 'VICEROY_' + selectedPatchSet + '.EXE';
    a.click();
    logEvent('Downloaded client-side patched 16-bit DOS binary: VICEROY_' + selectedPatchSet + '.EXE (' + outBytes.length.toLocaleString() + ' bytes).');
  }

  // Wire up UI events
  $('dropzone').onclick = () => $('fileInput').click();
  $('fileInput').onchange = (e) => handleExeFile(e.target.files[0]);
  $('dropzone').ondragover = (e) => { e.preventDefault(); $('dropzone').classList.add('dragover'); };
  $('dropzone').ondragleave = () => $('dropzone').classList.remove('dragover');
  $('dropzone').ondrop = (e) => {
    e.preventDefault();
    $('dropzone').classList.remove('dragover');
    handleExeFile(e.dataTransfer.files[0]);
  };

  document.querySelectorAll('.patch-card').forEach((card) => {
    card.onclick = () => updatePatchSelection(card.dataset.patch);
  });

  $('btnPlayWasm').onclick = () => launchGame(selectedPatchSet);
  $('btnDownloadDos').onclick = () => downloadPatchedDosExe().catch((err) => { $('gateMsg').textContent = err.message; });
  $('btnDownloadDosLive').onclick = () => downloadPatchedDosExe().catch((err) => logEvent('Error: ' + err.message));

  $('livePatchSwitch').onchange = (e) => {
    updatePatchSelection(e.target.value);
    launchGame(e.target.value);
  };

  $('btnEndTurn').onclick = () => {
    if (!activeModule) return;
    activeModule._wasm_end_turn();
    refreshState();
  };

  $('btnAutoWire').onclick = () => {
    if (!activeModule) return;
    const n = activeModule._wasm_autowire_routes();
    logEvent('Auto-wired ' + n + ' new trade route(s) (existing manual routes preserved).');
    refreshState();
  };

  $('btnOpenMenu').onclick = openAutomationModal;
  $('btnModalCancel').onclick = () => $('autoModal').classList.add('hidden');
  $('btnModalSave').onclick = saveAutomationModal;

  $('btnFound').onclick = () => {
    if (!activeModule || selectedUnitId < 0) return;
    const cid = activeModule._wasm_found_colony(selectedUnitId);
    if (cid >= 0) {
      selectedColonyId = cid;
      logEvent('Founded new colony #' + cid + '.');
      refreshState();
    } else {
      logEvent('Cannot found colony here (select a land colonist on an empty land tile).');
    }
  };

  $('btnOptimize').onclick = () => {
    if (!activeModule) return;
    activeModule._wasm_optimize_colony(selectedColonyId);
    logEvent('Optimized specialists in ' + state.colonies[selectedColonyId].name + '.');
    refreshState();
  };

  $('btnAutoPlay').onclick = () => {
    if (autoPlayTimer) {
      clearInterval(autoPlayTimer);
      autoPlayTimer = null;
      $('btnAutoPlay').textContent = 'Auto-Play: Off';
    } else {
      $('btnAutoPlay').textContent = 'Auto-Play: On';
      autoPlayTimer = setInterval(() => {
        if (!activeModule) return;
        activeModule._wasm_end_turn();
        refreshState();
      }, 600);
    }
  };

  $('mapCanvas').onclick = (e) => {
    if (!state) return;
    const rect = $('mapCanvas').getBoundingClientRect();
    const cx = (e.clientX - rect.left) * ($('mapCanvas').width / rect.width);
    const cy = (e.clientY - rect.top) * ($('mapCanvas').height / rect.height);
    const tx = VIEW_X0 + Math.floor(cx / TILE_PX);
    const ty = VIEW_Y0 + Math.floor(cy / TILE_PX);

    const col = state.colonies.find((c) => c.x === tx && c.y === ty);
    if (col) {
      selectedColonyId = col.id;
      renderColonyList();
      renderMap();
      return;
    }
    const unit = state.units.find((u) => u.x === tx && u.y === ty);
    if (unit) {
      selectedUnitId = unit.id;
      renderUnitInfo();
      renderMap();
    }
  };

  window.addEventListener('keydown', (e) => {
    if (!activeModule || $('gameShell').classList.contains('hidden')) return;
    if (!$('autoModal').classList.contains('hidden')) {
      if (e.key === 'Escape') $('autoModal').classList.add('hidden');
      if (e.key === 'Enter') saveAutomationModal();
      return;
    }
    const dirs = { ArrowUp: [0, -1], ArrowDown: [0, 1], ArrowLeft: [-1, 0], ArrowRight: [1, 0], w: [0, -1], s: [0, 1], a: [-1, 0], d: [1, 0] };
    if (dirs[e.key]) {
      e.preventDefault();
      activeModule._wasm_move_unit(selectedUnitId, dirs[e.key][0], dirs[e.key][1]);
      refreshState();
    } else if (e.key === 'g' || e.key === 'A') {
      openAutomationModal();
    } else if (e.key === 't') {
      $('btnAutoWire').click();
    } else if (e.key === 'o') {
      $('btnOptimize').click();
    } else if (e.key === 'b') {
      $('btnFound').click();
    } else if (e.key === 'Enter' || e.key === ' ') {
      e.preventDefault();
      $('btnEndTurn').click();
    }
  });
})();
