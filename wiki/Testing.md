# Testing

## Test levels

| Level | What is tested | Database | Command |
|---|---|---|---|
| Unit | validation, parser, logger, output, model | no | `ctest -R unit` |
| Integration | CRUD, constraints, filters, rollback | yes | `ctest -R integration` |
| Smoke | image runs and prints version | no | `docker run --rm ... version` |
| Manual | scripts + containers + CLI | yes | `docs/DEMO.md` |

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel "$(nproc)"
```

## Unit tests

```bash
ctest --test-dir build --output-on-failure -R unit
```

Covers:

- id parsing and range checks;
- name/department/e-mail validation and normalisation;
- CLI parser: `--key value`, `--key=value`, flags, duplicates, unknown options,
  `--` terminator;
- logger levels, formatting, file output and minimum level;
- table/detail output;
- `Student::fullName`.

The harness is `tests/test_framework.hpp`; it has no external dependencies.

## Integration tests

Start a disposable database:

```bash
docker run -d --name sis-test-db \
  -e POSTGRES_DB=sis_test \
  -e POSTGRES_USER=sis \
  -e POSTGRES_PASSWORD=sis_test_password \
  -p 55432:5432 postgres:16-alpine

until docker exec sis-test-db pg_isready -U sis -d sis_test; do sleep 2; done

docker exec -i sis-test-db \
  psql -U sis -d sis_test -v ON_ERROR_STOP=1 < sql/schema.sql
```

Run:

```bash
export SIS_TEST_DATABASE_URL="postgresql://sis:sis_test_password@localhost:55432/sis_test"
ctest --test-dir build --output-on-failure -R integration
```

Tests:

1. create + find student;
2. duplicate e-mail rejected (`DuplicateEmailError`);
3. partial update keeps other fields;
4. update of a missing id returns `nullopt`;
5. delete returns true, second delete returns false;
6. list filters by department, search and limit;
7. transaction rollback on constraint violation.

Without `SIS_TEST_DATABASE_URL` the binary prints `[SKIP]` and exits 0.

## CI

`.github/workflows/ci.yml`:

- ShellCheck job;
- build + unit tests;
- integration tests with a PostgreSQL 16 service;
- Docker build + smoke test;
- publish on `v*` tags.

## Manual end-to-end

```bash
./scripts/reset.sh
./scripts/start.sh
./scripts/start.sh
./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
./sis list
./sis update --id 1001 --email ali.yilmaz@school.edu
./sis delete --id 1001
./scripts/status.sh
./scripts/stop.sh
```
