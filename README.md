<p align="center">
  <img src="pics/cloudlet-logo.png" alt="Cloudlet" width="460">
</p>

<h3 align="center">Your cloud. Your metal. Your rules.</h3>

<p align="center">
  Self-hosted file storage with a native Qt desktop app and a C++23 server for Linux.
</p>

<p align="center">
  <img src="https://img.shields.io/badge/version-v0.1.0-2387ee?logo=github&logoColor=white" alt="Version 0.1.0">
  <img src="https://img.shields.io/badge/C%2B%2B-23-00599C?logo=cplusplus&logoColor=white" alt="C++23">
  <img src="https://img.shields.io/badge/Qt-6-208755?logo=qt&logoColor=white" alt="Qt 6">
  <img src="https://img.shields.io/badge/TLS-Argon2id-34445e?logo=openssl&logoColor=white" alt="TLS and Argon2id">
  <a href="docker-compose.yaml"><img src="https://img.shields.io/badge/Docker-GHCR-1675cf?logo=docker&logoColor=white" alt="Docker Compose"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-GPL--2.0-34445e" alt="GPL-2.0"></a>
</p>

<p align="center">
  <a href="https://ra1zzzengpt.github.io/cloudlet/"><strong>Website</strong></a> &nbsp;&middot;&nbsp;
  <a href="#visual-preview">Screenshots</a> &nbsp;&middot;&nbsp;
  <a href="#deploy-the-server">Deploy Server</a> &nbsp;&middot;&nbsp;
  <a href="#launch-the-desktop-app">Desktop App</a> &nbsp;&middot;&nbsp;
  <a href="#under-the-hood">Architecture</a> &nbsp;&middot;&nbsp;
  <a href="#roadmap">Roadmap</a>
</p>

<p align="center">
  <img src="pics/cloudlet-server-gif.gif" alt="Cloudlet — always-on self-hosted server" width="760">
</p>

<p align="center">
  <em>Through every night and every season — your storage stays online, private, and completely under your control.</em>
</p>

---

## Why Cloudlet

Most cloud storage asks you to trade ownership for convenience: monthly subscriptions, opaque storage limits, bloated web apps, and files sitting on someone else's servers.

**Cloudlet** turns any Linux VPS, home server, or bare-metal box into a fast, multi-user personal cloud with a native desktop experience — with **zero Electron**, **zero third-party cloud lock-in**, and **direct disk ownership**.

- **Own every byte.** Files live directly in your chosen directory on disk, cleanly isolated per account and tracked transactionally in PostgreSQL.
- **Native speed, zero bloat.** A Linux `epoll` C++23 server speaking a custom binary protocol with 50 KiB streaming buffers to a lightweight native Qt 6 desktop client.
- **Modern cryptography out of the box.** Encrypted TLS 1.2+ transport with CA verification and per-user salted **Argon2id** password hashing via OpenSSL 3.2+.
- **Built for real quotas & live transfers.** Every member gets a personal library, visible storage quota bar, and live progress tracking for concurrent uploads and downloads.
- **Clean failure recovery.** Interrupted transfers are cleaned up automatically instead of leaving corrupted partial files on disk.

---

## Visual Preview

<p align="center">
  <img src="pics/readme/qt-workspace.png" width="100%" alt="Cloudlet desktop library with 448 MB used, Portraits.zip downloading and Demo.mov uploading">
  <br>
  <sub>Qt 6 desktop client · Personal library, storage quota and simultaneous transfers · Demo account</sub>
</p>

<p align="center">
  <img src="pics/readme/qt-connect.png" width="420" alt="Server settings with IP address 127.0.0.1, port 8080 and the CA certificate path">
  <img src="pics/readme/qt-sign-in.png" width="420" alt="Login form with the Register option and Remember me checkbox">
</p>

**Connect once.** Enter your server address and port, then select your CA certificate. The Qt client saves these settings locally.

**Sign in or register.** Select a file to upload or click a file in your library to see its size and download it.

<details>
<summary><strong>View the download dialog</strong></summary>

<p align="center">
  <img src="pics/readme/qt-download.png" width="336" alt="Download dialog for Portraits.zip, a 126 MB archive">
</p>

</details>

---

## Deploy the Server

Choose **Docker Compose** to go live in minutes using the published GHCR image, or build directly on Linux for bare-metal deployments.

### Option 1: Docker Compose (Recommended)

The repository ships with a production-structured [docker-compose.yaml](docker-compose.yaml) that pairs `ghcr.io/ra1zzzengpt/cloudlet-server:latest` with **PostgreSQL 17**, automatic healthchecks, and network isolation (PostgreSQL lives on an `internal: true` network unreachable from outside).

#### 1. Prepare your deployment folder

```sh
mkdir -p cloudlet-deploy/storage cloudlet-deploy/cloudlet-certificates
cd cloudlet-deploy

# Copy Compose config and SQL schema from the repository
cp /path/to/cloudlet/docker-compose.yaml .
cp /path/to/cloudlet/cloudlet-database/server-database.sql ./server-database.sql
```

