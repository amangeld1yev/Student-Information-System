# Presentation Outline and Q&A

Recommended duration: **12–15 minutes** presentation + **5 minutes** Q&A.
Aim for 14–16 slides; do not read the slides.

> A ready-to-export deck is in [`docs/SLIDES.md`](SLIDES.md). Open it with the
> **Marp for VS Code** extension and use *Marp: Export slide deck* → PDF.

---

## Slide 1 — Title

- Student Information System with Docker Containers
- System Programming term project
- Your name, student number, date
- GitHub repository + Docker Hub link (short URLs)

## Slide 2 — Problem and scope

- Manage student records: id, name, surname, department, e-mail.
- C++17 CLI, PostgreSQL, two containers, private network, named volume.
- No Docker Compose — Bash orchestration only.
- Deliverables: CRUD, transactions, validation, logging, tests, CI, public
  image, documentation.

## Slide 3 — Architecture

Show the diagram from `README.md`:

- `sis-app` (custom C++ image) ↔ `sis-net` ↔ `sis-postgres` (official image).
- `sis-pgdata` named volume.
- `scripts/*.sh` create/start/stop the resources.
- `./sis` wrapper = `docker exec -i sis-app sis ...`.

## Slide 4 — Data model

```sql
CREATE TABLE students (
  id          BIGINT PRIMARY KEY CHECK (id > 0),
  name        VARCHAR(50) NOT NULL,
  surname     VARCHAR(50) NOT NULL,
  department  VARCHAR(10) NOT NULL,
  email       VARCHAR(254) NOT NULL UNIQUE,
  created_at  TIMESTAMPTZ NOT NULL DEFAULT NOW(),
  updated_at  TIMESTAMPTZ NOT NULL DEFAULT NOW()
);
```

- Indexes on `department` and lower-cased name/surname.
- Constraints are the last line of defence.

## Slide 5 — C++ design

```text
main → Application → CliParser / Validation / Output
                   → StudentRepository → Database (libpqxx)
                   → Logger
```

- Presentation / domain / persistence separation.
- `StudentRepository` contains SQL; `Application` contains no SQL.
- Testable without a database (unit) and with one (integration).

## Slide 6 — CRUD and parameterised SQL

```cpp
txn.exec_params(
  "INSERT INTO students (id, name, surname, department, email) "
  "VALUES ($1, $2, $3, $4, $5) RETURNING ...",
  student.id, student.name, student.surname,
  student.department, student.email);
```

- `add`, `list`, `get`, `update`, `delete`.
- Updates use `COALESCE(NULLIF($n, ''), column)` to change only given fields.
- `ILIKE` for case-insensitive search.

## Slide 7 — Transactions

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

- All writes go through `withTransaction()`.
- Duplicate e-mail → SQLSTATE `23505` → rollback → friendly error.
- Integration test proves rollback leaves the table unchanged.

## Slide 8 — Validation and errors

- Id: positive, ≤ 12 digits.
- Names: 1–50, start with letter, letters/spaces/`-`/`'`.
- Department: 2–10 alphanumeric, normalised to upper case.
- E-mail: regex + length, normalised to lower case.
- Exit codes: `0` success, `1` runtime, `2` usage/validation, `3` not found,
  `4` database.

## Slide 9 — Logging

- `2025-11-25T12:00:00Z [INFO] Created student 1001 (ali@school.edu).`
- stderr + optional file (`SIS_LOG_FILE`).
- Levels: debug/info/warn/error; configurable via `SIS_LOG_LEVEL`.
- `docker logs sis-app` for operations.

## Slide 10 — Dockerfile

- Multi-stage: builder (CMake + libpqxx-dev) → runtime (libpq5 + libpqxx).
- No compiler or source in the final image.
- Non-root user `sis`.
- `ENTRYPOINT ["/usr/local/bin/sis"]`.

## Slide 11 — Bash orchestration and idempotency

| Script | Effect |
|---|---|
| `start.sh` | network, volume, PostgreSQL, `pg_isready`, schema, build, app, smoke tests |
| `stop.sh` | remove containers + network, keep volume |
| `reset.sh` | remove containers + network + volume |
| `status.sh` | containers/network/volume/DB/image |
| `push.sh` | tag + push `v1.0` and `latest` |

- `set -euo pipefail`, `trap ... ERR`, guarded `docker inspect`.
- `start.sh` run twice = no error (demonstrated live).

## Slide 12 — Testing

- 20+ unit tests: validation, parser, logger, output, model.
- 7 integration tests: create/find, duplicate e-mail, partial update, delete,
  filters, missing rows, transaction rollback.
- `ctest -R unit`, `ctest -R integration`.
- Integration test skips cleanly without `SIS_TEST_DATABASE_URL`.

## Slide 13 — CI/CD

- GitHub Actions on push/PR to `main`/`develop`.
- Jobs: ShellCheck → build + unit → integration (PostgreSQL service) →
  Docker build + smoke test → publish on `v*` tags.
- Secrets: `DOCKERHUB_USERNAME`, `DOCKERHUB_TOKEN`.

