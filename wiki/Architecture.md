# Architecture

## Containers

| Name | Image | Role |
|---|---|---|
| `sis-postgres` | `postgres:16-alpine` | database, volume `sis-pgdata` |
| `sis-app` | custom `sis-project-app:local` | C++17 CLI + libpqxx |

They share the private bridge network `sis-net`. Docker DNS resolves
`sis-postgres` from the application container. The database port is **not**
published to the host.

## Layers

```text
main.cpp
  Application
    CliParser | Validation | Output | Logger
    StudentRepository
      Database (libpqxx)
```

- `Application` maps commands to repository calls and exceptions to exit codes.
- `StudentRepository` contains all SQL; no SQL in the CLI layer.
- `Database` owns the connection and the transaction helper.

## Startup

```text
start.sh
  docker info
  ensure network/volume
  run or start PostgreSQL
  pg_isready loop
  psql < sql/schema.sql
  docker build
  recreate sis-app (sleep infinity)
  smoke tests: sis version, sis list
```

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

Every write uses this helper, so failures roll back completely.

## Why no Compose?

The assignment forbids `docker-compose.yml`. Bash also demonstrates explicit
resource management: inspect, create, wait, build, run, verify.

## Related documents

- `docs/ARCHITECTURE.md` — full design document
- `docs/DEMO.md` — live demonstration steps
- `INSTALL.md` — environment setup
