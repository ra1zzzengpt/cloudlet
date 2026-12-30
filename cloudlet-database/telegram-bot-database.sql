CREATE TABLE users (
    telegram_id BIGINT NOT NULL PRIMARY KEY,
    session_token TEXT NOT NULL -- can be null (not all users must be cloudlet user)
)