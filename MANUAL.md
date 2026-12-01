# User Manual

This manual describes how to use the SIS command-line application after the
containers have been started with `./scripts/start.sh`.

---

## 1. How the CLI is executed

The application container (`sis-app`) stays alive in the background. The
`./sis` wrapper forwards every command into that container:

```bash
./sis <command> [options]
```

This is equivalent to:

```bash
docker exec -i sis-app sis <command> [options]
```

If the container is not running, the wrapper prints:

```text
[FAIL] Application container 'sis-app' is not running. Run ./scripts/start.sh first.
```

---

## 2. Command summary

| Command | Purpose |
|---|---|
| `add` | Create a new student |
| `list` | List students, optionally filtered |
| `get` | Show a single student |
| `update` | Change one or more fields |
| `delete` | Delete a student |
| `help` | Show general or command help |
| `version` | Show the application version |

General form:

```text
sis <command> [--option value]...
```

Options can be written as `--option value` or `--option=value`.

---

## 3. `add` — create a student

```text
sis add --id ID --name NAME --surname SURNAME --dept DEPT --email EMAIL
```

All five options are required.

| Option | Rules |
|---|---|
| `--id` | Positive integer, at most 12 digits |
| `--name` | 1–50 characters, starts with a letter, letters/spaces/`-`/`'` |
| `--surname` | Same as `--name` |
| `--dept` (alias `--department`) | 2–10 letters/digits, starts with a letter, stored in upper case |
| `--email` | Valid address (`name@example.com`), stored in lower case |

Example:

```bash
./sis add --id 1001 \
  --name Ali \
  --surname Yilmaz \
  --dept CSE \
  --email ali@school.edu
```

Output:

```text
Student created successfully.
ID:         1001
Name:       Ali
Surname:    Yilmaz
Department: CSE
Email:      ali@school.edu
Created:    2025-11-25 12:00:00+00
Updated:    2025-11-25 12:00:00+00
```

Possible errors:

| Message | Exit code |
|---|---|
| `Error: Invalid email 'ali': expected format name@example.com.` | 2 |
| `Error: A student with email 'ali@school.edu' already exists.` | 1 |
| `Error: Could not create student: ...` | 1 |

---

## 4. `list` — list students

```text
sis list [--dept DEPT] [--search TEXT] [--limit N]
```

| Option | Meaning | Default |
|---|---|---|
| `--dept` (alias `--department`) | Exact department filter (case-insensitive) | none |
| `--search` | Case-insensitive substring in name, surname or e-mail | none |
| `--limit` | Maximum rows, 1–1000 | `100` |

Examples:

```bash
./sis list
./sis list --dept CSE
./sis list --search ali --limit 20
```

Output:

```text
ID    NAME  SURNAME  DEPT  EMAIL
----  ----  -------  ----  -----------------
1001  Ali   Yilmaz   CSE   ali@school.edu
1 student(s) listed.
```

When nothing matches:

```text
No students found.
```

Exit code is `0` in both cases.

---

## 5. `get` — show one student

```text
sis get --id ID
```

Example:

```bash
./sis get --id 1001
```

If the student does not exist:

```text
Error: student 1001 was not found.
```

Exit code: `3`.

---

## 6. `update` — change fields

```text
sis update --id ID [--name NAME] [--surname SURNAME] [--dept DEPT] [--email EMAIL]
```

At least one field besides `--id` is required. Fields that are not provided
keep their current values.

Examples:

```bash
./sis update --id 1001 --email ali.yilmaz@school.edu
./sis update --id 1001 --dept EE --surname Kaya
```

Output:

```text
Student updated successfully.
ID:         1001
...
Updated:    2025-11-25 12:05:00+00
```

Errors:

| Situation | Message | Exit code |
|---|---|---|
| No fields given | `Error: update requires at least one of --name, --surname, --dept or --email.` | 2 |
| Invalid value | e.g. `Error: Invalid department 'X': ...` | 2 |
| Unknown id | `Error: student 1001 was not found.` | 3 |
| E-mail already used | `Error: A student with email '...' already exists.` | 1 |

`--dept` and `--department` are aliases; do not pass both in one command.

---

## 7. `delete` — remove a student

```text
sis delete --id ID
```

Example:

```bash
./sis delete --id 1001
```

Output:

```text
Student 1001 deleted successfully.
```

Unknown id:

```text
Error: student 1001 was not found.
```

Exit code: `3`.

Deletion is permanent. Back up the database first if the data matters (see
section 13).

---

## 8. `help` and `version`

