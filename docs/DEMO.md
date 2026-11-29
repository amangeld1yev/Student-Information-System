# Live Demo Script

Target duration: **8–10 minutes** for the demo, leaving 5 minutes for questions.
The demo must work from a clean machine state and must show idempotency,
CRUD, persistence, transactions and logs.

---

## 0. Before the presentation

Run this checklist 30–60 minutes before:

```bash
cd ~/projects/sis-project
git status                 # clean working tree
./scripts/reset.sh         # clean slate
./scripts/start.sh         # first start
./scripts/start.sh         # prove idempotency
./scripts/status.sh
./sis list                 # should print "No students found."
```

Also open in separate tabs:

- GitHub repository (Actions, Issues, Pull Requests, Projects, Wiki).
- Docker Hub page of the image.
- `README.md` and `MANUAL.md`.

Keep a terminal font large enough for the audience.

---

## 1. Introduction (30 seconds)

> "This is an individual System Programming project: a C++17 Student
> Information System running in two Docker containers, backed by PostgreSQL,
> orchestrated only with Bash — no Docker Compose."

Show the architecture diagram in `README.md`.

---

## 2. Start the system twice (90 seconds)

```bash
./scripts/reset.sh
./scripts/start.sh
./scripts/start.sh
```

Point out:

- network `sis-net`, volume `sis-pgdata`, containers `sis-postgres` and
  `sis-app`;
- `pg_isready` wait;
- schema application;
- image build;
- smoke tests;
- the second run does not fail: **idempotency**.

```bash
./scripts/status.sh
```

Expected: database `ready`, both containers `running`.

---

## 3. CRUD cycle (3 minutes)

### Create

```bash
./sis add --id 1001 \
  --name Ali \
  --surname Yilmaz \
  --dept CSE \
  --email ali@school.edu
```

### Create a second record

```bash
./sis add --id 1002 \
  --name Ayse \
  --surname Kaya \
  --dept EE \
  --email ayse@school.edu
```

### List

```bash
./sis list
```

### Read

```bash
./sis get --id 1001
```

### Update

```bash
./sis update --id 1001 --email ali.yilmaz@school.edu
./sis get --id 1001
```

### Filter

```bash
./sis list --dept CSE
./sis list --search ayse
```

### Delete

```bash
./sis delete --id 1002
./sis list
```

---

## 4. Validation and errors (60 seconds)

```bash
./sis add --id 0 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
echo "exit=$?"
```

Expected: `Error: Invalid id: id must be a positive integer.`, exit `2`.

```bash
./sis add --id 1003 --name A --surname B --dept CSE --email not-an-email
echo "exit=$?"
```

Expected: e-mail error, exit `2`.

```bash
./sis add --id 1003 --name Veli --surname Kaya --dept CSE --email ali.yilmaz@school.edu
echo "exit=$?"
```

Expected: duplicate e-mail error (database `UNIQUE` constraint), exit `1`.

```bash
./sis get --id 9999
echo "exit=$?"
```

Expected: not found, exit `3`.

Explain: validation gives good messages, but the database constraint is the
final guarantee.

---

## 5. Persistence (60 seconds)

```bash
./scripts/stop.sh
./scripts/start.sh
./sis list
```

The record created before `stop.sh` is still present because the named volume
was preserved. Then show that `reset.sh` deletes it:

```bash
./scripts/reset.sh
./scripts/start.sh
./sis list
```

Expected: `No students found.`

---

## 6. Transactions and logs (45 seconds)

Show the relevant code on screen (or in the repository):

- `include/db/Database.hpp` — `withTransaction()` commit/abort.
- `src/repository/StudentRepository.cpp` — `INSERT ... RETURNING`.
- `include/util/Validation.hpp` — rules.
- `src/util/Logger.cpp` — timestamped logging.

Show logs:

```bash
docker logs --tail 20 sis-app
```

Expected: `Connected to PostgreSQL`, `Created student ...`, `Listed ...`.

Mention the integration test that proves rollback:

```bash
ctest --test-dir build --output-on-failure -R integration
```

---

## 7. Tests, CI and Docker Hub (60 seconds)

```bash
shellcheck scripts/*.sh scripts/lib/*.sh sis
ctest --test-dir build --output-on-failure
```

Open GitHub Actions: last run is green, with ShellCheck, unit, integration and
Docker build jobs.

Open Docker Hub: public image, tags `v1.0` and `latest`.

---

## 8. Wrap-up (30 seconds)

Summarise:

- C++17 CLI with libpqxx, parameterised SQL and transactions;
- PostgreSQL in an official container, private network, named volume;
- idempotent Bash orchestration, no Compose;
- validation, logging, 20+ tests, CI/CD, public image, documentation.

Invite questions.

---

## Fallback plan

| Failure | What to do |
|---|---|
| Docker daemon refuses to start | Show recorded terminal output / CI run; explain architecture |
| `start.sh` fails on PostgreSQL | `docker logs sis-postgres`, then `./scripts/reset.sh && ./scripts/start.sh` |
| Image build fails due to network | Show the previously built image (`docker images`) and run `./sis version` |
| Projector hides colours | Output is readable without colour; logs go to stderr |
| Command typo | `./sis help` / `./sis help add` |

---

## Exact commands (copy-paste block)

```bash
./scripts/reset.sh
./scripts/start.sh
./scripts/start.sh
./scripts/status.sh

./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
./sis add --id 1002 --name Ayse --surname Kaya --dept EE --email ayse@school.edu
./sis list
./sis get --id 1001
./sis update --id 1001 --email ali.yilmaz@school.edu
./sis list --dept CSE
./sis list --search ayse
./sis delete --id 1002
./sis list

./sis add --id 0 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu || true
./sis add --id 1003 --name Veli --surname Kaya --dept CSE --email ali.yilmaz@school.edu || true
./sis get --id 9999 || true

./scripts/stop.sh
./scripts/start.sh
./sis list

docker logs --tail 20 sis-app
```
