# Contributing

This is an individual study project, but the workflow follows a normal
team process so that the GitHub activity is meaningful and reviewable.

## Branch strategy

```text
main       protected, release-ready only
develop    protected, integration branch
feature/*  one branch per issue
fix/*      bug fixes
release/*  release preparation
```

No direct pushes to `main` or `develop`. Open a pull request and complete the
self-review checklist.

## Commits

Use [Conventional Commits](https://www.conventionalcommits.org/):

```text
feat: add student search filter
fix: roll back transaction on duplicate email
test: cover update with missing student
docs: describe Docker network setup
ci: add PostgreSQL service to integration job
chore: update .gitignore
```

A commit should contain one logical change. Reference issues:

```text
feat(repo): implement partial update

Closes #4
```

## Pull requests

1. Create a branch from `develop`.
2. Implement, test and document the change.
3. Run locally:

   ```bash
   cmake --build build --parallel
   ctest --test-dir build --output-on-failure
   shellcheck scripts/*.sh scripts/lib/*.sh sis
   ./scripts/start.sh
   ```

4. Open a PR into `develop` using the template.
5. Add a review comment (self-review is acceptable) and merge after CI is
   green.
6. Delete the branch.

## Code style

- C++17, 4-space indentation, braces on the same line.
- `snake_case` for variables, `PascalCase` for types, `camelCase` for methods.
- No `using namespace` in headers.
- All SQL values must be bound with `exec_params`.
- New behaviour requires a test.
- Keep functions small and errors explicit.

## Shell scripts

- `#!/usr/bin/env bash` and `set -euo pipefail`.
- Quote expansions.
- `local` for function variables.
- Check resources before creating/removing them.
- Must pass `shellcheck scripts/*.sh scripts/lib/*.sh sis`.

## Security

- Never commit `.env`, passwords, tokens or dumps.
- Do not publish the PostgreSQL port.
- Keep the runtime image non-root.
- Report security issues privately to the author.

## Documentation

Update the relevant documents when behaviour changes:

- `README.md` — overview, quick start, links;
- `MANUAL.md` — user-facing commands and options;
- `INSTALL.md` — setup and troubleshooting;
- `docs/` and `wiki/` — design and progress notes.
