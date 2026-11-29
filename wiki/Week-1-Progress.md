# Week 1 progress (25/11 – 01/12)

## Goals

- Create the GitHub repository with the school e-mail.
- Create the Docker Hub account with the school e-mail.
- Set up the Ubuntu/WSL2 development environment.
- Create the project board, milestones and initial issues.
- Add the repository skeleton, CMake build and validation layer.

## Completed

- [x] Public GitHub repository, `main` and `develop` branches.
- [x] Branch protection rules prepared for `main` and `develop`.
- [x] Project board columns: Backlog / Ready / In Progress / In Review / Done.
- [x] Milestones M1, M2, M3.
- [x] Issues #1–#5 created with acceptance criteria.
- [x] `README.md`, `LICENSE`, `.gitignore`, `.gitattributes`.
- [x] Directory layout: `include/`, `src/`, `tests/`, `scripts/`, `docs/`.
- [x] CMake project with libpqxx discovery (pkg-config with CMake fallback).
- [x] `Student` model.
- [x] Validation rules for id, name, surname, department and e-mail.
- [x] Unit tests for validation.
- [x] Configuration loader for environment variables.

## Commits

```text
chore: initialize repository with README, LICENSE and .gitignore
build: add CMake skeleton with libpqxx discovery
feat: add Student model
feat: implement input validation rules
test: add validation unit tests
docs: describe project scope and architecture
feat: add configuration loader for environment variables
```

## Decisions

- **Custom test harness** instead of GoogleTest: no network dependency during
  the build, which keeps CI and offline builds simple.
- **pkg-config first** in CMake because Ubuntu's `libpqxx-dev` ships
  `libpqxx.pc`; the CMake config package is a fallback.
- Validation normalises before checking: trim names, upper-case departments,
  lower-case e-mails.

## Problems

| Problem | Solution |
|---|---|
| Choosing a libpqxx discovery method | `pkg_check_modules(... IMPORTED_TARGET libpqxx)` with a `find_package` fallback |
| Windows line endings break shebangs | `.gitattributes` forces `eol=lf` for scripts |

## Next week

- PostgreSQL schema and connection layer.
- Dockerfile and the first orchestration scripts.
- Repository CRUD.

## Check-in 02/12

- 5+ commits, 3+ issues, 2+ PRs — done.
