# Personalization Checklist

The project is complete but contains placeholders that must be replaced with
your own data before submission.

> Use your **official school e-mail** for GitHub and Docker Hub. This is
> explicitly required by the assignment.

---

## 1. Placeholders

| Placeholder | Where | Replace with |
|---|---|---|
| `YOUR_GITHUB_USERNAME` | `README.md`, `.github/ISSUE_TEMPLATE/config.yml`, `docs/GITHUB_PLAN.md` | your GitHub username |
| `YOUR_DOCKERHUB_USERNAME` | `README.md` | your Docker Hub username |
| `your-dockerhub-username` | `.env.example` | your Docker Hub username |
| `YOUR NAME` | `LICENSE` | your full name |
| `STUDENTNUMBER`, `NAME`, `SURNAME` | `INSTALL.md`, `docs/GITHUB_PLAN.md` | your student details |
| `itu20240001` (example) | docs | your real school username if different |

Find everything that still needs attention:

```bash
grep -rn "YOUR_\|your-dockerhub-username\|STUDENTNUMBER" \
  --include="*.md" --include="*.yml" --include="*.example" .
```

---

## 2. GitHub

1. Create the account/repository with the school e-mail.
2. Repository name: `sis-project` (or the name required by your instructor).
3. Update the remote:

   ```bash
   git remote set-url origin git@github.com:YOUR_GITHUB_USERNAME/sis-project.git
   ```

4. Replace `YOUR_GITHUB_USERNAME` in `README.md` (badge + clone URL).
5. Protect `main` and `develop` (see `docs/GITHUB_PLAN.md`).
6. Add secrets `DOCKERHUB_USERNAME` and `DOCKERHUB_TOKEN`.
7. Confirm the Actions workflow is green.
8. Create the `v1.0` tag and a GitHub Release.

---

## 3. Docker Hub

1. Create the account with the school e-mail.
2. Set `DOCKERHUB_USER` in `.env`.
3. Build and push:

   ```bash
   ./scripts/start.sh
   ./scripts/push.sh
   ```

4. Confirm the repository is **public**:
   `https://hub.docker.com/r/<username>/sis-project-app`
5. Replace `YOUR_DOCKERHUB_USERNAME` in `README.md` and add the link to the
   Blackboard submission.

Expected image name (assignment convention):

```text
[school-username]/sis-project-app:v1.0
```

If your school username differs from your Docker Hub username, use the
school-based one for the image repository.

---

## 4. Environment file

```bash
cp .env.example .env
```

Change at least:

- `POSTGRES_PASSWORD` — a strong password, not the example;
- `DOCKERHUB_USER` — your username.

Never commit `.env`. It is already in `.gitignore`.

---

## 5. Script permissions and line endings

After cloning on Windows or unzipping:

```bash
chmod +x sis scripts/*.sh scripts/lib/*.sh
```

If you edit on Windows, keep LF endings (`.gitattributes` enforces this in
Git; Notepad may still write CRLF). Fix with:

```bash
sed -i 's/\r$//' sis scripts/*.sh scripts/lib/*.sh .env
```

---

## 6. Documentation identity

Update:

- `LICENSE` — `Copyright (c) 2025 YOUR NAME`;
- `README.md` — author line if you add one;
- `docs/PRESENTATION.md` — your name, student number, date;
- `CHANGELOG.md` — optional author/release notes;
- Wiki `Home.md` — your name and repository link.

---

## 7. Final verification

```bash
# 1. No placeholders left
grep -rn "YOUR_\|your-dockerhub-username" \
  --include="*.md" --include="*.yml" --include="*.example" .

# 2. No Docker Compose
test ! -e docker-compose.yml && echo "no compose: OK"

# 3. ShellCheck
shellcheck scripts/*.sh scripts/lib/*.sh sis

# 4. Build and tests
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure

# 5. Orchestration
./scripts/reset.sh
./scripts/start.sh
./scripts/start.sh     # must succeed again
./sis list

# 6. Publish
./scripts/push.sh
```

---

## 8. Blackboard package

Name the archive exactly as required:

```text
STUDENTNUMBER - NAME - SURNAME.zip
```

Example:

```text
20240001 - ALI - YILMAZ.zip
```

Create it without secrets or build artifacts:

```bash
zip -r "20240001 - ALI - YILMAZ.zip" . \
  -x ".git/*" "build/*" ".env" "*.log" "*.dump"
```

Submit before **18/12/2025** and keep the GitHub + Docker Hub links in the
submission text.

---

## 9. Presentation

- Read `docs/DEMO.md` and rehearse twice.
- Prepare slides from `docs/PRESENTATION.md`.
- Export `docs/SLIDES.md` to PDF (Marp for VS Code → *Export slide deck*).
- Review the Q&A section.
- Test the projector, terminal font size and network access.
- Attend the presentation (22–29/12/2025). Non-attendance results in 0 points.
