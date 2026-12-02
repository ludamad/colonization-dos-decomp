/* web/app.js — Boots the ACTUAL 1994 16-bit DOS Colonization (VICEROY.EXE) in
 * WebAssembly (DOSBox-WASM via js-dos v8) with client-side BPS patch sets.
 */
(function () {
  'use strict';

  const STOCK_SHA256 = 'a17ed64c27671e5e95236e54a7ddc85803a96ba822fbed05e1dad34d3917e2e3';
  const PATCH_NOTES = {
    null: 'Original 1994 VICEROY.EXE, 100/200/300 warehouses, zero patches.',
    minimal: '8 bug fixes only (route deletion, domestic boycott, cargo overflow, zero-stop guard).',
    full: 'Bug fixes, Colony Automation Menu (g), Auto-Wire Trade Routes (t), 200/400/600 warehouses.'
  };
  const PATCH_LABELS = { null: 'Vanilla 1994', minimal: 'Bug Fixes', full: 'Full Automation' };

  const DOSBOX_CONF =
    '[cpu]\n' +
    'core=auto\n' +
    'cputype=486\n' +
    'cycles=fixed 40000\n\n' +
    '[mixer]\n' +
    'nosound=false\n\n' +
    '[sblaster]\n' +
    'sbtype=sb16\n' +
    'sbbase=220\n' +
    'irq=7\n' +
    'dma=1\n\n' +
    '[autoexec]\n' +
    'mount c .\n' +
    'c:\n' +
    'VICEROY.EXE\n';

  let gameFiles = [];       // [{ name: 'UPPER.EXT', data: Uint8Array }]
  let viceroyBytes = null;  // Original VICEROY.EXE Uint8Array
  let selectedPatch = 'full';
  let activeDosProps = null;
  let activeBundleUrl = null;

  const $ = (id) => document.getElementById(id);

  async function sha256Hex(bytes) {
    const h = await crypto.subtle.digest('SHA-256', bytes);
    return Array.from(new Uint8Array(h)).map((b) => b.toString(16).padStart(2, '0')).join('');
  }

  function stripCommonPrefix(entries) {
    const parts = entries.map((e) => e.name.replace(/\\/g, '/').replace(/^\/+/, '').split('/'));
    if (parts.length > 0 && parts.every((p) => p.length > 1 && p[0] === parts[0][0])) {
      return entries.map((e, i) => ({ name: parts[i].slice(1).join('/'), data: e.data }));
    }
    return entries.map((e, i) => ({ name: parts[i].join('/'), data: e.data }));
  }

  async function loadEntries(entries) {
    const cleaned = stripCommonPrefix(entries).filter((e) => e.name && !e.name.startsWith('__MACOSX') && !e.name.endsWith('.DS_Store'));
    const exeEntry = cleaned.find((e) => e.name.toUpperCase() === 'VICEROY.EXE' || e.name.toUpperCase().endsWith('/VICEROY.EXE'));
    if (!exeEntry) {
      $('gateMsg').textContent = 'No VICEROY.EXE found in the selected files.';
      return;
    }

    // Flatten to the directory containing VICEROY.EXE
    const slash = exeEntry.name.lastIndexOf('/');
    const baseDir = slash >= 0 ? exeEntry.name.slice(0, slash + 1) : '';
    gameFiles = cleaned
      .filter((e) => e.name.startsWith(baseDir))
      .map((e) => ({ name: e.name.slice(baseDir.length), data: e.data }))
      .filter((e) => e.name.length > 0);

    viceroyBytes = exeEntry.data;
    const hash = await sha256Hex(viceroyBytes);
    const exactStock = (hash === STOCK_SHA256);
    const hasAssets = gameFiles.length > 1;

    $('dropzone').classList.add('loaded');
    $('dropTitle').textContent = hasAssets
      ? ('Loaded ' + gameFiles.length + ' Colonization DOS files')
      : ('Loaded VICEROY.EXE (' + viceroyBytes.length.toLocaleString() + ' B)');
    $('dropHint').textContent = exactStock
      ? (hasAssets ? '1994 stock VICEROY.EXE verified — ready to boot DOS' : '1994 stock verified (upload full game folder/ZIP to play in browser)')
      : ('VICEROY.EXE loaded (SHA-256 ' + hash.slice(0, 12) + ')');

    $('btnPlayDos').disabled = !hasAssets;
    $('btnDownloadDos').disabled = !exactStock && selectedPatch !== 'null';
    $('gateMsg').textContent = (!exactStock && selectedPatch !== 'null')
      ? 'Note: BPS patching requires stock 1994 VICEROY.EXE (494,910 B); Vanilla works with any copy.'
      : '';
  }

  async function handleFileList(fileList) {
    const files = Array.from(fileList || []);
    if (!files.length) return;
    $('gateMsg').textContent = '';

    if (files.length === 1 && files[0].name.toLowerCase().endsWith('.zip')) {
      const zipBytes = new Uint8Array(await files[0].arrayBuffer());
      const entries = await window.ColonizeZip.readZip(zipBytes);
      await loadEntries(entries);
      return;
    }

    const entries = [];
    for (const f of files) {
      const rel = f.webkitRelativePath || f.name;
      entries.push({ name: rel, data: new Uint8Array(await f.arrayBuffer()) });
    }
    await loadEntries(entries);
  }

  async function getPatchedViceroyBytes() {
    if (!viceroyBytes) throw new Error('No VICEROY.EXE loaded');
    if (selectedPatch === 'null') return viceroyBytes;
    const resp = await fetch('patches/' + selectedPatch + '.bps');
    if (!resp.ok) throw new Error('Could not load patches/' + selectedPatch + '.bps');
    const bpsBytes = new Uint8Array(await resp.arrayBuffer());
    return window.ColonizeBPS.applyBPS(viceroyBytes, bpsBytes);
  }

  async function bootDosInBrowser() {
    if (!viceroyBytes || gameFiles.length < 2) return;
    $('gateMsg').textContent = 'Patching VICEROY.EXE and booting 16-bit DOS...';
    try {
      const patchedExe = await getPatchedViceroyBytes();
      const enc = new TextEncoder();
      const bundleEntries = [
        { name: '.jsdos/dosbox.conf', data: enc.encode(DOSBOX_CONF) }
      ];
      for (const f of gameFiles) {
        if (f.name.toUpperCase() === 'VICEROY.EXE') {
          bundleEntries.push({ name: 'VICEROY.EXE', data: patchedExe });
        } else {
          bundleEntries.push(f);
        }
      }

      const zipBytes = window.ColonizeZip.buildZip(bundleEntries);
      if (activeBundleUrl) URL.revokeObjectURL(activeBundleUrl);
      activeBundleUrl = URL.createObjectURL(new Blob([zipBytes], { type: 'application/zip' }));

      $('uploadGate').classList.add('hidden');
      $('dosShell').classList.remove('hidden');
      $('activePatchLabel').textContent = PATCH_LABELS[selectedPatch] || selectedPatch;
      $('hotkeyBar').classList.toggle('hidden', selectedPatch !== 'full');
      $('tipRibbon').classList.toggle('hidden', selectedPatch !== 'full');

      const stage = $('dosContainer');
      stage.innerHTML = '';
      activeDosProps = window.Dos(stage, {
        url: activeBundleUrl,
        autoStart: true,
        kiosk: true,
        noCloud: true,
        theme: 'dark'
      });
    } catch (err) {
      $('gateMsg').textContent = err.message;
    }
  }

  async function downloadPatchedExe() {
    try {
      const patched = await getPatchedViceroyBytes();
      const a = document.createElement('a');
      a.href = URL.createObjectURL(new Blob([patched], { type: 'application/octet-stream' }));
      a.download = 'VICEROY_' + selectedPatch + '.EXE';
      a.click();
    } catch (err) {
      $('gateMsg').textContent = err.message;
    }
  }

  function updatePatchSelection(patch) {
    selectedPatch = patch;
    document.querySelectorAll('#patchGrid .seg-btn').forEach((b) => {
      b.classList.toggle('selected', b.dataset.patch === patch);
    });
    $('patchNote').textContent = PATCH_NOTES[patch] || '';
    if (viceroyBytes) $('btnDownloadDos').disabled = false;
  }

  // Events
  $('btnPickFolder').onclick = () => $('folderInput').click();
  $('btnPickFile').onclick = () => $('fileInput').click();
  $('folderInput').onchange = (e) => handleFileList(e.target.files);
  $('fileInput').onchange = (e) => handleFileList(e.target.files);

  $('dropzone').ondragover = (e) => { e.preventDefault(); $('dropzone').classList.add('dragover'); };
  $('dropzone').ondragleave = () => $('dropzone').classList.remove('dragover');
  $('dropzone').ondrop = (e) => {
    e.preventDefault();
    $('dropzone').classList.remove('dragover');
    handleFileList(e.dataTransfer.files);
  };

  document.querySelectorAll('#patchGrid .seg-btn').forEach((btn) => {
    btn.onclick = () => updatePatchSelection(btn.dataset.patch);
  });

  $('btnPlayDos').onclick = bootDosInBrowser;
  $('btnDownloadDos').onclick = downloadPatchedExe;
  $('btnDownloadDosLive').onclick = downloadPatchedExe;

  $('btnBackToGate').onclick = () => {
    if (activeDosProps && activeDosProps.stop) {
      try { activeDosProps.stop(); } catch (_) {}
    }
    $('dosContainer').innerHTML = '';
    $('dosShell').classList.add('hidden');
    $('uploadGate').classList.remove('hidden');
    $('gateMsg').textContent = '';
  };

  document.querySelectorAll('#hotkeyBar .hk').forEach((el) => {
    el.onmouseenter = () => {
      if (el.dataset.tip) $('tipRibbon').textContent = el.dataset.tip;
    };
  });
})();
