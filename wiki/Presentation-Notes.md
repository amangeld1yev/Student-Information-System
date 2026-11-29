# Presentation notes

Full materials:

- `docs/DEMO.md` — live demo steps and fallback plan
- `docs/PRESENTATION.md` — slide outline and 20 Q&A answers

## Timing

| Part | Minutes |
|---|---|
| Introduction and architecture | 2 |
| Live start + idempotency | 2 |
| CRUD demo | 3 |
| Validation, persistence, logs | 2 |
| Tests, CI, Docker Hub | 2 |
| Wrap-up | 1 |
| Q&A | 5 |

## Pre-demo checklist

```bash
./scripts/reset.sh
./scripts/start.sh
./scripts/start.sh
./scripts/status.sh
./sis list
```

Open tabs:

- GitHub → Actions (green run)
- GitHub → Issues / Pull Requests / Projects / Wiki
- Docker Hub image page
- README architecture diagram

## Key phrases

- "No Docker Compose — Bash scripts manage network, volume and readiness."
- "The database port is not published; containers talk over `sis-net`."
- "Every write runs in a transaction; constraint errors roll back."
- "`start.sh` is idempotent; we just ran it twice."
- "The named volume survives `stop.sh`; only `reset.sh` deletes data."
- "CI runs ShellCheck, unit, integration and Docker build jobs."

## If something fails

1. `./scripts/status.sh`
2. `docker logs --tail 50 sis-postgres`
3. `./scripts/reset.sh && ./scripts/start.sh`
4. If Docker is unavailable: show CI run, tests and recorded output.

Stay calm, explain what the command was supposed to do, and continue with the
next slide.
