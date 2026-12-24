CREATE TABLE users (
    id BIGINT PRIMARY KEY GENERATED ALWAYS AS IDENTITY,
    login TEXT NOT NULL UNIQUE,
    salt BYTEA NOT NULL,
    password_hash BYTEA NOT NULL,
    capacity BIGINT NOT NULL DEFAULT 1073741824, -- Free space for user account 1 Gb
    used_size BIGINT NOT NULL DEFAULT 0,
    admin BOOLEAN NOT NULL DEFAULT FALSE
                   );

CREATE TABLE files (
    id BIGINT PRIMARY KEY GENERATED ALWAYS AS IDENTITY,
    owner_id BIGINT REFERENCES users(id) NOT NULL,
    size BIGINT NOT NULL, -- Bytes file size
    path TEXT NOT NULL UNIQUE -- Inner path in owner directory
                    ); -- todo mb new statistic fields like download_count

-- SELECT COALESCE(SUM(files.size),0) AS total_bytes FROM files WHERE files.owner_id = $1 FILES SIZE
-- SELECT files.id,files.path FROM files WHERE files.owner_id = $1
