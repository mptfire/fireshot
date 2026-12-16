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

## Upload

```sh
rsync -a --delete website/landing/  USER@178.254.39.208:/var/www/fireshot/landing/
rsync -a --delete website/download/ USER@178.254.39.208:/var/www/fireshot/download/
rsync -a --delete website/staging/  USER@178.254.39.208:/var/www/fireshot/staging/
```

## nginx (suggested)

```nginx
server {
    listen 80;
    server_name fireshot.mptfire.de;
    root /var/www/fireshot/landing;
    index index.html;
}
# repeat with server_name getfireshot.mptfire.de  -> root .../download
# and        server_name staging.fireshot.mptfire.de -> root .../staging
```

Then TLS:

```sh
certbot --nginx -d fireshot.mptfire.de -d getfireshot.mptfire.de -d staging.fireshot.mptfire.de
```

Staging is `noindex, nofollow` and ships a `robots.txt` that disallows all;
while still private it can additionally sit behind basic auth or an IP
allowlist.

**Not assumed:** the stack on 178.254.39.208. Match however firemolly is
served there (nginx, Caddy, Docker) and adapt; the pages are plain static
files with no build step.
