#!/usr/bin/env bash
#
# push.sh - tag the local application image and push it to Docker Hub.
# Requires DOCKERHUB_USER (and optionally DOCKERHUB_TOKEN) in .env.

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

: "${DOCKERHUB_USER:=}"
: "${APP_NAME:=sis-project-app}"
: "${APP_TAG:=v1.0}"
: "${APP_IMAGE:=sis-project-app:local}"

if [[ -z "$DOCKERHUB_USER" || "$DOCKERHUB_USER" == "your-dockerhub-username" ]]; then
    die "Set DOCKERHUB_USER in $PROJECT_ROOT/.env to your Docker Hub username."
fi

if ! docker image inspect "$APP_IMAGE" >/dev/null 2>&1; then
    die "Image '$APP_IMAGE' was not found. Run ./scripts/start.sh first."
fi

target="${DOCKERHUB_USER}/${APP_NAME}"

if [[ -n "${DOCKERHUB_TOKEN:-}" ]]; then
    printf '%s' "$DOCKERHUB_TOKEN" |
        docker login --username "$DOCKERHUB_USER" --password-stdin
else
    log_info "DOCKERHUB_TOKEN is not set; using the existing Docker CLI session."
    log_info "If the push is rejected, run: docker login --username $DOCKERHUB_USER"
fi

log_info "Tagging $APP_IMAGE as $target:$APP_TAG and $target:latest"
docker tag "$APP_IMAGE" "$target:$APP_TAG"
docker tag "$APP_IMAGE" "$target:latest"

log_info "Pushing $target:$APP_TAG ..."
docker push "$target:$APP_TAG"
log_info "Pushing $target:latest ..."
docker push "$target:latest"

log_ok "Image published: https://hub.docker.com/r/$DOCKERHUB_USER/$APP_NAME"
log_info "Pull it with: docker pull $target:$APP_TAG"
