#!/usr/bin/env bash
#
# status.sh - show container, network, volume, database and image status.

set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd -- "$SCRIPT_DIR/.." && pwd)"
SIS_SCRIPT_NAME="$(basename -- "$0")"
export SIS_SCRIPT_NAME

# shellcheck source=scripts/lib/common.sh
# shellcheck disable=SC1091
source "$SCRIPT_DIR/lib/common.sh"

load_env "$PROJECT_ROOT/.env"
require_docker

: "${POSTGRES_DB:=sis}"
: "${POSTGRES_USER:=sis}"
: "${PG_CONTAINER:=sis-postgres}"
: "${APP_CONTAINER:=sis-app}"
: "${NETWORK_NAME:=sis-net}"
: "${VOLUME_NAME:=sis-pgdata}"
: "${APP_IMAGE:=sis-project-app:local}"

echo "SIS status"
echo "=========="

echo
echo "Containers:"
for name in "$PG_CONTAINER" "$APP_CONTAINER"; do
    if container_exists "$name"; then
        state="$(docker container inspect --format '{{.State.Status}}' "$name")"
        image="$(docker container inspect --format '{{.Config.Image}}' "$name")"
        printf '  %-14s %-10s %s\n' "$name" "$state" "$image"
    else
        printf '  %-14s %-10s %s\n' "$name" "missing" "-"
    fi
done

echo
echo "Network:"
if docker network inspect "$NETWORK_NAME" >/dev/null 2>&1; then
    driver="$(docker network inspect --format '{{.Driver}}' "$NETWORK_NAME")"
    printf '  %-14s %s\n' "$NETWORK_NAME" "$driver"
else
    printf '  %-14s %s\n' "$NETWORK_NAME" "missing"
fi

echo
echo "Volume:"
if docker volume inspect "$VOLUME_NAME" >/dev/null 2>&1; then
    mountpoint="$(docker volume inspect --format '{{.Mountpoint}}' "$VOLUME_NAME")"
    printf '  %-14s %s\n' "$VOLUME_NAME" "$mountpoint"
else
    printf '  %-14s %s\n' "$VOLUME_NAME" "missing"
fi

echo
echo "Database:"
if container_running "$PG_CONTAINER" &&
    docker exec "$PG_CONTAINER" pg_isready -U "$POSTGRES_USER" -d "$POSTGRES_DB" >/dev/null 2>&1; then
    echo "  ready"
else
    echo "  not ready"
fi

echo
echo "Application:"
if container_running "$APP_CONTAINER"; then
    version="$(docker exec "$APP_CONTAINER" sis version 2>/dev/null || echo "not responding")"
    echo "  $version"
else
    echo "  container is not running"
fi

echo
echo "Image:"
if docker image inspect "$APP_IMAGE" >/dev/null 2>&1; then
    docker image inspect --format '  {{.RepoTags}} ({{.Size}} bytes)' "$APP_IMAGE"
else
    echo "  $APP_IMAGE (not built)"
fi
