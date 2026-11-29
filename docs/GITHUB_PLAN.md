# GitHub Activity and Process Plan

The rubric awards **20 points** for GitHub activity and process management:
commits, pull requests, issues, reviews, wiki/docs and project-board updates.
This document gives a concrete plan that satisfies every minimum.

| Activity | Minimum | Plan in this document |
|---|---|---|
| Meaningful commits | 20 | 30 |
| Issues | 8 | 14 |
| Pull requests | 6 | 8 |
| Code reviews | 5 | 6 self-reviews + optional peer review |
| Wiki edits | 10 | 12 pages, updated weekly |
| Project board updates | 15 | 20+ moves |

> Use the **official school e-mail** for both GitHub and Docker Hub. This is a
> disqualifying requirement if ignored.

---

## 1. Repository setup

1. Create a **public** repository `sis-project` with the school e-mail account.
2. Add a short description, the MIT license and the topics:
   `cpp`, `postgresql`, `docker`, `libpqxx`, `bash`, `system-programming`.
3. Create the initial `README.md` and `.gitignore` on `main` (the only direct
   commit allowed before branch protection).
4. Create `develop` from `main`.
5. Protect both branches:
   - **Settings → Branches → Add branch protection rule**
   - require a pull request before merging;
   - require status checks (`ShellCheck`, `Build and unit tests`,
     `Integration tests (PostgreSQL)`, `Docker image build`);
   - disallow direct pushes and force pushes.
6. Enable **Issues**, **Projects**, **Wiki** and **Actions**.
7. Add repository secrets `DOCKERHUB_USERNAME` and `DOCKERHUB_TOKEN`.

```bash
git init
git add .
git commit -m "chore: initial project skeleton"
git branch -M main
git remote add origin git@github.com:YOUR_GITHUB_USERNAME/sis-project.git
git push -u origin main
git checkout -b develop
git push -u origin develop
```

---

## 2. Milestones

| Milestone | Due date | Scope |
|---|---|---|
| `M1 - Planning and skeleton` | 01/12/2025 | Repository, docs skeleton, CMake, Student model, validation |
| `M2 - Containers and orchestration` | 08/12/2025 | Dockerfile, network/volume, start/stop/status, schema, repository |
| `M3 - Application, tests, delivery` | 18/12/2025 | CLI, logging, tests, CI, Docker Hub, docs, v1.0 |

Create them in **Issues → Milestones**.

---

## 3. Issue list (14)

| # | Title | Labels | Milestone |
|---|---|---|---|
| 1 | Set up CMake project skeleton and directory layout | `chore`, `build` | M1 |
| 2 | Implement Student model and validation rules | `feat`, `core` | M1 |
| 3 | Create PostgreSQL schema and connection layer | `feat`, `database` | M1 |
| 4 | Implement CRUD repository with parameterised SQL | `feat`, `database` | M2 |
| 5 | Implement CLI parser and commands | `feat`, `cli` | M2 |
| 6 | Add structured logging and exit-code mapping | `feat`, `core` | M2 |
| 7 | Write multi-stage Dockerfile and .dockerignore | `feat`, `docker` | M2 |
| 8 | Implement idempotent start.sh, stop.sh and status.sh | `feat`, `bash` | M2 |
| 9 | Add reset.sh and idempotent schema re-application | `feat`, `bash` | M2 |
| 10 | Add unit tests for validation, parser, logger and output | `test` | M3 |
| 11 | Add integration tests and transaction rollback test | `test`, `database` | M3 |
| 12 | Set up GitHub Actions CI | `ci` | M3 |
| 13 | Publish the application image to Docker Hub | `docker`, `docs` | M3 |
| 14 | Write final documentation and presentation materials | `docs` | M3 |

### Issue template

Every issue uses the template in `.github/ISSUE_TEMPLATE/task.md` and contains
a goal and acceptance criteria, for example:

