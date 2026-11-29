# Architecture

## 1. Goals and constraints

| Goal | Constraint |
|---|---|
| Persistent student records | PostgreSQL in its own container |
| Reproducible runtime | Custom C++ image built from this repository |
| No Docker Compose | All orchestration in Bash |
| Safe restart | `start.sh` must be idempotent |
| Data survives restarts | Named volume, removed only by `reset.sh` |
| Private communication | User-defined bridge network with DNS |
| Testability | Repository layer separated from CLI and connection handling |

## 2. Components

```mermaid
flowchart TB
    subgraph Host["Host (Ubuntu / WSL2)"]
        U["User"]
        S["scripts/*.sh"]
        W["sis wrapper"]
    end

    subgraph Net["Docker network: sis-net (bridge)"]
        A["sis-app<br/>Ubuntu 24.04<br/>/usr/local/bin/sis"]
        P["sis-postgres<br/>postgres:16-alpine<br/>:5432"]
    end

    V[("sis-pgdata<br/>named volume")]

    U -->|commands| W
    U -->|start/stop/reset/status/push| S
    W -->|docker exec -i| A
    A -->|libpqxx / SQL| P
    P --- V
    S -->|docker network / run / stop| Net
```

### C++ layers

```text
main.cpp
  └── Application          command dispatch, exit codes, user messages
        ├── CliParser      argv -> command + options
        ├── Validation     field rules, normalisation
        ├── Output         table and detail rendering
        ├── Logger         timestamped stderr/file logging
        └── StudentRepository
              └── Database  libpqxx connection + transaction helper
```

| Layer | Responsibility | Files |
|---|---|---|
| Presentation | Parse CLI, format output, map errors to exit codes | `src/app`, `src/cli` |
| Domain | Student entity and validation rules | `include/model`, `src/util/Validation.cpp` |
| Persistence | Parameterised SQL and transactions | `src/repository`, `src/db` |
| Cross-cutting | Configuration and logging | `src/app/Config.cpp`, `src/util/Logger.cpp` |

The repository has no knowledge of the CLI, and the CLI has no SQL. This keeps
the integration tests focused on database behaviour and the unit tests free of
a database.

## 3. Startup sequence (`scripts/start.sh`)

```mermaid
sequenceDiagram
    participant S as start.sh
    participant D as Docker
    participant P as sis-postgres
    participant A as sis-app

    S->>D: docker info (daemon check)
    S->>D: ensure network sis-net
    S->>D: ensure volume sis-pgdata
    S->>D: run/start sis-postgres
    loop until ready or timeout
        S->>P: pg_isready -U sis -d sis
    end
    S->>P: psql < sql/schema.sql (idempotent)
    S->>D: docker build -t sis-project-app:local
    S->>D: remove old sis-app (if any)
    S->>D: run sis-app with sleep infinity
    S->>A: docker exec sis version
    S->>A: docker exec sis list
```

### Idempotency matrix

| Resource | Existing state | Action |
|---|---|---|
| Network `sis-net` | exists | reuse, log |
| Volume `sis-pgdata` | exists | reuse, log |
| `sis-postgres` | running | reuse |
| `sis-postgres` | stopped | `docker start` |
| `sis-postgres` | missing | `docker run` |
| Schema | partially applied | `CREATE TABLE/INDEX IF NOT EXISTS` |
| Image | exists | rebuilt from current source |
| `sis-app` | exists | force-removed and recreated |
| `sis-app` | missing | created |

Every command is guarded, so a second `start.sh` run is a no-op apart from a
rebuild and container recreation.

## 4. Request flow: `sis add`

```mermaid
sequenceDiagram
    participant U as User
    participant W as ./sis
    participant A as sis-app
    participant R as StudentRepository
    participant DB as PostgreSQL

    U->>W: add --id 1001 ...
    W->>A: docker exec -i sis-app sis add ...
    A->>A: parse, normalise, validate
    A->>R: create(student)
    R->>DB: BEGIN
    R->>DB: INSERT ... RETURNING ...
    alt success
        DB-->>R: row
        R->>DB: COMMIT
        R-->>A: Student
        A-->>U: "Student created successfully."
    else constraint violation / error
        DB-->>R: SQL error
        R->>DB: ROLLBACK
        R-->>A: DuplicateEmailError / RepositoryError
        A-->>U: message + exit code 1
    end
```

## 5. Transactions

`Database::withTransaction()` is the only write path:

```cpp
pqxx::work txn(connection());
try {
    auto result = fn(txn);
    txn.commit();
    return result;
} catch (...) {
    txn.abort();
    throw;
}
```

- `add`, `update`, `delete` each execute inside one transaction.
- A constraint violation (for example duplicate e-mail, SQLSTATE `23505`)
  aborts the transaction, so no partial row is written.
- The integration test `repository_transaction_rolls_back_on_error` inserts a
  duplicate inside a transaction and verifies that the table is unchanged.
