# Installation Guide

This document explains how to install and verify the Student Information
System (SIS) from scratch.

The project targets **Ubuntu 22.04/24.04**. On Windows, use **WSL2** with
Docker Desktop; the Bash scripts are not designed to run in PowerShell.

---

## 1. Supported environments

| Environment | Status | Notes |
|---|---|---|
| Ubuntu 24.04 (native or VM) | Recommended | Matches the Dockerfile base image |
| Ubuntu 22.04 | Supported | Install `libpqxx-dev` for local builds |
| Windows 11 + WSL2 + Docker Desktop | Supported | Enable WSL integration in Docker Desktop |
| macOS + Docker Desktop | Experimental | Scripts use GNU/Linux paths; a Linux VM is safer |
| PowerShell / cmd.exe | Not supported | Use WSL |

---

## 2. Install Docker

### 2.1 Ubuntu

```bash
sudo apt-get update
sudo apt-get install -y docker.io
sudo systemctl enable --now docker

# Run docker without sudo (log out and back in afterwards)
sudo usermod -aG docker "$USER"
```
Verify:

```bash
docker --version
docker run --rm hello-world
```
Confirm that Docker Engine is version 24 or newer.

### 2.2 Windows 11 + WSL2

1. Install WSL2 and Ubuntu (PowerShell as Administrator):

   ```powershell
   wsl --install -d Ubuntu-24.04
   ```

2. Reboot if prompted, then open Ubuntu and create your Linux user.
3. Install **Docker Desktop** and start it.
4. In Docker Desktop: **Settings → Resources → WSL integration** → enable
   integration for your Ubuntu distribution.
5. Verify inside the Ubuntu terminal:

   ```bash
   docker --version
   docker run --rm hello-world
   ```

> **Important:** keep the repository inside the Linux filesystem, for example
> `~/projects/sis-project`. Running from `/mnt/c/Users/...` works but is much
> slower and can cause permission problems.

---

## 3. Install local build tools (optional)

Required only if you want to compile or run tests outside Docker.

```bash
sudo apt-get update
sudo apt-get install -y \
  build-essential \
  cmake \
  pkg-config \
  libpqxx-dev \
  postgresql-client
```

Check:

```bash
cmake --version
pkg-config --modversion libpqxx
```

---

## 4. Get the project

### Option A — clone from GitHub

```bash
git clone https://github.com/amangeld1yev/Student-Information-System.git
cd Student-Information-System
```

### Option B — unpack the submission archive

```bash
unzip "STUDENTNUMBER - NAME - SURNAME.zip"
cd Student-Information-System
```

Make the scripts executable (required after cloning on Windows):

```bash
chmod +x sis scripts/*.sh scripts/lib/*.sh
```

If you commit from Windows and the executable bit is lost, restore it with:

```bash
git update-index --chmod=+x sis scripts/*.sh scripts/lib/*.sh
```

---

## 5. Configure environment variables

```bash
cp .env.example .env
```

Edit `.env`:

| Variable | Meaning | Example |
|---|---|---|
| `POSTGRES_DB` | Database name | `sis` |
| `POSTGRES_USER` | Database user | `sis` |
| `POSTGRES_PASSWORD` | Database password | a strong password |
| `POSTGRES_IMAGE` | PostgreSQL image | `postgres:16-alpine` |
| `PG_CONTAINER` | PostgreSQL container name | `sis-postgres` |
| `APP_CONTAINER` | Application container name | `sis-app` |
| `NETWORK_NAME` | Private bridge network | `sis-net` |
| `VOLUME_NAME` | Data volume | `sis-pgdata` |
| `APP_IMAGE` | Local image tag | `sis-project-app:local` |
| `DOCKERHUB_USER` | Your Docker Hub username | `itu20240001` |
| `APP_NAME` | Docker Hub repository | `sis-project-app` |
| `APP_TAG` | Version tag | `v1.0` |
| `SIS_LOG_LEVEL` | `debug`, `info`, `warn`, `error` | `info` |
| `PG_READY_TIMEOUT` | Seconds to wait for PostgreSQL | `60` |

`.env` is listed in `.gitignore`. Never commit real credentials.

If `.env` is missing, `scripts/start.sh` copies `.env.example` automatically
and prints a warning; review the generated file before continuing.

---

## 6. Start the system

```bash
./scripts/start.sh
```

The script performs these steps:

1. Verifies that Docker is reachable.
2. Creates the `sis-net` network and `sis-pgdata` volume if they do not exist.
3. Starts (or reuses) the `sis-postgres` container.
4. Waits for `pg_isready`.
5. Applies `sql/schema.sql` — safe to run repeatedly.
6. Builds the `sis-project-app:local` image from the `Dockerfile`.
7. Recreates the `sis-app` container on the same network.
8. Runs smoke tests (`sis version`, `sis list`).

### Verify idempotency

Run it a second time; it must complete without errors:

