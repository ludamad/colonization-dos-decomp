/* Cloudflare Workers + Durable Objects Input-Stream Relay for Colonization
 *
 * Relays ONLY deterministic input tokens (key/click), game metadata, and
 * periodic user .SAV checkpoints. Zero copyrighted game assets ever touch
 * this server.
 */

const CORS = {
  'Access-Control-Allow-Origin': '*',
  'Access-Control-Allow-Methods': 'GET, POST, PUT, OPTIONS',
  'Access-Control-Allow-Headers': 'Content-Type',
};

function json(data, status = 200) {
  return new Response(JSON.stringify(data), {
    status,
    headers: { 'Content-Type': 'application/json', ...CORS },
  });
}

function cleanCode(raw) {
  return String(raw || '')
    .toUpperCase()
    .replace(/[^A-Z0-9-]/g, '')
    .slice(0, 12);
}

function sanitizeSlot(raw) {
  const n = Number(raw);
  return Number.isInteger(n) && n >= 0 && n <= 9 ? n : 8;
}

export default {
  async fetch(request, env) {
    if (request.method === 'OPTIONS') {
      return new Response(null, { status: 204, headers: CORS });
    }
    const url = new URL(request.url);

    if (url.pathname === '/api/health') {
      return json({ ok: true, service: 'colonize-relay' });
    }

    if (url.pathname === '/api/rooms' && request.method === 'GET') {
      const lobby = env.LOBBY.get(env.LOBBY.idFromName('global'));
      return lobby.fetch(new Request('https://lobby/list'));
    }

    const ms = /^\/api\/room\/([A-Za-z0-9-]+)\/status$/.exec(url.pathname);
    if (ms && request.method === 'GET') {
      const code = cleanCode(ms[1]);
      if (!code) return json({ error: 'Invalid room code' }, 400);
      const room = env.ROOMS.get(env.ROOMS.idFromName(code));
      return room.fetch(new Request('https://room/status'));
    }

    const m = /^\/api\/room\/([A-Za-z0-9-]+)$/.exec(url.pathname);
    if (m) {
      const code = cleanCode(m[1]);
      if (!code) return json({ error: 'Invalid room code' }, 400);
      const room = env.ROOMS.get(env.ROOMS.idFromName(code));
      const fwdUrl = new URL(request.url);
      fwdUrl.searchParams.set('code', code);
      return room.fetch(new Request(fwdUrl.toString(), request));
    }

    const sm = /^\/api\/save\/([A-Za-z0-9-]+)$/.exec(url.pathname);
    if (sm && env.SAVES) {
      const id = cleanCode(sm[1]);
      if (!id) return json({ error: 'Invalid save ID' }, 400);
      const saveObj = env.SAVES.get(env.SAVES.idFromName(id));
      const fwdUrl = new URL(request.url);
      fwdUrl.searchParams.set('id', id);
      return saveObj.fetch(new Request(fwdUrl.toString(), request));
    }

    if (env.ASSETS) {
      return env.ASSETS.fetch(request);
    }

    return json({ error: 'Not found' }, 404);
  },
};

/* ── Global Live-Games Lobby Durable Object ────────────────────────────── */
export class LobbyDO {
  constructor(state) {
    this.state = state;
    this.rooms = new Map(); // code -> { code, hostName, year, turn, colonies, pop, viewers, updatedAt }
  }

  prune() {
    const cutoff = Date.now() - 90_000;
    for (const [code, info] of this.rooms.entries()) {
      if (info.updatedAt < cutoff) this.rooms.delete(code);
    }
  }

  async fetch(request) {
    const url = new URL(request.url);
    this.prune();

    if (url.pathname === '/list') {
      const list = Array.from(this.rooms.values())
        .sort((a, b) => b.viewers - a.viewers || b.updatedAt - a.updatedAt);
      return json({ rooms: list });
    }

    if (url.pathname === '/upsert' && request.method === 'POST') {
      let body;
      try { body = await request.json(); } catch (_) { return json({ error: 'Invalid JSON' }, 400); }
      if (body && body.code) {
        this.rooms.set(body.code, {
          code: body.code,
          hostName: String(body.hostName || 'Viceroy').slice(0, 24),
          year: Number(body.year || 1492),
          turn: Number(body.turn || 0),
          colonies: Number(body.colonies || 0),
          pop: Number(body.pop || 0),
          viewers: Number(body.viewers || 0),
          updatedAt: Date.now(),
        });
      }
      return json({ ok: true });
    }

    if (url.pathname === '/remove' && request.method === 'POST') {
      let body;
      try { body = await request.json(); } catch (_) { return json({ error: 'Invalid JSON' }, 400); }
      if (body && body.code) this.rooms.delete(body.code);
      return json({ ok: true });
    }

    return json({ error: 'Not found' }, 404);
  }
}

