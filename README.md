# URL Shortener

Production-oriented URL shortener backend written in modern C++23.

## Features

- HTTP/REST backend using `http-server`
- JSON request/response handling with `json`
- SQLite persistence in WAL mode
- Short URL creation, redirect, update, delete, and list
- API key auth for management endpoints
- Basic per-IP rate limiting
- Structured request logging
- Docker + Docker Compose + Caddy setup
- CI/CD workflows for build/test and deployment

## Project Structure

- `src/` application code
- `tests/` unit/integration/e2e tests
- `infra/` Docker, compose, Caddy, backup scripts
- `sql/` SQL migrations and schema checkpoints
- `libs/` git submodules (`http-server`, `json`)

## Build Locally

```bash
git submodule update --init --recursive
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/url-shortener
```

Health check:

```bash
curl -s http://127.0.0.1:8080/api/health
```

## Environment Variables

Copy `.env.example` to `.env` and adjust values:

- `URL_SHORTENER_HOST`
- `URL_SHORTENER_PORT`
- `URL_SHORTENER_BASE_URL`
- `URL_SHORTENER_DB_PATH`
- `URL_SHORTENER_API_KEY`
- `URL_SHORTENER_MAX_ACTIVE_SESSIONS`
- `URL_SHORTENER_RATE_LIMIT_PER_MINUTE`
- `URL_SHORTENER_REDIRECT_RATE_LIMIT_PER_MINUTE`

## Run Tests

```bash
ctest --test-dir build --output-on-failure
```

E2E smoke test (server must already be running):

```bash
API_KEY=replace-with-at-least-16-chars BASE_URL=http://127.0.0.1:8080 ./tests/e2e/smoke_test.sh
```

## Run with Docker Compose

```bash
cp .env.example .env
docker compose -f infra/docker-compose.yml up -d --build
```

## Backup and Restore

Create backup:

```bash
DB_PATH=/data/urls.db BACKUP_DIR=/backups ./infra/backup.sh
```

Restore example:

```bash
cp /backups/urls-<timestamp>.db /data/urls.db
```

## Security Notes

- Deploy behind TLS reverse proxy (Caddy in `infra/Caddyfile`)
- Keep API key secret and rotate regularly
- Restrict admin API access via firewall/IP rules when possible
- Monitor logs for abuse patterns and 429 spikes
