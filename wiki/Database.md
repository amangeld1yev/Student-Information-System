# Database

## Schema

```sql
CREATE TABLE IF NOT EXISTS students (
    id          BIGINT       PRIMARY KEY CHECK (id > 0),
    name        VARCHAR(50)  NOT NULL CHECK (btrim(name) <> ''),
    surname     VARCHAR(50)  NOT NULL CHECK (btrim(surname) <> ''),
    department  VARCHAR(10)  NOT NULL CHECK (btrim(department) <> ''),
    email       VARCHAR(254) NOT NULL UNIQUE CHECK (btrim(email) <> ''),
    created_at  TIMESTAMPTZ  NOT NULL DEFAULT NOW(),
    updated_at  TIMESTAMPTZ  NOT NULL DEFAULT NOW()
);
```

Indexes:

- `idx_students_department` on `department`;
- `idx_students_name` on `lower(name), lower(surname)`.

## Constraints

| Constraint | Purpose |
|---|---|
| `PRIMARY KEY (id)` | no duplicate student numbers |
| `UNIQUE (email)` | one account per e-mail address |
| `CHECK (id > 0)` | rejects zero/negative ids |
| `CHECK (btrim(...) <> '')` | rejects blank strings |
| `VARCHAR(n)` | length limits |

## Parameterised SQL

All values are bound, never concatenated:

```cpp
txn.exec_params(
    "INSERT INTO students (id, name, surname, department, email) "
    "VALUES ($1, $2, $3, $4, $5) RETURNING ...",
    student.id, student.name, student.surname,
    student.department, student.email);
```

Partial update:

```sql
UPDATE students SET
    name        = COALESCE(NULLIF($2, ''), name),
    surname     = COALESCE(NULLIF($3, ''), surname),
    department  = COALESCE(NULLIF($4, ''), department),
    email       = COALESCE(NULLIF($5, ''), email),
    updated_at  = NOW()
WHERE id = $1
RETURNING ...;
```

Empty strings cannot overwrite values because validation forbids empty
fields.

## Transactions

`Database::withTransaction()` wraps every operation:

- success → `COMMIT`;
- any exception → `ABORT`/`ROLLBACK` and rethrow.

The integration test `repository_transaction_rolls_back_on_error` inserts a
duplicate e-mail inside a transaction and checks that the row count is
unchanged.

## Filtering

```sql
WHERE ($1 = '' OR department = $1)
  AND ($2 = '' OR name ILIKE '%' || $2 || '%'
       OR surname ILIKE '%' || $2 || '%'
       OR email ILIKE '%' || $2 || '%')
ORDER BY id
LIMIT $3;
```

## Backup and restore

```bash
docker exec sis-postgres pg_dump -U sis -d sis -Fc > sis-backup.dump

./scripts/reset.sh && ./scripts/start.sh
docker exec -i sis-postgres pg_restore -U sis -d sis --clean --if-exists < sis-backup.dump
```

## Inspection

```bash
docker exec -it sis-postgres psql -U sis -d sis
```

```sql
\dt
\d students
SELECT * FROM students ORDER BY id;
```
