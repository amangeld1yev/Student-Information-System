# Changelog

All notable changes to this project are documented here.
The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/)
and [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Planned

- Pagination for `list`.
- Optional JSON output.
- Structured logging.

## [1.0.0] - 2025-12-18

### Added

- C++17 command-line Student Information System.
- CRUD commands: `add`, `list`, `get`, `update`, `delete`.
- PostgreSQL persistence through libpqxx with parameterised SQL.
- Transaction helper with commit/rollback semantics.
- Input validation and normalisation for all fields.
- Structured logging to stderr and optional log file.
- Multi-stage Dockerfile running as a non-root user.
- Idempotent Bash orchestration: `start.sh`, `stop.sh`, `reset.sh`,
  `status.sh`, `push.sh`.
- Private Docker network, named data volume and `pg_isready` readiness check.
- Unit tests for validation, CLI parsing, logging, output and the model.
- Integration tests for CRUD, constraints, filters and transaction rollback.
- GitHub Actions CI with ShellCheck, build, unit, integration and Docker jobs.
- Tag-based Docker Hub publishing workflow.
- README, INSTALL, MANUAL, architecture, demo and presentation documents.
- GitHub issue/PR templates and wiki pages.

### Security

- No database port published to the host.
- Secrets kept in `.env` (git-ignored) and GitHub Actions secrets.
- Container runs as an unprivileged user.
