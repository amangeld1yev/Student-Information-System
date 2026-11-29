# FAQ

### Why PostgreSQL and not SQLite?

The assignment requires PostgreSQL in its own container. It also allows
demonstrating networking, volumes, readiness checks and real SQL constraints.

### Why libpqxx?

It is the standard C++ client for PostgreSQL, provides RAII connections and
transaction objects (`pqxx::work`) and supports parameterised queries.

### Why no Docker Compose?

The assignment explicitly forbids `docker-compose.yml`. Bash scripts make the
orchestration steps explicit and testable.

### How is data preserved?

The named volume `sis-pgdata` is mounted at `/var/lib/postgresql/data`.
`stop.sh` removes containers but keeps the volume; `reset.sh` deletes it.

### How do you guarantee `start.sh` is idempotent?

Every resource is checked before creation (`docker network/volume inspect`),
the schema uses `IF NOT EXISTS`, a running database is reused, and the app
container is recreated deterministically.

### What happens if PostgreSQL is not ready?

`start.sh` polls `pg_isready` up to `PG_READY_TIMEOUT` seconds. The application
also retries the connection (`SIS_DB_CONNECT_ATTEMPTS`).

### How are transactions implemented?

All writes go through `Database::withTransaction()`, which commits on success
and aborts/rethrows on any exception.

### How is SQL injection prevented?

All values are passed as bind parameters through `exec_params`. No user input
is concatenated into SQL.

### Why is the e-mail unique?

`email VARCHAR(254) NOT NULL UNIQUE`. The repository translates SQLSTATE
`23505` into a friendly `DuplicateEmailError`.

### Why normalize department and e-mail?

Departments are upper-cased and e-mails lower-cased so filters and uniqueness
behave consistently regardless of input casing.

### Why does the app container run `sleep infinity`?

The CLI is interactive; one persistent container with `docker exec` avoids
starting a container per command and keeps logs in one place.

### Is the database port exposed?

No. Only containers on `sis-net` can reach PostgreSQL. This avoids host port
conflicts and reduces exposure.

### How are secrets handled?

`.env` is git-ignored. CI uses GitHub secrets. `push.sh` accepts
`DOCKERHUB_TOKEN` via stdin.

### How do integration tests get a database?

Locally: a disposable `postgres:16-alpine` container. In CI: a GitHub Actions
service container with a health check and `sql/schema.sql` applied by `psql`.

### What happens without `SIS_TEST_DATABASE_URL`?

Integration tests print `[SKIP]` and exit 0, so unit-test jobs work without a
database.

### Why a custom test framework?

No external dependency and no network access during builds. It supports
`SIS_CHECK`, `SIS_CHECK_EQ` and `SIS_CHECK_THROWS`.

### How is the image kept small?

Multi-stage build: the runtime stage contains only `libpq5`, `libpqxx` and the
binary — no compiler, CMake or source code.

### Why run as a non-root user?

Container hardening. The `sis` user owns only `/var/log/sis` and the home
directory.

### How would you scale the system?

Connection pooling, a REST API, pagination, read replicas, multiple app
replicas behind a load balancer, and structured logs/metrics.

### What was the hardest part?

Reliable, idempotent startup: database readiness, schema on reused volumes and
recreating the app container without data loss.
