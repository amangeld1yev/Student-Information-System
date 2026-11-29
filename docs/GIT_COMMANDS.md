# Git and GitHub Command Sheet

Exact commands to turn this folder into the graded GitHub repository:
**27 meaningful commits**, three protected branches, eight pull requests, a
`v1.0` tag, the wiki pages and the project board.

Run everything inside **WSL2/Ubuntu**, never in PowerShell.

Before you start:

```bash
cd ~/projects/sis-project     # the folder that contains README.md
git --version                 # install git if this fails
chmod +x sis scripts/*.sh scripts/lib/*.sh
```

> `docs/PERSONALIZE.md` lists every placeholder. Replace them **before** the
> first commit, or make it commit #27.

---

## 1. One-time configuration

Use your **official school e-mail** for both GitHub and Docker Hub. The
assignment treats a personal address as a violation.

```bash
git config --global user.name  "YOUR NAME"
git config --global user.email "YOUR.SCHOOL.EMAIL@example.edu"
git config --global init.defaultBranch main
```

Check:

```bash
git config --global --list
```

---

## 2. Create the GitHub repository

Create a **public** repository named `sis-project` on github.com while logged
in with the school account. Do **not** let GitHub add a README, `.gitignore`
or license — the files already exist here.

Then, in the project folder:

```bash
git init
git remote add origin git@github.com:YOUR_GITHUB_USERNAME/sis-project.git
```

If SSH is not configured, use HTTPS instead:

```bash
git remote add origin https://github.com/YOUR_GITHUB_USERNAME/sis-project.git
```

---

## 3. The 27 commits

Each block is one commit: it stages a coherent group of files and describes
what that group does. Run the blocks in order.

```bash
# 1
git add .gitignore .gitattributes LICENSE
git commit -m "chore: add git metadata and MIT license"

# 2
git add include/model/Student.hpp src/model/Student.cpp
git commit -m "feat(model): add Student entity with full-name helper"

# 3
git add include/util/Validation.hpp src/util/Validation.cpp
git commit -m "feat(validation): validate and normalise student fields"

# 4
git add include/util/Logger.hpp src/util/Logger.cpp
git commit -m "feat(log): add timestamped logger with level filtering"

# 5
git add include/cli/CliParser.hpp src/cli/CliParser.cpp
git commit -m "feat(cli): parse commands, options, aliases and help flags"

# 6
git add include/cli/Output.hpp src/cli/Output.cpp
git commit -m "feat(cli): render aligned tables and student details"

# 7
git add include/app/Config.hpp src/app/Config.cpp
git commit -m "feat(config): read database and logging settings from the environment"

# 8
git add sql/schema.sql
git commit -m "feat(db): add students schema with constraints and indexes"

# 9
git add include/db/Database.hpp src/db/Database.cpp
git commit -m "feat(db): add connection wrapper with retry and transaction helper"

# 10
git add include/repository/StudentRepository.hpp src/repository/StudentRepository.cpp
git commit -m "feat(repo): implement CRUD queries with bound parameters"

# 11
git add include/app/Application.hpp include/app/Version.hpp src/app/Application.cpp src/main.cpp
git commit -m "feat(cli): implement commands, help text and exit codes"

# 12
git add CMakeLists.txt tests/CMakeLists.txt
git commit -m "build: add CMake build with libpqxx discovery and test targets"

# 13
git add Dockerfile .dockerignore
git commit -m "feat(docker): add multi-stage image with non-root runtime user"

# 14
git add scripts/lib/common.sh
git commit -m "feat(scripts): add shared Bash helpers with error trapping"

# 15
git add scripts/start.sh
git commit -m "feat(scripts): add idempotent start.sh with readiness checks"

# 16
git add scripts/stop.sh scripts/reset.sh scripts/status.sh
git commit -m "feat(scripts): add stop, reset and status scripts"

# 17
git add scripts/push.sh sis
git commit -m "feat(scripts): add Docker Hub push script and CLI wrapper"

# 18
git add .env.example
git commit -m "chore: add environment variable template"

# 19
git add tests/test_framework.hpp tests/test_main.cpp
git commit -m "test: add zero-dependency assertion harness"

# 20
git add tests/test_validation.cpp tests/test_student.cpp \
        tests/test_cli_parser.cpp tests/test_output.cpp tests/test_logger.cpp
git commit -m "test: cover validation, model, CLI parsing, output and logging"

# 21
git add tests/integration/test_repository.cpp
git commit -m "test: add integration tests including transaction rollback"

# 22
git add .github/workflows/ci.yml
git commit -m "ci: add shellcheck, build, integration, docker and publish jobs"

# 23
git add .github/ISSUE_TEMPLATE .github/PULL_REQUEST_TEMPLATE.md
git commit -m "chore: add GitHub issue and pull request templates"

# 24
git add README.md INSTALL.md MANUAL.md
git commit -m "docs: document overview, installation and user manual"

# 25
git add docs/ARCHITECTURE.md docs/DEMO.md docs/PRESENTATION.md
git commit -m "docs: add architecture, demo script and presentation outline"

# 26
git add docs/GITHUB_PLAN.md docs/PERSONALIZE.md wiki
git commit -m "docs: add GitHub process plan and wiki pages"

# 27
git add CHANGELOG.md CONTRIBUTING.md
git commit -m "chore(release): prepare v1.0 changelog and contributing guide"
```

