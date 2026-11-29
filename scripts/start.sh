#!/usr/bin/env bash
#
# start.sh - create network/volume, start PostgreSQL, wait for readiness,
#            build the application image and start the application container.
# Idempotent: safe to run any number of times.

set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd -- "$SCRIPT_DIR/.." && pwd)"
SIS_SCRIPT_NAME="$(basename -- "$0")"
export SIS_SCRIPT_NAME

# shellcheck source=scripts/lib/common.sh
# shellcheck disable=SC1091
source "$SCRIPT_DIR/lib/common.sh"
trap 'sis_on_error "$LINENO" "$?"' ERR

load_env "$PROJECT_ROOT/.env"
require_docker

# Set to 1 once this run has created the application container, so a failed
# startup removes the incomplete container without touching a working one
# from a previous successful run.
APP_STARTED=0

cleanup_on_exit() {
    local code=$?
    if ((code != 0)) && ((APP_STARTED == 1)) && container_exists "$APP_CONTAINER"; then
        log_warn "Startup failed; removing incomplete container '$APP_CONTAINER'."
        docker rm --force "$APP_CONTAINER" >/dev/null 2>&1 || true
    fi
}
trap cleanup_on_exit EXIT

: "${POSTGRES_DB:=sis}"
: "${POSTGRES_USER:=sis}"
: "${POSTGRES_PASSWORD:=}"
: "${POSTGRES_IMAGE:=postgres:16-alpine}"
: "${PG_CONTAINER:=sis-postgres}"
: "${APP_CONTAINER:=sis-app}"
: "${NETWORK_NAME:=sis-net}"
: "${VOLUME_NAME:=sis-pgdata}"
: "${APP_IMAGE:=sis-project-app:local}"
: "${SIS_LOG_LEVEL:=info}"
: "${PG_READY_TIMEOUT:=60}"

[[ -n "$POSTGRES_PASSWORD" ]] ||
    die "POSTGRES_PASSWORD is empty. Set a value in $PROJECT_ROOT/.env"

log_info "Starting SIS from $PROJECT_ROOT"

ensure_network "$NETWORK_NAME"
ensure_volume "$VOLUME_NAME"

if container_exists "$PG_CONTAINER"; then
    if container_running "$PG_CONTAINER"; then
        log_info "PostgreSQL container '$PG_CONTAINER' is already running."
    else
        docker start "$PG_CONTAINER" >/dev/null
        log_ok "Started existing PostgreSQL container '$PG_CONTAINER'."
    fi
else
    docker run --detach \
        --name "$PG_CONTAINER" \
        --network "$NETWORK_NAME" \
        --restart unless-stopped \
        --env "POSTGRES_DB=$POSTGRES_DB" \
        --env "POSTGRES_USER=$POSTGRES_USER" \
        --env "POSTGRES_PASSWORD=$POSTGRES_PASSWORD" \
        --volume "$VOLUME_NAME:/var/lib/postgresql/data" \
        --volume "$PROJECT_ROOT/sql/schema.sql:/docker-entrypoint-initdb.d/01-schema.sql:ro" \
        --health-cmd "pg_isready -U $POSTGRES_USER -d $POSTGRES_DB" \
        --health-interval 5s \
        --health-timeout 3s \
        --health-retries 10 \
        "$POSTGRES_IMAGE" >/dev/null
    log_ok "Created PostgreSQL container '$PG_CONTAINER'."
fi

wait_for_postgres "$PG_CONTAINER" "$POSTGRES_USER" "$POSTGRES_DB" "$PG_READY_TIMEOUT"

log_info "Applying database schema (idempotent)..."
apply_schema "$PG_CONTAINER" "$POSTGRES_USER" "$POSTGRES_DB" \
    "$PROJECT_ROOT/sql/schema.sql"
log_ok "Database schema is up to date."

log_info "Building application image '$APP_IMAGE'..."
docker build \
    --tag "$APP_IMAGE" \
    --file "$PROJECT_ROOT/Dockerfile" \
    "$PROJECT_ROOT"
log_ok "Application image built."

if container_exists "$APP_CONTAINER"; then
    docker rm --force "$APP_CONTAINER" >/dev/null
    log_info "Removed previous application container '$APP_CONTAINER'."
fi

# The CLI is interactive, so the container is kept alive and commands are
# executed inside it with the ./sis wrapper (docker exec).
docker run --detach \
    --name "$APP_CONTAINER" \
    --network "$NETWORK_NAME" \
    --restart unless-stopped \
    --env "DB_HOST=$PG_CONTAINER" \
    --env "DB_PORT=5432" \
    --env "DB_NAME=$POSTGRES_DB" \
    --env "DB_USER=$POSTGRES_USER" \
    --env "DB_PASSWORD=$POSTGRES_PASSWORD" \
    --env "SIS_LOG_LEVEL=$SIS_LOG_LEVEL" \
    --entrypoint /bin/sleep \
    "$APP_IMAGE" infinity >/dev/null
APP_STARTED=1
log_ok "Started application container '$APP_CONTAINER'."

log_info "Running smoke tests..."
docker exec "$APP_CONTAINER" sis version >/dev/null
docker exec "$APP_CONTAINER" sis list >/dev/null
log_ok "Application can reach PostgreSQL."

cat <<EOF

SIS is ready.

  ./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
  ./sis list
  ./sis get --id 1001
  ./sis update --id 1001 --email ali.yilmaz@school.edu
  ./sis delete --id 1001

  ./scripts/status.sh
  ./scripts/stop.sh     # keeps the data volume
  ./scripts/reset.sh    # deletes containers, network and data volume

EOF
