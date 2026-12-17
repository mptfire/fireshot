# Deploying the three Fireshot sites

## DNS (already added by the owner)

Zone: mptfire.de (assumed from the CCP paste — confirm). TTL 86400:

| Host | Type | Target |
|---|---|---|
| fireshot | A | 178.254.39.208 |
| getfireshot | A | 178.254.39.208 |
| staging.fireshot | A | 178.254.39.208 |

## Vhost roots

| Site | Root in this repo | Server path (suggestion) |
|---|---|---|
| fireshot.mptfire.de | `website/landing/` | /var/www/fireshot/landing |
| getfireshot.mptfire.de | `website/download/` | /var/www/fireshot/download |
| staging.fireshot.mptfire.de | `website/staging/` | /var/www/fireshot/staging |

Each directory is self-contained (its own `assets/`), so any of them can be
served as a vhost root directly.

## Server stack — CONFIRMED Caddy (probed 2026-12-17)

`178.254.39.208` runs **Caddy** (Server header on the 308 redirects;
firemolly.mptfire.de is served by it). Caddy auto-obtains Let's Encrypt
certificates for any hostname added to the Caddyfile, so the deploy is:
upload the three roots, add three site blocks, reload.

## Upload

```sh
ssh USER@178.254.39.208 'mkdir -p /srv/fireshot/{landing,download,staging}'
rsync -a --delete website/landing/  USER@178.254.39.208:/srv/fireshot/landing/
rsync -a --delete website/download/ USER@178.254.39.208:/srv/fireshot/download/
rsync -a --delete website/staging/  USER@178.254.39.208:/srv/fireshot/staging/
```

## Caddyfile (append + reload)

```caddyfile
fireshot.mptfire.de {
    root * /srv/fireshot/landing
    file_server
}
getfireshot.mptfire.de {
    root * /srv/fireshot/download
    file_server
}
staging.fireshot.mptfire.de {
    root * /srv/fireshot/staging
    file_server
}
```

```sh
# systemd install:      systemctl reload caddy
# docker install:       docker exec <caddy> caddy reload --config /etc/caddy/Caddyfile
# validate first:       caddy validate --config /etc/caddy/Caddyfile
```

Certificates are automatic (ACME HTTP-01; port 80 already redirects). The
staging site is `noindex, nofollow` with a disallow-all robots.txt and can
additionally sit behind basic auth or an IP allowlist.

## nginx (alternative, only if Caddy is replaced)

```nginx
server {
    listen 80;
    server_name fireshot.mptfire.de;
    root /var/www/fireshot/landing;
    index index.html;
}
# repeat for getfireshot.mptfire.de -> .../download
# and        staging.fireshot.mptfire.de -> .../staging
```

```sh
certbot --nginx -d fireshot.mptfire.de -d getfireshot.mptfire.de -d staging.fireshot.mptfire.de
```