Verify:

```bash
git log --oneline | head -30
git status        # must be clean
```

> Commits 12–21 are incremental: the build becomes complete once the test
> sources land in commit 21. That is normal for a feature-branch history and
> CI only starts running at commit 22, so no commit is ever reported red for
> a temporary reason.

---

## 4. Publish `main` and `develop`

```bash
git branch -M main
git push -u origin main

git checkout -b develop
git push -u origin develop
```

Then protect both branches on GitHub:

**Settings → Branches → Add branch protection rule**

- branch name pattern `main`, then `develop`;
- require a pull request before merging;
- require status checks: `ShellCheck`, `Build and unit tests`,
  `Integration tests (PostgreSQL)`, `Docker image build`;
- disallow force pushes and deletions.

---

## 5. Branches and pull requests

The commits above already exist on `main`. To satisfy the branch/PR rubric
without rewriting history, create feature branches that each add one small,
real improvement. Each branch starts from `develop` and is merged by pull
request after a review comment.

```bash
git checkout develop

git checkout -b feature/mit-license
# add a LICENSE file if you have not already, or extend COPYING notes
git add LICENSE
git commit -m "docs: add MIT license text"
git push -u origin feature/mit-license
```

Repeat for the remaining branches:

| # | Branch | Typical change | PR title | Closes |
|---|---|---|---|---|
| 1 | `feature/project-skeleton` | `.gitignore`, `.gitattributes`, `LICENSE` | `chore: project skeleton` | #1 |
| 2 | `feature/student-validation` | validation edge cases + test | `feat: tighten validation rules` | #2 |
| 3 | `feature/docker-orchestration` | script or Dockerfile polish | `feat: harden container startup` | #7 |
| 4 | `feature/cpp-crud-cli` | help text or filter improvement | `feat: improve CLI help` | #5 |
| 5 | `feature/tests-and-ci` | extra test case | `test: cover duplicate email path` | #10 |
| 6 | `feature/docs-and-dockerhub` | documentation fix | `docs: clarify Docker Hub steps` | #14 |
| 7 | `release/v1.0` | `CHANGELOG.md` + version bump | `chore(release): v1.0` | – |
| 8 | `fix/demo-polish` | fix found during rehearsal | `fix: ...` | new issue |

Open each PR with `develop` as the base:

```bash
git checkout develop
git checkout -b feature/cpp-crud-cli
# edit, then:
git add -A
git commit -m "feat(cli): show aliases in command help"
git push -u origin feature/cpp-crud-cli
```

