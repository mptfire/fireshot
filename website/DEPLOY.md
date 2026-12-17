# Deploying the three Fireshot sites

**Status: DEPLOYED 2026-12-17** — all three live over HTTPS with Let's
Encrypt certificates: `fireshot.mptfire.de`, `getfireshot.mptfire.de`,
`staging.fireshot.mptfire.de`.

## DNS (owner, netcup CloudDNS, zone mptfire.de, TTL 86400)

| Host | Type | Target |
|---|---|---|
| fireshot | A | 178.254.39.208 |
| getfireshot | A | 178.254.39.208 |
| staging.fireshot | A | 178.254.39.208 |

## Server facts (ecoblu, 178.254.39.208, user billy, key ~/.ssh/oracle_key)

- Caddy runs in the Docker container `caddy` (compose project `matrix`,
  `restart: unless-stopped`).
- Caddyfile: `/opt/matrix/caddy/config/Caddyfile` (mounted as `/etc/caddy`).
- Compose: `/opt/matrix/docker-compose.yml`. Site roots are mounted
  read-only into the container, one mount per host.
- Site roots (owned `billy:billy`; `/srv` itself is root-owned, so `mkdir`
  needs sudo):
  - `/srv/fireshot.mptfire.de` ← `website/landing/`
  - `/srv/getfireshot.mptfire.de` ← `website/download/`
  - `/srv/staging.fireshot.mptfire.de` ← `website/staging/`
- HTTP → HTTPS is Caddy's automatic 308. All three send HSTS, CSP and the
  same header set as the nbrowserextstore sites; staging adds
  `X-Robots-Tag: noindex, nofollow`.

## Redeploying content (normal update)

```sh
cd ~/Blitzwolf/dev/fireshot
rsync -a --delete -e "ssh -i ~/.ssh/oracle_key" website/landing/  billy@178.254.39.208:/srv/fireshot.mptfire.de/
rsync -a --delete -e "ssh -i ~/.ssh/oracle_key" website/download/ billy@178.254.39.208:/srv/getfireshot.mptfire.de/
rsync -a --delete -e "ssh -i ~/.ssh/oracle_key" website/staging/  billy@178.254.39.208:/srv/staging.fireshot.mptfire.de/
```

No Caddy restart is needed for content: the roots are mounted read-only and
Caddy serves changed files immediately.

## First-time host setup (done 2026-12-17)

1. `sudo mkdir -p /srv/{fireshot,getfireshot,staging.fireshot}.mptfire.de`
   then `sudo chown billy:billy` the three dirs.
2. Append the three site blocks to `/opt/matrix/caddy/config/Caddyfile`
   (root `* /srv/<host>`, header block, `file_server`), validate with
   `docker exec caddy caddy validate --config /etc/caddy/Caddyfile`.
3. Add one read-only mount per host to the `caddy` service in
   `/opt/matrix/docker-compose.yml`:
   `- /srv/<host>:/srv/<host>:ro`.
4. `docker compose -f /opt/matrix/docker-compose.yml up -d caddy`
   (recreates the container with the mounts; ~ seconds of downtime).
   The certificate is then obtained automatically on the first HTTPS request.

Backups were kept next to both files as `*.bak.<timestamp>`.

## Verification

```sh
for h in fireshot getfireshot staging.fireshot; do
  curl -sS -o /dev/null -w "$h.mptfire.de: %{http_code} cert_ok=%{ssl_verify_result}\n" "https://$h.mptfire.de/"
done
# expected: 200 cert_ok=0 for all three; staging HTTP header x-robots-tag: noindex, nofollow
```
