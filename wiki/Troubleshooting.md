# Troubleshooting

## Docker

### `Docker daemon is not reachable`

```bash
sudo systemctl start docker
# or start Docker Desktop on Windows
docker info
```

### `permission denied while trying to connect to the Docker daemon socket`

```bash
sudo usermod -aG docker "$USER"
# log out and back in
```

## PostgreSQL

### `PostgreSQL did not become ready within 60s`

```bash
docker logs --tail 100 sis-postgres
./scripts/reset.sh
./scripts/start.sh
```

Common causes: wrong password in `.env`, a volume initialised with different
credentials, or a very slow first start.

### `password authentication failed`

The volume was initialised with an older `POSTGRES_PASSWORD`. Reset the
environment:

```bash
./scripts/reset.sh
./scripts/start.sh
```

### `relation "students" does not exist`

`start.sh` applies the schema automatically. If it is missing:

```bash
docker exec -i sis-postgres psql -U sis -d sis < sql/schema.sql
```

## Application

### `Application container 'sis-app' is not running`

```bash
./scripts/start.sh
./scripts/status.sh
```

### `Error: student ... was not found`

Expected for an unknown id. Exit code `3`.

### `Error: A student with email ... already exists`

E-mail is unique. Use another address or update the existing student.

### `Database error: Could not connect ...`

Check `DB_*` variables inside the container:

```bash
docker exec sis-app env | grep DB_
docker logs sis-app
```

## Scripts

### `$'\r': command not found`

CRLF line endings (edited on Windows):

```bash
sed -i 's/\r$//' sis scripts/*.sh scripts/lib/*.sh
```

### `start.sh: Permission denied`

```bash
chmod +x sis scripts/*.sh scripts/lib/*.sh
```

### `network sis-net has active endpoints`

```bash
./scripts/stop.sh
```

## Build

### `pkg-config: libpqxx not found`

```bash
sudo apt-get install -y pkg-config libpqxx-dev
```

### Docker build fails on `libpqxx-7.8t64`

The runtime package name is Ubuntu 24.04-specific. Keep
`FROM ubuntu:24.04` or install the package that matches your base image.

## CI

### Integration job fails with `connection refused`

The PostgreSQL service needs health checks; the workflow already waits via
`--health-cmd`. Check the service logs in the Actions run.

### Publish job fails with `unauthorized`

Add `DOCKERHUB_USERNAME` and `DOCKERHUB_TOKEN` repository secrets. The token
needs read/write access.

## Diagnostics

```bash
docker version
./scripts/status.sh
docker ps -a
docker logs --tail 100 sis-postgres
docker logs --tail 100 sis-app
docker network inspect sis-net
docker volume inspect sis-pgdata
docker image inspect sis-project-app:local
```