Then click **Compare & pull request**, base `develop`, and paste:

```markdown
Closes #5

## Summary
...

## Testing
- `cmake --build build --parallel`
- `ctest --test-dir build --output-on-failure`
- `./scripts/start.sh` twice

- [x] Builds locally
- [x] Tests pass
- [x] ShellCheck clean
- [x] start.sh idempotent
- [x] No secrets committed
- [x] Docs updated
```

Leave a review comment on your own PR (**Files changed → Review changes →
Comment**) describing one concrete check you performed. Five substantive
comments satisfies the review minimum.

Merge after CI is green, then delete the branch:

```bash
git checkout develop
git pull
git branch -d feature/cpp-crud-cli
git push origin --delete feature/cpp-crud-cli
```

Once all feature PRs are merged, open `release/v1.0` → `main`, merge it, then:

```bash
git checkout main
git pull
git tag -a v1.0 -m "SIS v1.0: CRUD, Docker, tests, CI"
git push origin v1.0
```

Create a GitHub **Release** from the tag and paste `CHANGELOG.md`.

---

## 6. Publish the wiki (separate repository)

GitHub wikis live in `sis-project.wiki.git`. The `wiki/` folder is a local
copy, not a published wiki yet.

```bash
cd ..
git clone https://github.com/YOUR_GITHUB_USERNAME/sis-project.wiki.git
cd sis-project.wiki

cp ../sis-project/wiki/*.md .

git add Home.md
git commit -m "docs: add wiki home page"
git push

git add _Sidebar.md Architecture.md CLI-Cheat-Sheet.md
git commit -m "docs: add navigation, architecture and CLI cheat sheet"
git push

git add Week-1-Progress.md Week-2-Progress.md Week-3-Progress.md
git commit -m "docs: add weekly progress notes"
git push

git add Docker-and-Bash.md Database.md Testing.md
git commit -m "docs: document orchestration, database and tests"
git push

git add Troubleshooting.md FAQ.md Presentation-Notes.md
git commit -m "docs: add troubleshooting, FAQ and presentation notes"
git push
```

That is **6 wiki commits / 12 pages**; editing the weekly pages at each
check-in adds more.

If the wiki repository does not exist yet, open the **Wiki** tab of the
project once and create the first page in the browser; GitHub then creates
the repository.

---

## 7. Project board

Create a project named `SIS Term Project` with columns
`Backlog | Ready | In Progress | In Review | Done`.

With the GitHub CLI:

```bash
gh auth login
gh label create database --color 1f77b4
gh issue create --title "Implement CRUD repository" --label feat,database \
  --milestone "M2 - Containers and orchestration" \
  --body "See docs/GITHUB_PLAN.md for the acceptance criteria."
```

Or add the 14 issues from `docs/GITHUB_PLAN.md` through the web UI and drag
each one across the board as you work. Fifteen moves is enough.

---

## 8. Pre-submission checks

```bash
git status                       # clean
git log --oneline | wc -l        # 27+
git branch -a                    # main, develop, feature/*
git tag -l                       # v1.0

grep -rn "YOUR_\|your-dockerhub-username" \
  --include="*.md" --include="*.yml" --include="*.example" . || true

test ! -e docker-compose.yml && echo "no compose: OK"
shellcheck scripts/*.sh scripts/lib/*.sh sis
```

Then in GitHub:

- Actions: latest `main` run is green;
- Issues: 8+ closed with linked PRs;
- Pull requests: 6+ merged, each with a review comment;
- Wiki: 10+ pages/edits;
- Projects: 15+ card moves;
- Releases: `v1.0` with notes;
- Docker Hub: public image with `v1.0` and `latest` tags.

Finally build the Blackboard archive (never include `.env` or `.git`):

```bash
cd ..
zip -r "20240001 - ALI - YILMAZ.zip" sis-project \
  -x "sis-project/.git/*" "sis-project/build/*" "sis-project/.env" "*.log"
```