/* ── Per-Game Room Durable Object ──────────────────────────────────────── */
export class RoomDO {
  constructor(state, env) {
    this.state = state;
    this.env = env;
    this.code = '';
    this.hostWs = null;
    this.spectators = new Set();
    this.isPublic = true;
    this.hostName = 'Viceroy';
    this.seed = 1;
    this.year = 1492;
    this.turn = 0;
    this.colonies = 0;
    this.pop = 0;
    this.latestCkpt = null; // { seq, slot, b64 }
    this.inputs = [];       // [{ seq, tok }] since latestCkpt
  }

  async updateLobby(remove = false) {
    if (!this.code) return;
    try {
      const lobby = this.env.LOBBY.get(this.env.LOBBY.idFromName('global'));
      if (remove || !this.isPublic || !this.hostWs) {
        await lobby.fetch(new Request('https://lobby/remove', {
          method: 'POST',
          body: JSON.stringify({ code: this.code }),
        }));
      } else {
        await lobby.fetch(new Request('https://lobby/upsert', {
          method: 'POST',
          body: JSON.stringify({
            code: this.code,
            hostName: this.hostName,
            year: this.year,
            turn: this.turn,
            colonies: this.colonies,
            pop: this.pop,
            viewers: this.spectators.size,
          }),
        }));
      }
    } catch (_) {}
  }

  scheduleLobby(remove = false) {
    const p = this.updateLobby(remove);
    if (this.state && typeof this.state.waitUntil === 'function') {
      this.state.waitUntil(p);
    }
  }

  broadcast(payload, includeHost = false) {
    const raw = JSON.stringify(payload);
    for (const ws of this.spectators) {
      try { ws.send(raw); } catch (_) { this.spectators.delete(ws); }
    }
    if (includeHost && this.hostWs) {
      try { this.hostWs.send(raw); } catch (_) {}
    }
  }

