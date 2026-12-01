# SIS Term Project — Wiki

Individual System Programming project: a C++17 Student Information System
running in Docker containers with PostgreSQL, orchestrated by Bash scripts
(no Docker Compose).

## Quick links

- [Week 1 progress](Week-1-Progress)
- [Week 2 progress](Week-2-Progress)
- [Week 3 progress](Week-3-Progress)
- [Architecture](Architecture)
- [CLI cheat sheet](CLI-Cheat-Sheet)
- [Docker and Bash](Docker-and-Bash)
- [Database](Database)
- [Testing](Testing)
- [Troubleshooting](Troubleshooting)
- [FAQ](FAQ)
- [Presentation notes](Presentation-Notes)

## Repository

- GitHub: `https://github.com/amangeld1yev/Student-Information-System`
- Docker Hub: `https://hub.docker.com/r/amangeld1yev/sis-project-app`

## Deliverables

| Item | Status |
|---|---|
| C++17 CLI with CRUD | Done |
| PostgreSQL + libpqxx + transactions | Done |
| Dockerfile (multi-stage, non-root) | Done |
| start/stop/reset/status/push scripts | Done |
| Unit + integration tests | Done |
| GitHub Actions CI | Done |
| Public Docker Hub image | Done |
| README / INSTALL / MANUAL | Done |
| Presentation slides + demo script | Done |

## Quick start

```bash
git clone https://github.com/amangeld1yev/Student-Information-System.git
cd sis-project
cp .env.example .env
chmod +x sis scripts/*.sh scripts/lib/*.sh
./scripts/start.sh
./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
./sis list
```
