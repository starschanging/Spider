# Spider

Spider plans running loops from where you are that avoid traffic lights and main roads.

| OS | Install |
|---|---|
| macOS | `xcode-select --install` then `brew install openssl node` |
| Linux | `sudo apt install g++ make libsqlite3-dev libssl-dev nodejs npm` |
| Windows | Install [MSYS2](https://www.msys2.org) and [Node.js](https://nodejs.org). In the **MSYS2 UCRT64** terminal: `pacman -S make mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-openssl mingw-w64-ucrt-x86_64-sqlite3` |

## Run

```bash
cd backend
make
./server
```

In a second terminal:

```bash
cd frontend
npm install
npm run dev
```

Open http://localhost:5173.

On Windows, run the backend in the MSYS2 UCRT64 terminal and the frontend in PowerShell.
