#!/bin/sh
set -eu

: "${WORDGAME_DB_HOST:=postgres}"
: "${WORDGAME_DB_PORT:=5432}"
: "${WORDGAME_DB_USER:=${POSTGRES_USER:-wordgame}}"
: "${WORDGAME_DB_PASSWORD:=${POSTGRES_PASSWORD:-}}"
: "${WORDGAME_DB_NAME:=${POSTGRES_DB:-wordgame}}"

if [ -z "$WORDGAME_DB_PASSWORD" ]; then
    echo "WORDGAME_DB_PASSWORD or POSTGRES_PASSWORD must be set." >&2
    exit 1
fi

export PGPASSWORD="$WORDGAME_DB_PASSWORD"

echo "Waiting for PostgreSQL at ${WORDGAME_DB_HOST}:${WORDGAME_DB_PORT}..."
for _ in $(seq 1 60); do
    if pg_isready \
        -h "$WORDGAME_DB_HOST" \
        -p "$WORDGAME_DB_PORT" \
        -U "$WORDGAME_DB_USER" \
        -d "$WORDGAME_DB_NAME" >/dev/null 2>&1; then
        break
    fi
    sleep 1
done

if ! pg_isready \
    -h "$WORDGAME_DB_HOST" \
    -p "$WORDGAME_DB_PORT" \
    -U "$WORDGAME_DB_USER" \
    -d "$WORDGAME_DB_NAME" >/dev/null 2>&1; then
    echo "PostgreSQL did not become ready in time." >&2
    exit 1
fi

for file in \
    users.sql \
    resources.sql \
    refresh_tokens.sql \
    books.sql \
    words.sql \
    book_words.sql \
    user_word_books.sql \
    user_book_word_changes.sql \
    competition_events.sql \
    competition_event_words.sql \
    competition_records.sql \
    competition_record_words.sql \
    user_competition_ratings.sql \
    competition_rating_logs.sql \
    seed_official_content.sql
do
    echo "Applying migration: $file"
    psql \
        -v ON_ERROR_STOP=1 \
        -h "$WORDGAME_DB_HOST" \
        -p "$WORDGAME_DB_PORT" \
        -U "$WORDGAME_DB_USER" \
        -d "$WORDGAME_DB_NAME" \
        -f "/app/migrations/$file"
done

echo "Database migrations and official seed data are ready."
