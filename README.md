<p align="center">
  <img src="pics/cloudlet-logo.png" alt="Cloudlet" width="480">
</p>

<p align="center">
  <strong>Self-hosted file storage for teams and communities</strong>
</p>

<p align="center">
  <a href="#status">Status</a> &nbsp; / &nbsp;
  <a href="#guest-sharing">Guest sharing</a> &nbsp; / &nbsp;
  <a href="#architecture">Architecture</a> &nbsp; / &nbsp;
  <a href="#build-on-linux">Build</a>
</p>

**Cloudlet** turns a Linux server into a file store for multiple users. Each member gets a personal file library and a storage quota. You choose where the files live on disk.

The desktop client already handles uploads and downloads. The next step is **sharing a single file with someone who doesn't have an account**.

## Status

| Component | Stage | Current scope |
| :--- | :--- | :--- |
| [Server](cloudlet-server/) | In development | Sign-in, quota checks, file transfers over TLS |
| [Qt desktop](cloudlet-client/qt-client/) | In development | File browsing, storage usage, live transfer progress |
| [Telegram bot](cloudlet-telegram-bot/) | Prototype | A C++ `/start` handler. Rust is under consideration for share tracking. |
| CLI | Planned | Terminal and scripted transfers |

<details>
<summary>Known limitations</summary>

- Registration can create an account without returning a successful response.
- File paths must be unique across all accounts, even when the owners differ.
- Renaming, deleting files, managing folders and resuming transfers are not yet supported.

</details>

## Guest sharing

**Planned.** A member will be able to issue a download token for one file and send it directly to a guest. The guest won't need a Cloudlet account.

For example, a photographer could share `portraits.zip` with a client in either of two ways:

- **Time limit** — allow downloads for the next 24 hours.
- **Download limit** — allow two downloads, then retire the token.

The owner will be able to follow the share in Telegram. After the first download of a two-use token, the bot would report that one download remains.

## Architecture

The [Qt 6 interface](cloudlet-client/qt-client/) delegates networking and transfers to a separate [C++ client core](cloudlet-client/core/). The [C++23 server](cloudlet-server/) uses Linux `epoll` for socket events and OpenSSL for TLS.

### How a file travels

The client and server share a [binary protocol](cloudlet-protocol/). A request ID ties each response to the operation that started it. File frames carry JSON metadata followed by raw bytes.

```text
Frame          length         │ type          │ request ID │ payload
File payload   header length  │ JSON metadata │ file bytes
```

On upload, the [server](cloudlet-server/connection/connection.cpp) checks the owner's quota and streams the file to disk in 8 KiB chunks. It then records the file and updates the owner's storage usage in a single [PostgreSQL transaction](cloudlet-server/database/database.cpp). The client uses the `FILE_INFO` reply to refresh the file list and quota display.

## Build on Linux

> [!WARNING]
> **Local testing only.** Passwords are stored in plain text and file paths are not fully validated. Use disposable credentials and test files. Keep the server off the public internet.

Use a C++23 compiler, CMake 3.31.6+, Ninja, Git and `pkg-config`. Install the development packages for Qt 6 Widgets, OpenSSL, libpqxx, nlohmann/json and GoogleTest. CMake fetches TermStyle and, if needed, TgBot. Building TgBot from source also requires Boost and libcurl.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --target cloudlet-server cloudlet-qt-client
```

<details>
<summary>Run locally</summary>

1. Initialize PostgreSQL with the [database schema](cloudlet-database/database.sql). Prepare a server certificate, its private key and the CA certificate for the client.
2. Start `build/cloudlet-server/cloudlet-server`. Enter the connection settings, certificate paths and storage directory. Keep the generated `config.json` private: it contains the database password.
3. Start `build/cloudlet-client/qt-client/cloudlet-qt-client`. Enter the server IP and port, then select the CA certificate.

</details>

<details>
<summary>Run unit tests</summary>

```sh
cmake --build build --target protocol-tests client-core-tests
ctest --test-dir build/cloudlet-protocol --output-on-failure
ctest --test-dir build/cloudlet-client/core --output-on-failure
```

</details>

---

Licensed under the [GNU General Public License v2.0](LICENSE).
