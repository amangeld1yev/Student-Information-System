#!/usr/bin/env bash
#
# Shared helpers for the SIS orchestration scripts.
# This file is meant to be sourced, never executed directly.

if [[ "${BASH_SOURCE[0]}" == "$0" ]]; then
    echo "scripts/lib/common.sh is a helper library and must be sourced." >&2
    exit 1
fi

if [[ -t 1 ]]; then
    C_RESET=$'\033[0m'
    C_GREEN=$'\033[0;32m'
    C_YELLOW=$'\033[0;33m'
    C_RED=$'\033[0;31m'
    C_BLUE=$'\033[0;34m'
else
    C_RESET=""
    C_GREEN=""
    C_YELLOW=""
    C_RED=""
    C_BLUE=""
fi

log_info() { printf '%s[INFO]%s %s\n' "$C_BLUE" "$C_RESET" "$*"; }
log_ok() { printf '%s[ OK ]%s %s\n' "$C_GREEN" "$C_RESET" "$*"; }
log_warn() { printf '%s[WARN]%s %s\n' "$C_YELLOW" "$C_RESET" "$*" >&2; }
log_error() { printf '%s[FAIL]%s %s\n' "$C_RED" "$C_RESET" "$*" >&2; }

die() {
    log_error "$*"
    exit 1
}

# ERR trap helper. Call as: trap 'sis_on_error "$LINENO" "$?"' ERR
sis_on_error() {
    local line="$1"
    local code="$2"
    local name="${SIS_SCRIPT_NAME:-script}"
    log_error "$name failed at line $line (exit code $code)."
}

# Loads KEY=VALUE pairs from a .env file, creating it from .env.example when
# missing. CRLF characters are stripped so files edited on Windows also work.
load_env() {
    local env_file="$1"
    local example_file="${env_file}.example"

    if [[ ! -f "$env_file" ]]; then
        [[ -f "$example_file" ]] || die "Missing $env_file and $example_file."
        cp "$example_file" "$env_file"
        log_warn "Created $env_file from $example_file; review the values."
    fi

    set -a
    # shellcheck disable=SC1090,SC1091
    source <(tr -d '\r' < "$env_file")
    set +a
}

require_cmd() {
    command -v "$1" >/dev/null 2>&1 ||
        die "Required command '$1' is not installed or not in PATH."
}

require_docker() {
    require_cmd docker
    docker info >/dev/null 2>&1 ||
        die "Docker daemon is not reachable. Start Docker and try again."
}

container_exists() {
    docker container inspect "$1" >/dev/null 2>&1
}

container_running() {
    [[ "$(docker container inspect --format '{{.State.Running}}' "$1" 2>/dev/null)" == "true" ]]
}

ensure_network() {
    local name="$1"
    if docker network inspect "$name" >/dev/null 2>&1; then
        log_info "Docker network '$name' already exists."
    else
        docker network create "$name" >/dev/null
        log_ok "Created Docker network '$name'."
    fi
}

ensure_volume() {
    local name="$1"
    if docker volume inspect "$name" >/dev/null 2>&1; then
        log_info "Docker volume '$name' already exists."
    else
        docker volume create "$name" >/dev/null
        log_ok "Created Docker volume '$name'."
    fi
}

wait_for_postgres() {
    local container="$1"
    local user="$2"
    local db="$3"
    local timeout="${4:-60}"
    local waited=0

    log_info "Waiting for PostgreSQL (timeout ${timeout}s)..."
    until docker exec "$container" pg_isready -U "$user" -d "$db" >/dev/null 2>&1; do
        if ((waited >= timeout)); then
            docker logs --tail 40 "$container" >&2 || true
            die "PostgreSQL did not become ready within ${timeout}s."
        fi
        sleep 2
        waited=$((waited + 2))
    done
    log_ok "PostgreSQL is ready."
}

# Applies the schema, retrying while the PostgreSQL entrypoint finishes its
# first-start initialisation (the temporary initdb server can accept
# connections briefly before the real server is ready).
apply_schema() {
    local container="$1"
    local user="$2"
    local db="$3"
    local schema="$4"
    local attempt

    for attempt in 1 2 3 4 5 6 7 8 9 10; do
        if docker exec -i "$container" \
            psql -v ON_ERROR_STOP=1 -U "$user" -d "$db" \
            <"$schema" >/dev/null 2>&1; then
            return 0
        fi
        log_warn "Schema application failed (attempt ${attempt}/10); retrying in 2s..."
        sleep 2
    done

    log_error "Could not apply the schema. Showing the psql error below:"
    docker exec -i "$container" \
        psql -v ON_ERROR_STOP=1 -U "$user" -d "$db" <"$schema" || true
    return 1
}

stop_and_remove_container() {
    local name="$1"
    if ! container_exists "$name"; then
        log_info "Container '$name' does not exist; skipping."
        return 0
    fi
    if container_running "$name"; then
        docker stop "$name" >/dev/null
        log_ok "Stopped container '$name'."
    fi
    docker rm "$name" >/dev/null
    log_ok "Removed container '$name'."
}

remove_network_if_exists() {
    local name="$1"
    if docker network inspect "$name" >/dev/null 2>&1; then
        docker network rm "$name" >/dev/null
        log_ok "Removed network '$name'."
    else
        log_info "Network '$name' does not exist; skipping."
    fi
}

remove_volume_if_exists() {
    local name="$1"
    if docker volume inspect "$name" >/dev/null 2>&1; then
        docker volume rm "$name" >/dev/null
        log_ok "Removed volume '$name'."
    else
        log_info "Volume '$name' does not exist; skipping."
    fi
}
