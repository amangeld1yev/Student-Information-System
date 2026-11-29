# Docker and Bash

## Docker resources

| Resource | Type | Created by | Removed by |
|---|---|---|---|
| `sis-net` | bridge network | `start.sh` | `stop.sh`, `reset.sh` |
| `sis-pgdata` | named volume | `start.sh` | `reset.sh` only |
| `sis-postgres` | container | `start.sh` | `stop.sh`, `reset.sh` |
| `sis-app` | container | `start.sh` | `stop.sh`, `reset.sh` |
| `sis-project-app:local` | image | `start.sh` | manual |

## Script responsibilities

### `start.sh`

- checks Docker;
- creates/reuses network and volume;
- starts PostgreSQL if stopped, creates it if missing;
- waits with `pg_isready` (timeout `PG_READY_TIMEOUT`);
- applies `sql/schema.sql` (idempotent);
- builds the image;
- recreates the app container with `sleep infinity`;
- runs `sis version` and `sis list` as smoke tests.

### `stop.sh`

Stops and removes both containers and the network. Keeps the volume.

### `reset.sh`

Calls the same removal logic and additionally deletes the volume. All data is
lost by design.

### `status.sh`

Shows containers, network, volume, database readiness, application version and
image information.

### `push.sh`

Tags the local image as `<DOCKERHUB_USER>/sis-project-app:<APP_TAG>` and
`:latest`, then pushes both. Uses `DOCKERHUB_TOKEN` with `--password-stdin`
when available.

## Idempotency techniques

```bash
docker network inspect "$name" >/dev/null 2>&1 || docker network create "$name"
docker volume  inspect "$name" >/dev/null 2>&1 || docker volume  create "$name"
```

- `CREATE TABLE IF NOT EXISTS`, `CREATE INDEX IF NOT EXISTS`;
- reuse a running PostgreSQL container instead of creating a duplicate;
- force-remove and recreate `sis-app` so new env vars/image are applied;
- guard every removal with an existence check.

## Error handling

```bash
set -euo pipefail
trap 'sis_on_error "$LINENO" "$?"' ERR
```

`sis_on_error` prints the script name, line number and exit code. The
readiness timeout also dumps the last PostgreSQL log lines.

## Environment

`load_env` sources `.env`, strips CRLF (Windows compatibility) and enables
auto-export. If `.env` is missing, it is created from `.env.example`.

## Why `sleep infinity`?

The CLI is interactive. One long-running app container plus `docker exec` is
faster and produces a single log stream, while still running on the private
network with the same environment.
