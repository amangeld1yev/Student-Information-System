## Summary

<!-- What does this pull request change and why? -->

## Related issue

Closes #

## Type of change

- [ ] feat: new functionality
- [ ] fix: bug fix
- [ ] refactor: internal restructuring
- [ ] test: tests only
- [ ] docs: documentation only
- [ ] ci/build: tooling, Docker, Bash, CI

## How was it tested?

<!-- Commands you ran, for example:
./scripts/start.sh
./sis add ...
ctest --test-dir build --output-on-failure
shellcheck scripts/*.sh
-->

## Self-review checklist

- [ ] Code builds locally without warnings
- [ ] `ctest --test-dir build --output-on-failure` passes
- [ ] `shellcheck scripts/*.sh scripts/lib/*.sh sis` is clean
- [ ] `./scripts/start.sh` works and is safe to run twice
- [ ] No `docker-compose.yml` was added
- [ ] README / MANUAL / INSTALL updated where needed
- [ ] Commit message follows Conventional Commits
- [ ] No secrets, passwords or tokens are committed