## Slide 14 — Demo evidence

- Screenshot/terminal output of add/list/update/delete.
- `status.sh` output.
- Green Actions run.
- Public Docker Hub page with `v1.0` and `latest`.

## Slide 15 — Challenges and lessons

- Race between PostgreSQL start and first query → `pg_isready` loop + retries.
- Keeping `start.sh` idempotent → inspect/reuse instead of blind create.
- Schema on existing volumes → re-apply idempotent SQL every start.
- Testing SQL without a DB → separate unit and integration suites.
- Container lifecycle for an interactive CLI → `sleep infinity` + `exec`.

## Slide 16 — Future work and Q&A

- REST API, roles/authentication, audit table, pagination, metrics.
- Thank you — questions.

---

## Q&A preparation

**1. Why did you not use Docker Compose?**
The assignment explicitly forbids it. The Bash scripts also demonstrate
resource management, readiness checks and idempotency directly.

**2. Why libpqxx instead of raw libpq?**
libpqxx provides RAII connections, typed results and transaction classes
(`pqxx::work`), which makes commit/rollback and parameter binding safer and
more readable.

**3. How do you know PostgreSQL is ready?**
`start.sh` polls `pg_isready -U <user> -d <db>` inside the container until it
succeeds or `PG_READY_TIMEOUT` expires. The application also retries the
connection with backoff.

**4. What does idempotent mean here?**
Running `start.sh` repeatedly leaves the system in the same working state. It
checks for the network/volume/container and reuses them, applies
`CREATE ... IF NOT EXISTS`, rebuilds the image and recreates the app
container.

**5. Volume or bind mount?**
A named volume (`sis-pgdata`) managed by Docker. It is portable, has the right
permissions for the PostgreSQL user and survives `stop.sh`; only `reset.sh`
removes it.

**6. What happens if the database is down?**
The application retries `SIS_DB_CONNECT_ATTEMPTS` times, then exits with code
`4` and a `DatabaseError` message. No partial writes occur.

**7. How does rollback work?**
`Database::withTransaction()` calls `txn.commit()` only after the lambda
succeeds. Any exception triggers `txn.abort()` and rethrows, so PostgreSQL
rolls back.

**8. How do you handle duplicate e-mail addresses?**
The column is `UNIQUE`; the repository catches SQLSTATE `23505` and throws
`DuplicateEmailError`, which the CLI prints as a friendly message with exit
code `1`.

**9. How do you prevent SQL injection?**
All values are passed as parameters (`$1`, `$2`, ...) via `exec_params`; no
user input is concatenated into SQL. Dynamic update logic only chooses column
names from a fixed set.

**10. Why does the app container run `sleep infinity`?**
The CLI is interactive. Keeping one container alive and using `docker exec`
avoids creating a container per command, keeps logs in one place and makes
demos fast. It still runs on the same private network.

**11. Why a non-root user in the image?**
If the process is compromised, it does not have root inside the container.
The Dockerfile creates the `sis` user and owns `/var/log/sis`.

**12. How are unit and integration tests different?**
Unit tests exercise pure logic (validation, parser, output, logger) with no
database. Integration tests use a real PostgreSQL database and verify SQL,
constraints and rollback.

**13. Why a custom test harness?**
It removes external dependencies (no network fetch of GoogleTest/Catch2), so
the build works offline and in restricted CI environments. It is small and
sufficient for the required assertions.

**14. How do integration tests avoid interfering with each other?**
Each test creates its own `Database`/`StudentRepository` and truncates the
table at the start. In CI the job uses a dedicated `sis_test` database.

**15. What does the CI pipeline verify?**
ShellCheck, CMake build, unit tests, integration tests against PostgreSQL,
Docker image build and a smoke test. Tagged builds publish to Docker Hub.

**16. How are secrets handled?**
`.env` is git-ignored. CI uses GitHub repository secrets. The Docker Hub
password is a scoped access token passed via `--password-stdin`, not a
command-line argument.

**17. Why upper-case departments and lower-case e-mails?**
Normalisation makes filters, uniqueness and comparisons predictable. The
database stores canonical values regardless of how the user typed them.

**18. How would you scale this?**
Add a connection pool, a REST API, pagination, indexes for search, multiple
app replicas behind a load balancer and a managed PostgreSQL instance. The
repository layer already isolates SQL.

**19. What was the hardest part?**
Making startup reliable and idempotent: the database needs time, the schema
must exist on reused volumes, and the app container must be recreated without
losing data. The readiness loop, retry logic and schema re-application solved
it.

**20. What would you improve with more time?**
Structured JSON logs, audit history, role-based access, pagination, metrics,
and a GitHub Container Registry mirror.

---

## Demo failure recovery

If the live demo fails, stay calm and narrate:

1. `./scripts/status.sh` — identify which resource is unhealthy.
2. `docker logs sis-postgres` — show the actual error.
3. `./scripts/reset.sh && ./scripts/start.sh` — clean restart.
4. If Docker itself is unavailable, show the CI run, test output and recorded
   terminal session; explain the architecture and code instead.
