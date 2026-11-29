-- Student Information System - database schema
-- Applied automatically by the PostgreSQL container on first start
-- (mounted into /docker-entrypoint-initdb.d) and re-applied idempotently
-- by scripts/start.sh on every start.

CREATE TABLE IF NOT EXISTS students (
    id          BIGINT       PRIMARY KEY CHECK (id > 0),
    name        VARCHAR(50)  NOT NULL CHECK (btrim(name) <> ''),
    surname     VARCHAR(50)  NOT NULL CHECK (btrim(surname) <> ''),
    department  VARCHAR(10)  NOT NULL CHECK (btrim(department) <> ''),
    email       VARCHAR(254) NOT NULL UNIQUE CHECK (btrim(email) <> ''),
    created_at  TIMESTAMPTZ  NOT NULL DEFAULT NOW(),
    updated_at  TIMESTAMPTZ  NOT NULL DEFAULT NOW()
);

CREATE INDEX IF NOT EXISTS idx_students_department
    ON students (department);

CREATE INDEX IF NOT EXISTS idx_students_name
    ON students (lower(name), lower(surname));

COMMENT ON TABLE students IS
    'Student records managed by the SIS command-line application.';
COMMENT ON COLUMN students.id IS
    'Student number, supplied by the user (positive integer).';
COMMENT ON COLUMN students.department IS
    'Department code, stored in upper case (for example CSE).';
