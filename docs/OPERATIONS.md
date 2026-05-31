# Operations Runbook

## Deployment

1. Build and ship new image (`deploy.yml` can automate this).
2. On server:
   - `docker load -i url-shortener.tar`
   - `docker compose -f /opt/url-shortener/docker-compose.yml up -d --force-recreate`
3. Verify:
   - `curl -fsS https://<domain>/api/health`

## Backups

Daily backup command:

```bash
DB_PATH=/data/urls.db BACKUP_DIR=/backups RETENTION_DAYS=7 /opt/url-shortener/infra/backup.sh
```

Recommended cron entry:

```cron
0 2 * * * DB_PATH=/data/urls.db BACKUP_DIR=/backups RETENTION_DAYS=7 /opt/url-shortener/infra/backup.sh >> /var/log/url-shortener-backup.log 2>&1
```

## Restore Procedure

1. Stop app container.
2. Copy chosen backup over database file:
   - `cp /backups/urls-<timestamp>.db /data/urls.db`
3. Start container again.
4. Validate with health endpoint and sample redirect.

## Incident Checklist

- Check container status and restarts.
- Inspect recent logs for `error`, `500`, `429`, auth failures.
- Validate disk space (`df -h`) and DB file growth.
- Confirm backups exist and are recent.
