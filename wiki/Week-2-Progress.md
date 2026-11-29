# Week 2 progress (02/12 – 08/12)

## Goals

- PostgreSQL container, private network and named volume.
- Multi-stage Dockerfile for the C++ application.
- Idempotent `start.sh`, `stop.sh`, `status.sh`, `reset.sh`.
- Database readiness with `pg_isready`.
- CRUD repository and CLI.
- Initial Docker Hub image.

## Completed

- [x] `sql/schema.sql` with constraints and indexes.
- [x] `Database` wrapper: connection retry, `withTransaction()` commit/rollback.
- [x] `StudentRepository`: create, findById, list, update, delete, count.
- [x] CLI parser with `--key value` and `--key=value`, aliases, flags.
- [x] Application commands: add, list, get, update, delete, help, version.
- [x] Output formatting (aligned table and details).
- [x] Structured logger (stderr + optional file).
- [x] Multi-stage Dockerfile, non-root `sis` user.
- [x] `scripts/lib/common.sh` shared helpers.
- [x] `start.sh` with network/volume reuse, `pg_isready`, schema re-apply,
      image build, app container recreation, smoke tests.
- [x] `stop.sh` and `reset.sh`.
- [x] `status.sh`.
- [x] `.env.example`.

## Idempotency

`start.sh` uses `docker inspect` before creating anything:

```bash
ensure_network "$NETWORK_NAME"
ensure_volume "$VOLUME_NAME"
```

The schema is safe to re-apply because every statement is
`CREATE ... IF NOT EXISTS`. Running `start.sh` twice exits with code 0.

## Scripts

| Script | Key behaviour |
|---|---|
| `start.sh` | create/reuse network+volume, wait for DB, build, run app |
| `stop.sh` | remove containers + network, keep volume |
| `reset.sh` | remove containers + network + volume |
| `status.sh` | show state of all resources |
| `push.sh` | tag and push `v1.0` + `latest` |

All scripts use:

```bash
set -euo pipefail
trap 'sis_on_error "$LINENO" "$?"' ERR
```

## Problems

| Problem | Solution |
|---|---|
| App started before PostgreSQL accepted connections | `pg_isready` loop + app connection retries |
| Existing volumes did not get the new schema | re-apply `schema.sql` on every `start.sh` |
| CLI is interactive but containers are long-running | `sleep infinity` + `./sis` wrapper using `docker exec` |
| Docker Hub runtime package name | Ubuntu 24.04 uses `libpqxx-7.8t64` |

## Next week

- Complete unit/integration tests.
- GitHub Actions pipeline.
- Docker Hub push and final documentation.
- Release `v1.0`.

## Check-in 09/12

Containers and Bash orchestration ready — done.