  async fetch(request) {
    if (request.headers.get('Upgrade') !== 'websocket') {
      return json({
        code: this.code,
        live: !!this.hostWs,
        hostName: this.hostName,
        year: this.year,
        turn: this.turn,
        colonies: this.colonies,
        viewers: this.spectators.size,
      });
    }

    const url = new URL(request.url);
    const code = cleanCode(url.searchParams.get('code'));
    const role = url.searchParams.get('role') === 'host' ? 'host' : 'spectator';

    const pair = new WebSocketPair();
    const [client, server] = Object.values(pair);
    server.accept();

    if (role === 'host') {
      const hostToken = String(url.searchParams.get('token') || '').slice(0, 64);
      const savedOwner = this.state ? await this.state.storage.get('ownerToken') : null;
      if (savedOwner && hostToken !== savedOwner) {
        server.send(JSON.stringify({ t: 'error', message: 'Not authorized to host this game URL.' }));
        server.close(1008, 'Forbidden');
        return new Response(null, { status: 101, webSocket: client });
      }
      if (!savedOwner && hostToken && this.state) {
        await this.state.storage.put('ownerToken', hostToken);
      }
      if (this.hostWs) {
        server.send(JSON.stringify({ t: 'error', message: 'Room already has an active host.' }));
        server.close(1008, 'Room occupied');
        return new Response(null, { status: 101, webSocket: client });
      }
      this.code = code;
      this.hostWs = server;
      this.hostName = String(url.searchParams.get('name') || 'Viceroy').slice(0, 24);
      this.seed = (Number(url.searchParams.get('seed')) >>> 0) || 1;
      this.isPublic = url.searchParams.get('public') !== '0';
      this.year = 1492;
      this.turn = 0;
      this.colonies = 0;
      this.pop = 0;
      this.latestCkpt = null;
      this.inputs = [];

      server.send(JSON.stringify({
        t: 'hosted',
        code: this.code,
        viewers: this.spectators.size,
      }));
      this.scheduleLobby(false);

      server.addEventListener('message', (ev) => {
        let msg;
        try { msg = JSON.parse(ev.data); } catch (_) { return; }
        if (!msg || typeof msg !== 'object') return;

        if (msg.t === 'in' && typeof msg.tok === 'string') {
          const item = { seq: Number(msg.seq || 0), tok: msg.tok.slice(0, 48) };
          this.inputs.push(item);
          if (this.inputs.length > 4000) this.inputs.shift();
          this.broadcast({ t: 'in', seq: item.seq, tok: item.tok });
        } else if (msg.t === 'ckpt' && typeof msg.b64 === 'string' && msg.b64.length < 180_000) {
          const seq = Number(msg.seq || 0);
          this.latestCkpt = {
            seq,
            slot: sanitizeSlot(msg.slot),
            b64: msg.b64,
          };
          this.inputs = this.inputs.filter((x) => x.seq > seq);
          if (msg.year !== undefined) this.year = Number(msg.year);
          if (msg.turn !== undefined) this.turn = Number(msg.turn);
          if (msg.colonies !== undefined) this.colonies = Number(msg.colonies);
          if (msg.pop !== undefined) this.pop = Number(msg.pop);
          this.scheduleLobby(false);
        } else if (msg.t === 'meta') {
          if (msg.year !== undefined) this.year = Number(msg.year);
          if (msg.turn !== undefined) this.turn = Number(msg.turn);
          if (msg.colonies !== undefined) this.colonies = Number(msg.colonies);
          if (msg.pop !== undefined) this.pop = Number(msg.pop);
          this.scheduleLobby(false);
          this.broadcast({
            t: 'meta',
            year: this.year,
            turn: this.turn,
            colonies: this.colonies,
            pop: this.pop,
          });
        } else if (msg.t === 'ping') {
          this.scheduleLobby(false);
          try { server.send(JSON.stringify({ t: 'pong', viewers: this.spectators.size })); } catch (_) {}
        }
      });

      const onHostGone = () => {
        if (this.hostWs === server) {
          this.hostWs = null;
          this.broadcast({ t: 'ended' });
          this.scheduleLobby(true);
        }
      };
      server.addEventListener('close', onHostGone);
      server.addEventListener('error', onHostGone);
    } else {
      if (!this.hostWs) {
        server.send(JSON.stringify({ t: 'error', message: 'Room is not live.' }));
        server.close(1000, 'Room offline');
        return new Response(null, { status: 101, webSocket: client });
      }
      this.spectators.add(server);
      server.send(JSON.stringify({
        t: 'init',
        code: this.code,
        hostName: this.hostName,
        seed: this.seed,
        year: this.year,
        turn: this.turn,
        colonies: this.colonies,
        pop: this.pop,
        viewers: this.spectators.size,
        ckpt: this.latestCkpt,
        inputs: this.inputs,
      }));
      this.broadcast({ t: 'viewers', count: this.spectators.size }, true);
      this.scheduleLobby(false);

      const onSpecGone = () => {
        if (this.spectators.delete(server)) {
          this.broadcast({ t: 'viewers', count: this.spectators.size }, true);
          this.scheduleLobby(false);
        }
      };
      server.addEventListener('close', onSpecGone);
      server.addEventListener('error', onSpecGone);
    }

    return new Response(null, { status: 101, webSocket: client });
  }
}

/* ── Persistent Server-Hosted Save Permalink Durable Object ────────────── */
export class SaveDO {
  constructor(state) {
    this.state = state;
  }

  async fetch(request) {
    const url = new URL(request.url);
    const id = cleanCode(url.searchParams.get('id'));

    if (request.method === 'GET') {
      const rec = await this.state.storage.get('save');
      if (!rec) return json({ error: 'Save not found' }, 404);
      const { writeToken, ...pub } = rec;
      return json(pub);
    }

    if (request.method === 'PUT' || request.method === 'POST') {
      let body;
      try { body = await request.json(); } catch (_) { return json({ error: 'Invalid JSON' }, 400); }
      if (!body || typeof body.b64 !== 'string' || body.b64.length > 200_000) {
        return json({ error: 'Invalid save payload' }, 400);
      }
      const existing = await this.state.storage.get('save');
      const token = String(body.writeToken || '');
      if (existing && existing.writeToken && existing.writeToken !== token) {
        return json({ error: 'Forbidden' }, 403);
      }
      const rec = {
        id,
        slot: sanitizeSlot(body.slot),
        year: body.year !== undefined ? Number(body.year) : (existing ? existing.year : 1492),
        turn: body.turn !== undefined ? Number(body.turn) : (existing ? existing.turn : 0),
        colonies: body.colonies !== undefined ? Number(body.colonies) : (existing ? existing.colonies : 0),
        pop: body.pop !== undefined ? Number(body.pop) : (existing ? existing.pop : 0),
        b64: body.b64,
        writeToken: existing ? existing.writeToken : token,
        updatedAt: Date.now(),
      };
      await this.state.storage.put('save', rec);
      return json({ ok: true, id, updatedAt: rec.updatedAt });
    }

    return json({ error: 'Method not allowed' }, 405);
  }
}