```markdown
## Goal
`./scripts/start.sh` can be executed twice without errors.

## Acceptance criteria
- [ ] network/volume are reused if they exist
- [ ] PostgreSQL readiness is checked with pg_isready
- [ ] the app container is recreated
- [ ] second run exits with code 0
- [ ] shellcheck is clean
```

---

## 4. Branch and pull-request plan (8 PRs)

```text
main
 └── develop
      ├── feature/project-skeleton      -> PR #1
      ├── feature/student-validation    -> PR #2
      ├── feature/docker-orchestration  -> PR #3
      ├── feature/cpp-crud-cli          -> PR #4
      ├── feature/tests-and-ci          -> PR #5
      ├── feature/docs-and-dockerhub    -> PR #6
      ├── release/v1.0                  -> PR #7 (develop -> main)
      └── fix/demo-polish               -> PR #8
```

| PR | Source → target | Closes | Main content |
|---|---|---|---|
| #1 | `feature/project-skeleton` → `develop` | #1 | CMake, folders, `.gitignore`, LICENSE, README skeleton |
| #2 | `feature/student-validation` → `develop` | #2, #3 | Student, validation, logger, schema, Database |
| #3 | `feature/docker-orchestration` → `develop` | #7, #8, #9 | Dockerfile, start/stop/reset/status, `.env.example` |
| #4 | `feature/cpp-crud-cli` → `develop` | #4, #5, #6 | Repository, CLI parser, Application, output |
| #5 | `feature/tests-and-ci` → `develop` | #10, #11, #12 | Unit tests, integration tests, CI workflow |
| #6 | `feature/docs-and-dockerhub` → `develop` | #13, #14 | push.sh, README/INSTALL/MANUAL, docs, wiki |
| #7 | `release/v1.0` → `main` | - | Release notes, version tag `v1.0` |
| #8 | `fix/demo-polish` → `develop` | new issue | Fixes found during the demo rehearsal |

Branch commands:

```bash
git checkout develop
git pull
git checkout -b feature/docker-orchestration
# ... work, commit ...
git push -u origin feature/docker-orchestration
# open a PR into develop; merge after review and green CI
```

### PR description

Use `.github/PULL_REQUEST_TEMPLATE.md`. Every PR must include:

- summary and linked issue (`Closes #N`),
- type of change,
- how it was tested (commands),
- the self-review checklist with all boxes ticked.

---

## 5. Commit plan (30 meaningful commits)

Commit messages follow **Conventional Commits**. Examples include a body and a
`Closes` trailer where useful.

### Week 1 — planning and skeleton (8 commits)

```text
1.  chore: initialize repository with README, LICENSE and .gitignore
2.  build: add CMake skeleton with libpqxx discovery
3.  feat: add Student model
4.  feat: implement input validation rules
5.  test: add validation unit tests
6.  docs: describe project scope and architecture
7.  feat: add configuration loader for environment variables
8.  chore: add issue and pull-request templates
```

### Week 2 — containers and persistence (11 commits)

```text
9.  feat(db): add PostgreSQL schema with constraints and indexes
10. feat(db): add connection wrapper with retry and transaction helper
11. feat(repo): implement create and findById with parameterised SQL
12. feat(repo): implement list with department, search and limit filters
13. feat(repo): implement partial update and delete
14. feat(cli): add argument parser with aliases and validation
15. feat(cli): implement add, list, get, update and delete commands
16. feat(log): add timestamped logger with configurable level
17. feat(docker): add multi-stage Dockerfile and non-root runtime user
18. feat(scripts): add idempotent start.sh and stop.sh
19. feat(scripts): add status.sh and reset.sh
```

### Week 3 — tests, CI, docs, release (11 commits)

```text
20. test: add CLI parser and logger unit tests
21. test: add output formatting tests
22. test: add repository integration tests
23. test: verify transaction rollback on constraint violation
24. ci: add GitHub Actions workflow with shellcheck and tests
25. ci: add PostgreSQL service for integration tests
26. ci: add Docker build and tag-based publish job
27. feat(scripts): add push.sh for Docker Hub
28. docs: complete README, INSTALL and MANUAL
29. docs: add demo script, presentation outline and Q&A
30. chore(release): prepare v1.0 release notes
```

