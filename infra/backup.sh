#!/usr/bin/env bash
set -euo pipefail

DB_PATH="${DB_PATH:-/data/urls.db}"
BACKUP_DIR="${BACKUP_DIR:-/backups}"
RETENTION_DAYS="${RETENTION_DAYS:-7}"

mkdir -p "${BACKUP_DIR}"

TIMESTAMP="$(date -u +%Y%m%dT%H%M%SZ)"
OUT_FILE="${BACKUP_DIR}/urls-${TIMESTAMP}.db"

sqlite3 "${DB_PATH}" ".backup '${OUT_FILE}'"
find "${BACKUP_DIR}" -type f -name "urls-*.db" -mtime +"${RETENTION_DAYS}" -delete

echo "Backup created at ${OUT_FILE}"