- Reads (`list`, `get`) also use a transaction for a consistent snapshot.

## 6. Error model

| Exception | Source | Exit code | User-facing message |
|---|---|---|---|
| `CliError` | argument parser / application | 2 | usage error + hint |
| `ValidationError` | validation layer | 2 | field-specific message |
| `DuplicateEmailError` | repository (`23505`) | 1 | e-mail already exists |
| `RepositoryError` | repository | 1 | operation failed |
| `DatabaseError` | connection layer | 4 | cannot connect |
| `ConfigurationError` | environment parsing | 2 | invalid `.env` value |
| `std::exception` | unexpected | 1 | `Unexpected error: ...` |

SQL is always parameterised (`$1`, `$2`, ...), so validation is a usability
feature, not the only line of defence against malformed input.

## 7. Validation and normalisation

Normalisation happens before validation:

- names and surnames are trimmed;
- departments are trimmed and upper-cased (`cse` → `CSE`);
- e-mails are trimmed and lower-cased (`Ali@School.EDU` → `ali@school.edu`).

Rules mirror the database constraints, with clearer messages. The database
still enforces `PRIMARY KEY`, `UNIQUE`, `NOT NULL`, length limits and
`CHECK (id > 0)`.

## 8. Networking and storage

- **Network:** user-defined bridge `sis-net`. Docker's embedded DNS resolves
  the container name `sis-postgres`, so the app uses `DB_HOST=sis-postgres`.
- **No published database port.** PostgreSQL is reachable only from the
  network. This reduces the attack surface and avoids host port conflicts.
- **Volume:** `sis-pgdata` is mounted at `/var/lib/postgresql/data`.
  `stop.sh` keeps it; `reset.sh` removes it.
- **Initialisation:** `sql/schema.sql` is mounted read-only into
  `/docker-entrypoint-initdb.d` (first start) and re-applied by `start.sh`
  (every start), which handles volumes created by older versions.

## 9. Docker image

Two-stage build:

1. **Builder** (`ubuntu:24.04`) — installs `build-essential`, `cmake`,
   `pkg-config`, `libpqxx-dev`; compiles with CMake in `Release` mode; installs
   the binary to `/opt/sis`.
2. **Runtime** (`ubuntu:24.04`) — installs only `libpq5`,
   `libpqxx-7.8t64` and CA certificates; copies the binary; creates a
   non-root user `sis`; sets `ENTRYPOINT ["/usr/local/bin/sis"]`.

The runtime container does not contain a compiler, CMake, source code or test
binaries. It runs as UID `sis`, not root.

The CLI is interactive, so `start.sh` overrides the entrypoint with
`/bin/sleep infinity`. The `sis` wrapper then uses `docker exec`. This avoids
starting a new container per command (faster demos, one stable log stream) and
still satisfies "runs the application container on the same network".

## 10. Configuration precedence

1. `DATABASE_URL` (complete libpq URI) — highest priority.
2. `DB_HOST`, `DB_PORT`, `DB_NAME`, `DB_USER`, `DB_PASSWORD`.
3. `POSTGRES_DB`, `POSTGRES_USER`, `POSTGRES_PASSWORD`.
4. Built-in defaults (`localhost:5432/sis`).

The container is started with explicit `DB_*` variables derived from `.env`,
so behaviour is identical locally and in CI.

## 11. Testing strategy

| Level | Scope | Database | Location |
|---|---|---|---|
| Unit | validation, parser, logger, output, model | no | `tests/test_*.cpp` |
| Integration | CRUD, filters, constraints, rollback | yes | `tests/integration/` |
| Smoke | image starts and prints version | no | CI `docker-build` job |
| End-to-end | scripts + containers + CLI | yes | manual / demo |

The integration binary skips itself when `SIS_TEST_DATABASE_URL` is absent,
which keeps local and CI unit runs fast.

## 12. Design decisions

| Decision | Rationale |
|---|---|
| No Docker Compose | Explicit assignment constraint |
| Bash + `set -euo pipefail` + `trap` | Fail fast and report the failing line |
| `pg_isready` loop | Avoids race between container start and first query |
| Schema re-applied every start | Idempotent; repairs old volumes |
| `sleep infinity` + `docker exec` | Interactive CLI without a container per command |
| Parameterised SQL | Prevents injection and quoting bugs |
| App-level validation + DB constraints | Good messages and defence in depth |
| Custom test harness | No network dependency, works offline |
| Non-root runtime user | Basic container hardening |

## 13. Limitations and future work

- Single-user CLI; no authentication or roles.
- No connection pool (one process, one connection).
- No pagination beyond `--limit`.
- Logs are plain text, not structured JSON.
- No metrics or tracing.
- Possible extensions: REST API, role-based access, audit table, Prometheus
  metrics, GitHub Container Registry mirror.