Example full commit:

```text
feat(repo): implement create and findById with parameterised SQL

- add StudentRepository with create/findById/list
- bind all values through exec_params
- map unique violations to DuplicateEmailError
- add integration test for create + find

Closes #4
```

Rules:

- one logical change per commit;
- no "fix", "update", "asdf" messages;
- reference the issue in the commit or PR;
- commit regularly — last-minute bursts lose points.

---

## 6. Review plan (5+ reviews)

GitHub allows commenting on your own pull requests; the rubric accepts
self-review. Write substantive comments, not "LGTM".

| PR | Review comment example |
|---|---|
| #2 | "Should `validateEmail` reject consecutive dots? Added a check and a test." |
| #3 | "The readiness loop uses `pg_isready`; timeout path prints `docker logs` for diagnosis." |
| #4 | "`update` uses `COALESCE(NULLIF($n, ''), column)`; empty values cannot overwrite data." |
| #5 | "Integration tests truncate the table per test; safe because they use a dedicated DB." |
| #6 | "README links the public Docker Hub image and maps each rubric criterion to files." |
| #8 | "Verified `start.sh` twice after a reset; exit code 0 both times." |

Review checklist to paste into each PR:

```markdown
- [x] Builds locally
- [x] Tests pass
- [x] ShellCheck clean
- [x] start.sh idempotent
- [x] No secrets committed
- [x] Docs updated
```

Optional peer review: ask a classmate to review one PR; even a short comment
counts and strengthens the process score.

---

## 7. GitHub Projects board

Create a project `SIS Term Project` with columns:

```text
Backlog | Ready | In Progress | In Review | Done
```

Recommended custom fields: `Week` (1/2/3), `Area` (C++/Docker/Bash/CI/Docs),
`Priority` (P1/P2/P3).

Update cadence (20+ updates):

| Day | Board update |
|---|---|
| 25/11 | Add all 14 issues to Backlog, move #1 to In Progress |
| 26/11 | #1 Done, #2 In Progress |
| 27/11 | #2 In Review, open PR #1 |
| 01/12 | PR #1 merged, #3 Ready |
| 02/12 | Week 1 check-in; #4 In Progress |
| 03/12 | #7 In Progress |
| 05/12 | #8 In Progress |
| 08/12 | Week 2 check-in; #8/#9 Done |
| 09/12 | #10 In Progress |
| 10/12 | #11 In Review |
| 11/12 | #12 In Progress |
| 12/12 | CI green, #13 In Progress |
| 15/12 | Docs PR #6 In Review |
| 16/12 | Release PR #7 merged |
| 17/12 | Demo rehearsal, #8 fix PR |
| 18/12 | Submission, everything Done |

Use **automation**: "Item closed → Done", "PR opened → In Review".

---

## 8. Wiki plan (12 pages, 10+ edits)

Create these pages under the **Wiki** tab:

1. `Home.md` — project overview and navigation
2. `Week-1-Progress.md` — planning, setup, first commits
3. `Week-2-Progress.md` — Docker, Bash, CRUD
4. `Week-3-Progress.md` — tests, CI, release, submission
5. `Architecture.md` — containers, network, volume, layers
6. `CLI-Cheat-Sheet.md` — every command with examples
7. `Docker-and-Bash.md` — idempotency, readiness, script walkthrough
8. `Database.md` — schema, constraints, transactions, backup
9. `Testing.md` — unit vs integration, how to run
10. `Troubleshooting.md` — common errors and fixes
11. `FAQ.md` — design questions and answers
12. `Presentation-Notes.md` — demo steps and Q&A

Ready-to-paste content is in the `wiki/` directory. Each weekly page should be
edited at the check-in, which alone gives 12+ edits.

