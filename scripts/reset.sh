#!/usr/bin/env bash
#
# reset.sh - remove the containers, the private network and the data volume.
#            This permanently deletes all student records.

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

log_warn "Resetting SIS: containers, network and volume '$VOLUME_NAME' will be deleted."
stop_and_remove_container "$APP_CONTAINER"
stop_and_remove_container "$PG_CONTAINER"
remove_network_if_exists "$NETWORK_NAME"
remove_volume_if_exists "$VOLUME_NAME"

log_ok "Reset complete. Run ./scripts/start.sh for a fresh environment."
