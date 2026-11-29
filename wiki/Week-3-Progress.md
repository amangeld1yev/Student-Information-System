# Week 3 progress (09/12 – 18/12)

## Goals

- Finish unit and integration tests.
- GitHub Actions: shellcheck, build, unit, integration, Docker.
- Publish the application image to Docker Hub.
- Complete README, INSTALL, MANUAL and wiki.
- Release `v1.0`, rehearse the demo, submit on Blackboard.

## Completed

- [x] Unit tests: validation, CLI parser, logger, output, model (20+ cases).
- [x] Integration tests: create/find, duplicate e-mail, partial update,
      delete, filters, missing rows, transaction rollback.
- [x] `tests/test_framework.hpp` — zero-dependency assertions.
- [x] CI workflow with four verification jobs and a tag-based publish job.
- [x] PostgreSQL 16 service in CI with schema applied by `psql`.
- [x] Docker image build + `sis version` smoke test in CI.
- [x] `push.sh` with token support (`DOCKERHUB_TOKEN`).
- [x] README with architecture, quick start, rubric mapping.
- [x] INSTALL with Ubuntu/WSL2 setup and troubleshooting.
- [x] MANUAL with commands, exit codes, env vars, backup/restore.
- [x] `docs/ARCHITECTURE.md`, `docs/DEMO.md`, `docs/PRESENTATION.md`.
- [x] Weekly wiki notes and technical pages.
- [x] Release tag `v1.0`.

## Test summary

```text
Unit tests:        20+ assertions/10 test cases
Integration tests: 7 test cases (real PostgreSQL)
CI jobs:           ShellCheck, build+unit, integration, Docker, publish
```

## CI pipeline

1. **ShellCheck** — `scripts/*.sh`, `scripts/lib/*.sh`, `sis`.
2. **Build and unit tests** — Ubuntu 24.04, CMake, CTest.
3. **Integration tests** — PostgreSQL service, schema, CTest.
4. **Docker build** — image + smoke test.
5. **Publish** — on `v*` tags with repository secrets.

## Release

```bash
git checkout main
git pull
git tag -a v1.0 -m "SIS v1.0 - CRUD, Docker, tests, CI"
git push origin v1.0
```

## Problems

| Problem | Solution |
|---|---|
| Integration tests need a database in CI | GitHub Actions `services: postgres` + schema step |
| Unit job should not require PostgreSQL | integration binary skips when `SIS_TEST_DATABASE_URL` is unset |
| CI publishing only on releases | job guarded by `startsWith(github.ref, 'refs/tags/v')` |
| Demo must be repeatable | `reset.sh` + `start.sh` twice + fixed CLI script |

## Submission

- [x] GitHub repository URL
- [x] Public Docker Hub image URL
- [x] Blackboard zip: `STUDENTNUMBER - NAME - SURNAME.zip`
- [ ] Presentation attendance (22–29/12)

## Lessons learned

- Readiness is not the same as "container started"; always probe the service.
- Idempotency must be designed, not added later.
- Keeping SQL behind a repository makes database tests straightforward.
- CI catches platform differences (package names, compilers) early.