---

## 9. Daily schedule

### Week 1 (25/11 – 01/12)

| Date | Work | Commits/PRs |
|---|---|---|
| 25/11 | Create repo, project board, milestones, issues #1–#5 | 1 commit |
| 26/11 | CMake skeleton, folders, `.gitignore` | 2 commits |
| 27/11 | Student model + validation | 2 commits, PR #1 |
| 28/11 | Validation tests | 1 commit |
| 29/11 | Config + logging skeleton | 1 commit |
| 30/11 | Wiki pages Home + Week 1 | wiki edit |
| 01/12 | Review PR #1, merge, update board | PR #2 opened |

**Check-in 02/12:** 5+ commits, 3+ issues, 2+ PRs (achieved).

### Week 2 (02/12 – 08/12)

| Date | Work |
|---|---|
| 02/12 | Schema, Database wrapper |
| 03/12 | Repository create/find/list |
| 04/12 | Repository update/delete + tests |
| 05/12 | CLI parser and commands |
| 06/12 | Dockerfile + `.env.example` |
| 07/12 | start/stop/status/reset + idempotency test |
| 08/12 | Integration test, Week 2 wiki, merge PRs #2–#3 |

**Check-in 09/12:** Docker containers and Bash scripts ready.

### Week 3 (09/12 – 18/12)

| Date | Work |
|---|---|
| 09/12 | Unit tests, review PRs |
| 10/12 | Integration tests + rollback test |
| 11/12 | CI workflow + PostgreSQL service |
| 12/12 | Docker build job + publish job |
| 13/12 | push.sh, Docker Hub image |
| 14/12 | README/INSTALL/MANUAL |
| 15/12 | Architecture, demo, presentation docs |
| 16/12 | Release PR #7, tag `v1.0` |
| 17/12 | Demo rehearsal, fixes, final wiki updates |
| 18/12 | Blackboard submission |

---

## 10. Release and submission

```bash
# after PR #7 is merged into main
git checkout main
git pull
git tag -a v1.0 -m "SIS v1.0 - CRUD, Docker, tests, CI"
git push origin v1.0
```

Create a GitHub **Release** from tag `v1.0` with the `CHANGELOG.md` content and
the Docker Hub link.

Blackboard submission:

1. Zip the whole project folder (without `.env`, `build/`, `.git` if the
   instructions require a clean archive).
2. Name it exactly: `STUDENTNUMBER - NAME - SURNAME.zip`
   (for example `20240001 - ALI - YILMAZ.zip`).
3. Upload before **18/12/2025**.
4. Submit the GitHub URL and Docker Hub URL.
5. Attend the presentation (22–29/12/2025). Non-attendance = 0.

```bash
zip -r "20240001 - ALI - YILMAZ.zip" . \
  -x ".git/*" "build/*" ".env" "*.log"
```

---

## 11. Optional `gh` CLI commands

```bash
gh repo edit --add-topic cpp,postgresql,docker,bash
gh label create "database" --color 1f77b4
gh issue create --title "Implement CRUD repository" --label feat,database \
  --milestone "M2 - Containers and orchestration"
gh pr create --base develop --head feature/cpp-crud-cli \
  --title "feat: CRUD repository and CLI commands" --body "Closes #4, #5"
gh pr review 3 --comment --body "Verified rollback test and parameter binding."
```

---

## 12. Self-audit before submission

- [ ] 20+ commits with meaningful messages
- [ ] 8+ issues, all linked to PRs or commits
- [ ] 6+ PRs, none merged without a review comment
- [ ] 5+ review comments (self-review is acceptable)
- [ ] 10+ wiki edits, weekly notes present
- [ ] 15+ project-board moves
- [ ] `main` and `develop` protected; no direct pushes
- [ ] CI green on the latest `main` commit
- [ ] Tag `v1.0` and GitHub Release created
- [ ] Docker Hub image public and linked in README
- [ ] Presentation materials ready