```bash
./sis help
./sis help add
./sis add --help
./sis version
```

`version` prints:

```text
sis 1.0.0
```

---

## 9. Data model

Table `students`:

| Column | Type | Constraints |
|---|---|---|
| `id` | `BIGINT` | Primary key, `> 0` |
| `name` | `VARCHAR(50)` | Not null, not blank |
| `surname` | `VARCHAR(50)` | Not null, not blank |
| `department` | `VARCHAR(10)` | Not null, not blank, indexed |
| `email` | `VARCHAR(254)` | Not null, unique, not blank |
| `created_at` | `TIMESTAMPTZ` | Defaults to `NOW()` |
| `updated_at` | `TIMESTAMPTZ` | Updated on every change |

Schema file: `sql/schema.sql`.

---

## 10. Exit codes

| Code | Meaning |
|---|---|
| `0` | Success |
| `1` | Runtime error (duplicate e-mail, repository/database operation failed) |
| `2` | Usage or validation error (bad option, invalid field) |
| `3` | Student not found |
| `4` | Database connection error |

Example use in a script:

```bash
if ./sis get --id 1001 >/dev/null 2>&1; then
  echo "student exists"
else
  echo "student missing or database unavailable (exit $?)"
fi
```

---

## 11. Environment variables

The container receives its configuration from `scripts/start.sh`, which reads
`.env`.

| Variable | Used by | Default | Description |
|---|---|---|---|
| `DB_HOST` | app | `localhost` | PostgreSQL host (`sis-postgres` in Docker) |
| `DB_PORT` | app | `5432` | PostgreSQL port |
| `DB_NAME` | app | `POSTGRES_DB` or `sis` | Database name |
| `DB_USER` | app | `POSTGRES_USER` or `sis` | Database user |
| `DB_PASSWORD` | app | `POSTGRES_PASSWORD` or empty | Database password |
| `DATABASE_URL` | app | empty | Full libpq URI; overrides `DB_*` |
| `SIS_LOG_LEVEL` | app | `info` | `debug`, `info`, `warn`, `error` |
| `SIS_LOG_FILE` | app | empty | Append logs to this file |
| `SIS_DB_CONNECT_ATTEMPTS` | app | `10` | Connection retry count |
| `SIS_DB_CONNECT_DELAY_MS` | app | `1000` | Delay between retries |
| `SIS_TEST_DATABASE_URL` | tests | empty | Database for integration tests |

Change `SIS_LOG_LEVEL` in `.env`, then run `./scripts/start.sh` again so the
container is recreated with the new value.

---

## 12. Logging

Every operation logs a timestamped record to `stderr`:

```text
2025-11-25T12:00:00Z [INFO] Connected to PostgreSQL (sis-postgres:5432/sis).
2025-11-25T12:00:01Z [INFO] Created student 1001 (ali@school.edu).
```

View container logs:

```bash
docker logs sis-app
docker logs --tail 50 -f sis-app
```
Enable debug output:

```bash
# .env
SIS_LOG_LEVEL=debug
```

```bash
./scripts/start.sh
```
---

## 13. Backup and restore

Create a compressed backup:

```bash
docker exec sis-postgres pg_dump -U sis -d sis -Fc > sis-backup.dump
```

Restore into a clean environment:

```bash
./scripts/reset.sh
./scripts/start.sh
docker exec -i sis-postgres pg_restore -U sis -d sis --clean --if-exists < sis-backup.dump
```

Plain SQL alternative:

Create a SQL backup:

```bash
docker exec sis-postgres pg_dump -U sis -d sis > sis-backup.sql
```

Restore from SQL backup:

**Warning:** The following commands delete the existing database data. Make sure you have a valid backup before proceeding.

```bash
./scripts/reset.sh
./scripts/start.sh
docker exec sis-postgres psql -U sis -d sis -c "DROP SCHEMA public CASCADE; CREATE SCHEMA public;"
docker exec -i sis-postgres psql -U sis -d sis < sis-backup.sql
```

Adjust the database name and user if you changed `.env`.

## 14. Operational tips

- Run `./scripts/status.sh` before a demo.
- Use `./scripts/start.sh` twice to prove idempotency.
- `stop.sh` keeps data; `reset.sh` deletes it.
- Do not publish port 5432 unless you need external access; the containers
  communicate over the private `sis-net` network.
- The database password is stored in `.env`; keep that file out of Git.
- The application runs as a non-root user inside the image.
- All SQL uses parameters (`$1`, `$2`, ...), so values cannot break queries.