```bash
./scripts/start.sh
```

### Verify the CLI

```bash
./sis version
./sis help
./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
./sis list
./scripts/status.sh
```

Expected: the student appears in the table, and `status.sh` reports the
database as `ready`.

---

## 7. Build and test locally (optional)

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel "$(nproc)"

# Unit tests (no database required)
ctest --test-dir build --output-on-failure -R unit
```

### Integration tests

Start a disposable PostgreSQL container and apply the schema:

```bash
docker run --detach \
  --name sis-test-db \
  --env POSTGRES_DB=sis_test \
  --env POSTGRES_USER=sis \
  --env POSTGRES_PASSWORD=sis_test_password \
  --publish 55432:5432 \
  postgres:16-alpine

# Wait until ready
until docker exec sis-test-db pg_isready -U sis -d sis_test; do sleep 2; done

docker exec -i sis-test-db \
  psql -U sis -d sis_test -v ON_ERROR_STOP=1 < sql/schema.sql
```

Run the tests:

```bash
export SIS_TEST_DATABASE_URL="postgresql://sis:sis_test_password@localhost:55432/sis_test"
ctest --test-dir build --output-on-failure -R integration
```

Clean up:

```bash
unset SIS_TEST_DATABASE_URL
docker rm --force sis-test-db
```

If `SIS_TEST_DATABASE_URL` is not set, integration tests print `[SKIP]` and
exit successfully.

---

## 8. Docker Hub

1. Create a Docker Hub account using your **official school e-mail**.
2. Log in:

   ```bash
   docker login
   ```

3. Set `DOCKERHUB_USER` in `.env`.
4. Build and push:

   ```bash
   ./scripts/start.sh
   ./scripts/push.sh
   ```

5. Open `https://hub.docker.com/r/<username>/sis-project-app` and confirm the
   repository is **public**.

For CI publishing, add two GitHub repository secrets:

| Secret | Value |
|---|---|
| `DOCKERHUB_USERNAME` | your Docker Hub username |
| `DOCKERHUB_TOKEN` | a Docker Hub access token (Account → Security) |

Pushing a tag triggers the `publish` job:

```bash
git tag -a v1.0 -m "SIS v1.0"
git push origin v1.0
```

---

## 9. Stop, reset, uninstall

```bash
./scripts/stop.sh    # stop containers, keep data
./scripts/reset.sh   # remove containers, network and volume
```

Remove the local image and build directory manually if desired:

```bash
docker image rm sis-project-app:local
rm -rf build
```

---

## 10. Troubleshooting

| Problem | Cause | Solution |
|---|---|---|
| `Docker daemon is not reachable` | Docker is not running | Start Docker Desktop or `sudo systemctl start docker` |
| `permission denied ... docker.sock` | User not in `docker` group | `sudo usermod -aG docker "$USER"`, then log out/in |
| `PostgreSQL did not become ready within 60s` | Wrong password, port conflict or slow first start | `docker logs sis-postgres`; wait longer; `./scripts/reset.sh` |
| `Application container 'sis-app' is not running` | Containers were stopped | `./scripts/start.sh` |
| `password authentication failed` | `.env` changed after the volume was created | If the existing data is disposable, run `./scripts/reset.sh && ./scripts/start.sh`. Warning: this deletes all database|
| `network sis-net has active endpoints` | Containers still attached | `./scripts/stop.sh` then retry |
| `$'\r': command not found` | CRLF line endings | `sed -i 's/\r$//' sis scripts/*.sh scripts/lib/*.sh` |
| `pkg-config: libpqxx not found` | Dev package missing | `sudo apt-get install -y libpqxx-dev pkg-config` |
| Docker build fails at `libpqxx-7.8t64` | Non-Ubuntu 24.04 base | Keep `FROM ubuntu:24.04` or install the matching runtime package |
| Port 5432 already in use | Local PostgreSQL running | The project does not publish 5432; stop the conflicting service if you added `--publish` manually |
| `reset.sh` deleted data by mistake | Expected behaviour | There is no backup; recreate records |

### Collect diagnostics

```bash
docker version
./scripts/status.sh
docker logs --tail 100 sis-postgres
docker logs --tail 100 sis-app
docker network inspect sis-net
docker volume inspect sis-pgdata
```

---

## 11. Acceptance checklist

- [ ] `./scripts/start.sh` succeeds twice in a row
- [ ] `docker-compose.yml` does not exist
- [ ] `./sis add/list/get/update/delete` all work
- [ ] `./scripts/status.sh` shows the database as ready
- [ ] `./scripts/stop.sh` removes containers but keeps the volume
- [ ] `./scripts/reset.sh` removes the volume
- [ ] `shellcheck scripts/*.sh scripts/lib/*.sh sis` is clean
- [ ] `ctest --test-dir build --output-on-failure` passes
- [ ] GitHub Actions is green
- [ ] Docker Hub image is public and linked in `README.md`