Create a `.env` file with a strong PostgreSQL password:

```sh
echo "CLOUDLET_DB_PASSWORD=replace-with-a-strong-password" > .env
```

#### 2. Generate TLS certificates

Cloudlet enforces TLS with CA and host/IP verification. Generate a private Certificate Authority (`ca.cert.pem`) and sign a server certificate containing your server's IP address or domain in `subjectAltName`:

```sh
cd cloudlet-certificates

# 1) Create your CA key and certificate (distribute ca.cert.pem to clients)
openssl genrsa -out ca.key.pem 4096
openssl req -x509 -new -nodes -key ca.key.pem -sha256 -days 3650 \
  -subj "/CN=Cloudlet Private CA" -out ca.cert.pem

# 2) Create the server key and signing request
openssl genrsa -out server.key.pem 2048
openssl req -new -key server.key.pem -subj "/CN=cloudlet-server" -out server.csr.pem

# 3) Define SANs matching the IP / hostname clients will connect to
cat > server.ext <<'EOF'
basicConstraints=CA:FALSE
keyUsage=digitalSignature,keyEncipherment
extendedKeyUsage=serverAuth
subjectKeyIdentifier=hash
authorityKeyIdentifier=keyid,issuer
subjectAltName=@alt_names

[alt_names]
DNS.1=localhost
IP.1=127.0.0.1
# IP.2=YOUR_SERVER_PUBLIC_OR_LAN_IP
EOF

# 4) Sign the server certificate
openssl x509 -req -in server.csr.pem -CA ca.cert.pem -CAkey ca.key.pem \
  -CAcreateserial -out server.cert.pem -days 825 -sha256 -extfile server.ext

cd ..
```

#### 3. Create `config.json`

Create `config.json` next to `docker-compose.yaml` matching your `.env` password and container paths:

```json
{
  "ip_address": "0.0.0.0",
  "port": 8080,
  "backlog": 256,
  "path_to_cert_key": "/certs/server.cert.pem",
  "path_to_private_key": "/certs/server.key.pem",
  "database_username": "cloudlet",
  "database_name": "cloudlet-db",
  "database_password": "replace-with-a-strong-password",
  "database_host": "database",
  "database_port": "5432",
  "max_reconnection_attempts": 5,
  "max_events": 256,
  "default_storage_path": "/storage",
  "output_length": 64,
  "memory_kib": 65536,
  "iterations": 3
}
```

#### 4. Launch your cloud

```sh
docker compose up -d
docker compose logs -f server
```

PostgreSQL initializes automatically from `server-database.sql` on first boot, passes its healthcheck, and `cloudlet-server` comes online on port `8080`. The startup banner shows the listening address, database connection details with a masked password, and TLS certificate paths.

---

### Option 2: Build & Run Bare-Metal on Linux

#### Prerequisites
- C++23 compiler (GCC 14+ / Clang 18+), CMake `3.31.6+`, Ninja, Git, `pkg-config`
- **OpenSSL 3.2+** (required for native `ARGON2ID` EVP KDF), `libpqxx`, `nlohmann/json`, PostgreSQL 17

#### Build the server

```sh
git clone https://github.com/ra1zzzengpt/cloudlet.git
cd cloudlet

cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --target cloudlet-server
```

#### Initialize database, config, and run

```sh
# 1. Load the schema into your PostgreSQL database
psql -U cloudlet -d cloudlet-db -f cloudlet-database/server-database.sql

# 2. Generate default config.json and review the built-in configuration guide
./build/cloudlet-server/cloudlet-server init

# 3. Edit config.json with your DB credentials, TLS certificate paths, and storage directory

# 4. Start the server (type 'q' + Enter in a TTY for graceful shutdown)
./build/cloudlet-server/cloudlet-server run
```

#### Server CLI Reference

| Command | Description |
| :--- | :--- |
| `./cloudlet-server init` | Generates a default `config.json` and prints a field-by-field configuration guide |
| `./cloudlet-server run` | Starts the Cloudlet server (also the default when called with no arguments) |
| `./cloudlet-server help` | Prints CLI usage information |

<details>
<summary>Full <code>config.json</code> reference</summary>

| Key | Description |
| :--- | :--- |
| `ip_address` | Bind address (`0.0.0.0` in Docker or for LAN/VPS, `127.0.0.1` for local-only) |
| `port` | Listening TCP port (`8080` in Docker Compose, `8787` in `init` defaults) |
| `backlog` | Socket listen backlog (default `256`) |
| `max_events` | Epoll event batch parameter (`<= backlog`) |
| `path_to_cert_key` | Path to the server TLS certificate (`.pem`) |
| `path_to_private_key` | Path to the server TLS private key (`.pem`) |
| `database_host` / `database_port` | PostgreSQL host (`database` in Docker Compose) and port (`5432`) |
| `database_name` / `database_username` / `database_password` | PostgreSQL database credentials (keep `config.json` private) |
| `max_reconnection_attempts` | Automatic PostgreSQL reconnect retries on broken connections |
| `default_storage_path` | Root directory where user files are stored under `<root>/<account_id>/<path>` |
| `output_length` | Argon2id derived hash length in bytes (e.g. `32` or `64`) |
| `memory_kib` | Argon2id memory cost in KiB (e.g. `65536` = 64 MiB) |
| `iterations` | Argon2id time cost / iteration count (e.g. `1`–`3`) |

