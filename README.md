# Student Information System (SIS)

A C++17 command-line Student Information System backed by PostgreSQL and
orchestrated with Bash + Docker. The application supports full CRUD, input
validation, transaction management, structured logging, unit and integration
tests, a GitHub Actions pipeline and a public Docker Hub image.

> **Docker Hub image:**
> <https://hub.docker.com/r/YOUR_DOCKERHUB_USERNAME/sis-project-app>
>
> **CI status:**
> ![CI](https://github.com/amangeld1yev/Student-Information-System/actions/workflows/ci.yml/badge.svg)
>
> Docker Hub image details will be updated after the image is published.
>See [docs/PERSONALIZE.md](docs/PERSONALIZE.md) for configuration details.

---

## Table of contents

- [Overview](#overview)
- [Features](#features)
- [Architecture](#architecture)
- [Technology stack](#technology-stack)
- [Quick start](#quick-start)
- [CLI examples](#cli-examples)
- [Project structure](#project-structure)
- [Testing](#testing)
- [CI/CD](#cicd)
- [Docker Hub](#docker-hub)
- [Documentation](#documentation)
- [Evaluation rubric mapping](#evaluation-rubric-mapping)
- [Troubleshooting](#troubleshooting)
- [License](#license)

---

## Overview

SIS stores student records in PostgreSQL and exposes them through a small,
scriptable CLI. The system runs as two containers on a private Docker bridge
network:

| Container | Image | Purpose |
|---|---|---|
| `sis-postgres` | official `postgres:16-alpine` | Stores data in the named volume `sis-pgdata` |
| `sis-app` | custom image built from this repository's `Dockerfile` | Runs the C++17 CLI and talks to PostgreSQL with `libpqxx` |

**Docker Compose is intentionally not used.** All orchestration is implemented
in idempotent Bash scripts:

| Script | Responsibility |
|---|---|
| `scripts/start.sh` | Creates network/volume, starts PostgreSQL, waits with `pg_isready`, applies the schema, builds the image, starts the app container, runs smoke tests |
| `scripts/stop.sh` | Stops and removes both containers and the network; keeps the data volume |
| `scripts/reset.sh` | Removes containers, network **and** the data volume |
| `scripts/status.sh` | Shows container/network/volume/database/image status |
| `scripts/push.sh` | Tags and pushes the application image to Docker Hub |

The root `sis` wrapper executes the CLI inside the running `sis-app`
container, so commands look exactly like the project specification:

```bash
./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
```

## Features

- **CRUD** — `add`, `list`, `get`, `update`, `delete`.
- **PostgreSQL + libpqxx** — parameterised SQL, unique e-mail constraint,
  connection retry with backoff.
- **Transactions** — every write runs inside `Database::withTransaction()`;
  errors trigger `ROLLBACK`.
- **Validation** — id, name, surname, department and e-mail rules with
  meaningful error messages and matching exit codes.
- **Logging** — timestamped records to `stderr` and an optional log file
  (`SIS_LOG_FILE`).
- **Filtering** — `list --dept`, `list --search`, `list --limit`.
- **Tests** — unit tests without a database, integration tests against a real
  PostgreSQL instance.
- **CI/CD** — ShellCheck, build, unit tests, integration tests, Docker build
  and tag-based Docker Hub publishing.
- **Documentation** — README, INSTALL, MANUAL, architecture, demo and
  presentation notes.

## Architecture

```mermaid
flowchart LR
    U["User<br/>WSL / Ubuntu shell"] -->|"./sis ..."| W["sis wrapper<br/>docker exec"]
    W --> A["sis-app container<br/>C++17 CLI + libpqxx"]
    A -->|"SQL over sis-net"| D["sis-postgres container<br/>PostgreSQL 16"]
    D --- V[("named volume<br/>sis-pgdata")]
    S["scripts/*.sh"] -.->|"create / start / stop"| A
    S -.-> D
```

- The private bridge network `sis-net` provides DNS-based service discovery:
  the application connects to host `sis-postgres`.
- The named volume `sis-pgdata` survives `stop.sh`; only `reset.sh` deletes it.
- The application container stays alive with `sleep infinity`; the CLI is
  executed on demand via `docker exec`, which keeps startup fast and makes the
  demo repeatable.

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for details.

## Technology stack

| Layer | Technology |
|---|---|
| Language | C++17 |
| Build | CMake ≥ 3.16, pkg-config |
| Database driver | libpqxx 7.x |
| Database | PostgreSQL 16 (official image) |
| Containers | Docker Engine / Docker Desktop |
| Orchestration | Bash (`set -euo pipefail`, `trap`, idempotent) |
| Testing | Custom lightweight C++ test harness + CTest |
| CI | GitHub Actions |
| Registry | Docker Hub |

## Quick start

### Prerequisites

- Linux (Ubuntu 22.04/24.04 recommended) **or** Windows with WSL2 + Docker
  Desktop.
- Docker Engine 24+ (or Docker Desktop with WSL integration enabled).
- Git and Bash.

Full instructions, including WSL setup and troubleshooting, are in
[INSTALL.md](INSTALL.md).

### 1. Clone the repository

```bash
git clone https://github.com/amangeld1yev/Student-Information-System.git
cd Student-Information-System
```

### 2. Configure the environment

```bash
cp .env.example .env
# Edit .env: set a strong POSTGRES_PASSWORD and your DOCKERHUB_USER
```

`.env` is ignored by Git. `start.sh` also creates it automatically from
`.env.example` if it is missing.

### 3. Make scripts executable and start the system

```bash
chmod +x sis scripts/*.sh scripts/lib/*.sh
./scripts/start.sh
```

`start.sh` is idempotent — run it a second time to verify:

```bash
./scripts/start.sh
```

### 4. Use the CLI

```bash
./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
./sis list
./sis get --id 1001
./sis update --id 1001 --email ali.yilmaz@school.edu
./sis delete --id 1001
```

### 5. Check status, stop or reset

```bash
./scripts/status.sh
./scripts/stop.sh    # data volume is preserved
./scripts/reset.sh   # deletes containers, network and data volume
```

## CLI examples

```text
$ ./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
Student created successfully.
ID:         1001
Name:       Ali
Surname:    Yilmaz
Department: CSE
Email:      ali@school.edu
Created:    2025-11-25 12:00:00+00
Updated:    2025-11-25 12:00:00+00

$ ./sis list --dept CSE
ID    NAME  SURNAME  DEPT  EMAIL
----  ----  -------  ----  -----------------
1001  Ali   Yilmaz   CSE   ali@school.edu
1 student(s) listed.
```

| Command | Description |
|---|---|
| `sis add --id ID --name NAME --surname SURNAME --dept DEPT --email EMAIL` | Create a student |
| `sis list [--dept DEPT] [--search TEXT] [--limit N]` | List students |
| `sis get --id ID` | Show one student |
| `sis update --id ID [--name ...] [--surname ...] [--dept ...] [--email ...]` | Update fields |
| `sis delete --id ID` | Delete a student |
| `sis help [command]` | Help |
| `sis version` | Version |

Full reference: [MANUAL.md](MANUAL.md).

## Project structure

```text
.
├── .github/
│   ├── ISSUE_TEMPLATE/
│   ├── workflows/ci.yml
│   └── PULL_REQUEST_TEMPLATE.md
├── include/
│   ├── app/            # Application, Config, Version
│   ├── cli/            # Argument parser and output formatting
│   ├── db/             # libpqxx connection + transaction helper
│   ├── model/          # Student entity
│   ├── repository/     # SQL CRUD layer
│   └── util/           # Logger and validation
├── src/                # Implementations + main.cpp
├── tests/
│   ├── unit tests      # validation, CLI parser, logger, output, model
│   └── integration/    # repository + transaction rollback (needs PostgreSQL)
├── scripts/
│   ├── lib/common.sh
│   ├── start.sh
│   ├── stop.sh
│   ├── reset.sh
│   ├── status.sh
│   └── push.sh
├── sql/schema.sql
├── docs/
│   ├── ARCHITECTURE.md
│   ├── DEMO.md
│   ├── GITHUB_PLAN.md
│   ├── PERSONALIZE.md
│   └── PRESENTATION.md
├── wiki/               # Pages ready to paste into GitHub Wiki
├── Dockerfile
├── CMakeLists.txt
├── .env.example
├── sis                 # CLI wrapper (docker exec)
├── README.md
├── INSTALL.md
├── MANUAL.md
└── LICENSE
```

## Testing

Unit tests need only a C++ compiler and libpqxx headers:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure -R unit
```

Integration tests need a PostgreSQL database with `sql/schema.sql` applied:

```bash
export SIS_TEST_DATABASE_URL="postgresql://sis:password@localhost:5432/sis_test"
ctest --test-dir build --output-on-failure -R integration
```

If `SIS_TEST_DATABASE_URL` is not set, the integration binary prints
`[SKIP]` and exits successfully, so the unit-test job works without a
database.

## CI/CD

`.github/workflows/ci.yml` runs on every push/PR to `main` and `develop`:

1. **ShellCheck** — lints all scripts and the `sis` wrapper.
2. **Build and unit tests** — CMake build on Ubuntu 24.04 + CTest.
3. **Integration tests** — PostgreSQL 16 service container, schema applied,
   repository tests executed.
4. **Docker image build** — builds the production image and runs
   `sis version` inside it.
5. **Publish** — on `v*` tags, pushes `:<tag>` and `:latest` to Docker Hub
   using the `DOCKERHUB_USERNAME` and `DOCKERHUB_TOKEN` repository secrets.

## Docker Hub

```bash
docker pull YOUR_DOCKERHUB_USERNAME/sis-project-app:v1.0
docker run --rm YOUR_DOCKERHUB_USERNAME/sis-project-app:v1.0 version
```

The image is publicly accessible and is also linked at the top of this file.
Publish a new version with:

```bash
# Set DOCKERHUB_USER and optionally DOCKERHUB_TOKEN in .env
./scripts/start.sh
./scripts/push.sh
```

## Documentation

| Document | Contents |
|---|---|
| [INSTALL.md](INSTALL.md) | Environment setup, installation, verification, troubleshooting |
| [MANUAL.md](MANUAL.md) | User manual: commands, options, exit codes, environment variables |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | Components, data flow, transactions, design decisions |
| [docs/DEMO.md](docs/DEMO.md) | Step-by-step live demo script |
| [docs/PRESENTATION.md](docs/PRESENTATION.md) | Slide outline and Q&A preparation |
| [docs/SLIDES.md](docs/SLIDES.md) | Ready slide deck source (Marp → PDF) |
| [docs/GITHUB_PLAN.md](docs/GITHUB_PLAN.md) | Issues, branches, PRs, commits, reviews, wiki plan |
| [docs/GIT_COMMANDS.md](docs/GIT_COMMANDS.md) | Copy-paste Git commands: 27 commits, branches, tag, wiki publishing |
| [docs/PERSONALIZE.md](docs/PERSONALIZE.md) | Every placeholder that must be replaced before submission |
| [wiki/](wiki/) | Weekly progress notes and technical wiki pages |

## Evaluation rubric mapping

| Criterion | Points | Where it is implemented |
|---|---|---|
| GitHub activity and process management | 20 | [docs/GITHUB_PLAN.md](docs/GITHUB_PLAN.md), PR/issue templates, `wiki/` pages |
| Bash + Docker orchestration | 15 | `scripts/*.sh`, `Dockerfile`, `sql/schema.sql`, shellcheck-clean |
| C++ application: CRUD + DB + tests | 25 | `include/`, `src/`, `tests/`, transactions in `Database::withTransaction()` |
| CI/CD + Docker Hub + documentation | 10 | `.github/workflows/ci.yml`, Docker Hub image, README/INSTALL/MANUAL |
| Presentation and live demo | 30 | [docs/DEMO.md](docs/DEMO.md), [docs/PRESENTATION.md](docs/PRESENTATION.md) |

## Troubleshooting

| Symptom | Fix |
|---|---|
| `Docker daemon is not reachable` | Start Docker Desktop / `sudo systemctl start docker` |
| `permission denied while trying to connect to the Docker daemon` | `sudo usermod -aG docker "$USER"` then log out and back in |
| `PostgreSQL did not become ready` | `docker logs sis-postgres`; check `POSTGRES_PASSWORD` in `.env` |
| `Application container ... is not running` | `./scripts/start.sh` |
| Port/volume conflict after changing `.env` | `./scripts/reset.sh && ./scripts/start.sh` |
| Scripts fail with `$'\r': command not found` | `sed -i 's/\r$//' scripts/*.sh sis` or clone with LF endings |

More: [INSTALL.md#troubleshooting](INSTALL.md#troubleshooting).

## License

MIT — see [LICENSE](LICENSE).
