# Colonization Live Spectator Relay (Cloudflare Workers + Durable Objects)

Zero-asset WebSocket relay for spectating live Colonization games by streaming deterministic inputs + periodic `.SAV` checkpoints.

## Deploy (free tier)

```bash
cd relay
npx wrangler login
npx wrangler deploy
```

Wrangler prints your worker URL (e.g. `https://colonize-relay.<your-subdomain>.workers.dev`).

## Connect the GitHub Pages frontend

Either:
- Set `DEFAULT_RELAY_URL` in `web/app.js` to your `https://colonize-relay.<subdomain>.workers.dev` URL, or
- Pass `?relay=https://colonize-relay.<subdomain>.workers.dev` in the URL for instant testing.

## Local dev

```bash
cd relay
npx wrangler dev --port 8787
```

Then open the web UI with `?relay=http://localhost:8787`.
