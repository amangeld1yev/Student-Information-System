# CLI cheat sheet

All commands run inside the application container through the `./sis` wrapper.

## Create

```bash
./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
```

## List

```bash
./sis list
./sis list --dept CSE
./sis list --search ali
./sis list --dept CSE --limit 10
./sis list --dept CSE --search ayse
```

## Read

```bash
./sis get --id 1001
```

## Update

```bash
./sis update --id 1001 --email ali.yilmaz@school.edu
./sis update --id 1001 --dept EE
./sis update --id 1001 --name Ali --surname Kaya
```

At least one field besides `--id` is required.

## Delete

```bash
./sis delete --id 1001
```

## Help and version

```bash
./sis help
./sis help add
./sis add --help
./sis version
```

## Exit codes

| Code | Meaning |
|---|---|
| 0 | success |
| 1 | runtime error (duplicate e-mail, repository failure) |
| 2 | usage/validation error |
| 3 | student not found |
| 4 | database connection error |

## Scripts

```bash
./scripts/start.sh
./scripts/start.sh      # idempotency check
./scripts/status.sh
./scripts/stop.sh
./scripts/reset.sh
./scripts/push.sh
```

## Validation rules

- **id:** positive integer, max 12 digits.
- **name/surname:** 1–50 chars, starts with a letter, letters/space/`-`/`'`.
- **department:** 2–10 letters/digits, starts with a letter.
- **e-mail:** `name@example.com`, max 254 chars.

Normalisation: department → upper case, e-mail → lower case, all fields trimmed.