</details>

---

## Launch the Desktop App

The desktop client is a native **Qt 6 Widgets** application backed by the standalone `cloudlet-client-core` C++ library.

### 1. Build on Linux

Install **Qt 6** (`Core` and `Widgets`), **OpenSSL**, and **nlohmann/json**, then build:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --target cloudlet-qt-client
```

### 2. Run & Connect

Copy your server's `ca.cert.pem` to the client machine and launch the app:

```sh
./build/cloudlet-client/qt-client/cloudlet-qt-client
```

**First-time setup:**
1. **Server Settings** — Enter your server IP in **IP Address** and the port in **Host** (`8080` for Docker Compose). Click **FILE** to select `ca.cert.pem`, then press **Confirm**.
2. **Create your account** — Switch to **Register** (or stay on **Login**), enter your credentials, and check **Remember me** if you want automatic sign-in on future launches.
3. **Upload & download** — Click **Select file** → **Upload file** to stream a file to your server with live progress, or click any file in your library to open its dialog and click **Download**.

> [!NOTE]
> The client stores its connection settings in `assets/config/config.json` and runtime logs in `assets/logs/logs.log` relative to its working directory.

---

## Under the Hood

### Ecosystem & Component Status

| Component | Status | What It Does |
| :--- | :--- | :--- |
| [cloudlet-server](cloudlet-server/) | **Active (`v0.1.0`)** | Linux `epoll` + OpenSSL 3.2+ TLS server, Argon2id auth, PostgreSQL quotas, 50 KiB streaming |
| [cloudlet-client/core](cloudlet-client/core/) | **Active (`v0.1.0`)** | Decoupled `IONetworkModule` (`poll` + `eventfd`), `AuthModule`, request tracing, RAII cleanup |
| [cloudlet-client/qt-client](cloudlet-client/qt-client/) | **Active (`v0.1.0`)** | Native Qt 6 dark-mode desktop client with live transfer tracking and custom icons |
| [cloudlet-protocol](cloudlet-protocol/) | **Active (`v0.1.0`)** | Shared framed binary protocol with request/response ID correlation |
| [cloudlet-telegram-bot](cloudlet-telegram-bot/) | **Prototype** | C++ `/start` scaffold for upcoming guest-share tracking and notifications |
| CLI Client | **Planned** | Scriptable terminal uploads, downloads, and automation |

> [!IMPORTANT]
> **v0.1.0 Deployment Scope:** Passwords are now protected with salted **Argon2id** and all traffic runs over verified **TLS 1.2+**. However, Cloudlet is still pre-`1.0`: client-supplied file paths are not yet fully sanitized against traversal, TLS handshakes are blocking before entering non-blocking mode, and "Remember me" stores credentials locally until session tokens arrive. For `v0.1.0`, deploy Cloudlet on a **private LAN, WireGuard/Tailscale VPN, or trusted network**.

---

## Roadmap

### Next Major Feature: Guest Sharing + Telegram Notifications

Share a single file with someone who **doesn't have a Cloudlet account** — without opening up your server or emailing zip files through third-party services.

Imagine a photographer delivering `portraits.zip` to a client with a one-off download token:
- **Time-limited token** — automatically expires after 24 hours.
- **Download-limited token** — allows 2 downloads, then self-destructs.
- **Live Telegram tracking** — the moment the client downloads the archive, the Cloudlet Telegram bot notifies you that 1 download remains.

### Also on the Horizon
- Full file operations: delete, rename, folders, and per-user file namespaces
- Resumable chunked transfers & integrity checksums
- Session tokens, path sanitization, and non-blocking TLS handshakes
- Client `PING`/`PONG` keep-alive & idle timeout enforcement
- Scriptable CLI client and next-generation desktop polish

---

<details>
<summary>Running unit tests</summary>

```sh
cmake --build build --target protocol-tests client-core-tests
ctest --test-dir build/cloudlet-protocol --output-on-failure
ctest --test-dir build/cloudlet-client/core --output-on-failure
```

</details>

---

<p align="center">
  <a href="#why-cloudlet">Why Cloudlet</a> &nbsp;&middot;&nbsp;
  <a href="https://ra1zzzengpt.github.io/cloudlet/">Project website</a> &nbsp;&middot;&nbsp;
  <a href="LICENSE">GNU GPL v2.0</a>
</p>
