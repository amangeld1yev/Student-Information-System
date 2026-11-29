---
marp: true
title: Student Information System with Docker Containers
author: YOUR NAME
theme: default
paginate: true
---

<!--
How to use this file
====================
1. Install the "Marp for VS Code" extension.
2. Open this file and press Ctrl+Shift+P -> "Marp: Export slide deck".
3. Choose PDF and save as slides.pdf next to this file.
The source is plain Markdown, so it also opens in any editor.
-->

# Student Information System
## C++17 CLI · PostgreSQL · Docker · Bash

**YOUR NAME** — Student number `STUDENTNUMBER`

System Programming term project — December 2025

GitHub: `github.com/YOUR_GITHUB_USERNAME/sis-project`
Docker Hub: `hub.docker.com/r/YOUR_DOCKERHUB_USERNAME/sis-project-app`

---

## Problem and scope

Manage student records: **id, name, surname, department, e-mail**.

- Modern C++17 CLI with libpqxx
- PostgreSQL in the official container
- Custom C++ application container
- Private network, named volume, no Docker Compose
- Bash orchestration, tests, CI/CD, public image

Deliverables: CRUD, transactions, validation, logging, documentation.

---

## Architecture

```
Host (Ubuntu / WSL2)
  ├── ./scripts/*.sh      start · stop · reset · status · push
  └── ./sis               wrapper -> docker exec -i sis-app sis ...
        │
   Docker network: sis-net (private bridge)
        ├── sis-app       custom image, Ubuntu 24.04, non-root
        └── sis-postgres  postgres:16-alpine
                └── volume sis-pgdata
```

- DNS: the app reaches the database as `sis-postgres:5432`
- **Port 5432 is never published to the host**

---

## Data model

```sql
CREATE TABLE students (
    id          BIGINT       PRIMARY KEY CHECK (id > 0),
    name        VARCHAR(50)  NOT NULL CHECK (btrim(name) <> ''),
    surname     VARCHAR(50)  NOT NULL CHECK (btrim(surname) <> ''),
    department  VARCHAR(10)  NOT NULL CHECK (btrim(department) <> ''),
    email       VARCHAR(254) NOT NULL UNIQUE CHECK (btrim(email) <> ''),
    created_at  TIMESTAMPTZ  NOT NULL DEFAULT NOW(),
    updated_at  TIMESTAMPTZ  NOT NULL DEFAULT NOW()
);
```

Indexes on `department` and `lower(name), lower(surname)`.

---

## C++ design

```
main
 └── Application        commands, help, exit codes
      ├── CliParser     argv -> command + options
      ├── Validation    rules + normalisation
      ├── Output        tables and details
      ├── Logger        timestamped stderr/file log
      └── StudentRepository
            └── Database   libpqxx connection + transactions
```

- CLI layer contains **no SQL**
- Repository layer contains **all SQL**
- Unit tests need no database; integration tests use a real one

---

## CRUD with parameterised SQL

```cpp
const pqxx::result result = txn.exec_params(
    "INSERT INTO students (id, name, surname, department, email) "
    "VALUES ($1, $2, $3, $4, $5) "
    "RETURNING id, name, surname, department, email, "
    "          created_at::text, updated_at::text",
    student.id, student.name, student.surname,
    student.department, student.email);
```

- `add`, `list`, `get`, `update`, `delete`
- Partial update: `COALESCE(NULLIF($n, ''), column)`
- Search: `ILIKE '%' || $n || '%'`

---

## Transactions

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

- Every write goes through `withTransaction()`
- Duplicate e-mail → SQLSTATE `23505` → rollback → friendly message
- Integration test proves the table is unchanged after a failed insert

---

## Validation and error handling

| Field | Rule |
|---|---|
| `id` | positive integer, ≤ 12 digits |
| `name`, `surname` | 1–50, start with a letter, `-` and `'` allowed |
| `department` | 2–10 alphanumeric, stored upper-case |
| `email` | `name@example.com`, ≤ 254, stored lower-case |

Exit codes: `0` success · `1` runtime · `2` usage · `3` not found ·
`4` database.

Database constraints remain the final guarantee.

---

## Logging

```
2025-11-25T12:00:00Z [INFO] Connected to PostgreSQL (sis-postgres:5432/sis).
2025-11-25T12:00:01Z [INFO] Created student 1001 (ali@school.edu).
```

- Levels: `debug`, `info`, `warn`, `error` via `SIS_LOG_LEVEL`
- stderr, optional file via `SIS_LOG_FILE`
- Inspect with `docker logs sis-app`

---

## Docker image

```dockerfile
FROM ubuntu:24.04 AS builder
RUN apt-get install build-essential cmake pkg-config libpqxx-dev
RUN cmake -DCMAKE_BUILD_TYPE=Release -DSIS_BUILD_TESTS=OFF .. && cmake --build .

FROM ubuntu:24.04 AS runtime
RUN apt-get install libpq5 libpqxx-7.8t64
COPY --from=builder /opt/sis/bin/sis /usr/local/bin/sis
USER sis
ENTRYPOINT ["/usr/local/bin/sis"]
```

- No compiler, CMake or source code in the final image
- Runs as unprivileged user `sis`

---

## Bash orchestration

| Script | Responsibility |
|---|---|
| `start.sh` | network, volume, PostgreSQL, `pg_isready`, schema, build, app, smoke tests |
| `stop.sh` | remove containers + network, **keep** volume |
| `reset.sh` | remove containers + network + **volume** |
| `status.sh` | containers, network, volume, DB readiness, image |
| `push.sh` | tag and push `v1.0` + `latest` to Docker Hub |

`set -euo pipefail`, `trap` for errors and exit cleanup, guarded `docker
inspect` checks → **idempotent**.

---

## Tests

- **30 unit assertions** without a database: validation, CLI parser, logger,
  output, model
- **7 integration tests** with PostgreSQL: create/find, duplicate e-mail,
  partial update, delete, filters, missing rows, rollback
- `ctest -R unit` · `ctest -R integration`
- Integration suite prints `[SKIP]` when `SIS_TEST_DATABASE_URL` is unset

---

## CI/CD

GitHub Actions on pushes and pull requests to `main` / `develop`:

```
ShellCheck  →  build + unit tests  →  integration (PostgreSQL 16)
            →  Docker build + smoke test  →  publish on v* tags
```

- Secrets: `DOCKERHUB_USERNAME`, `DOCKERHUB_TOKEN`
- Tag `v1.0` publishes `v1.0` and `latest`

---

## Demo evidence

```console
$ ./scripts/start.sh
[ OK ] PostgreSQL is ready.
[ OK ] Database schema is up to date.
[ OK ] Started application container 'sis-app'.
[ OK ] Application can reach PostgreSQL.

$ ./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
Student created successfully.
ID: 1001  Name: Ali  Surname: Yilmaz  Department: CSE
```

Show: `list`, `update`, `delete`, `status.sh`, green Actions run, Docker Hub.

---

## Challenges and lessons

| Challenge | Solution |
|---|---|
| Database accepts connections before it is ready | `pg_isready` loop + app retries |
| Partial startup on failure | guarded creation + exit cleanup trap |
| Old volumes lack the new schema | re-apply idempotent schema on every start |
| Testing SQL without a database | separate unit and integration suites |
| Interactive CLI in a container | `sleep infinity` + `docker exec` |

---

## Future work

- REST API and role-based access
- Audit table and pagination
- Structured JSON logs and metrics
- GitHub Container Registry mirror
- Connection pooling

**Thank you — questions?**
