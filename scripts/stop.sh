#!/usr/bin/env bash
#
# stop.sh - stop and remove the application and PostgreSQL containers and
#           the private Docker network. The data volume is preserved.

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

: "${PG_CONTAINER:=sis-postgres}"
: "${APP_CONTAINER:=sis-app}"
: "${NETWORK_NAME:=sis-net}"
: "${VOLUME_NAME:=sis-pgdata}"

log_info "Stopping SIS"
stop_and_remove_container "$APP_CONTAINER"
stop_and_remove_container "$PG_CONTAINER"
remove_network_if_exists "$NETWORK_NAME"

log_ok "SIS stopped. Data volume '$VOLUME_NAME' was preserved."
log_info "Run ./scripts/reset.sh to delete the volume as well."
