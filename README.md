# StudentHub – Student Database Management System

A web-based student database dashboard built as an extension of a C file-handling project. The frontend is built with HTML, CSS and JavaScript; the backend is a C HTTP server using Winsock; student records are stored in a binary file named `student.dat`.

## Features

- View student records and dashboard statistics
- Search by student name or roll number
- Filter by branch and semester
- Add, edit and delete student records through the dashboard
- Persist records in the local binary `student.dat` file

## Technology stack

- C with Winsock (Windows backend)
- HTML, CSS and JavaScript (frontend)
- Binary file handling (`student.dat`)
- GCC / MinGW and Visual Studio Code

## Run locally on Windows

1. Install GCC/MinGW and make sure `gcc` is available in PowerShell.
2. Open a terminal in this project directory (the directory containing `main.c`).
3. Compile the backend:

   ```powershell
   gcc main.c -o main.exe -lws2_32
   ```

4. Start the backend:

   ```powershell
   .\main.exe
   ```

5. In VS Code, open `frontend/index.html` with the Live Server extension. The current frontend is configured to call `http://localhost:8080/api`.
6. Keep the C server terminal running while using the dashboard.

The server exposes these endpoints:

- `GET /api/health`
- `GET /api/students`
- `POST /api/students`
- `PUT /api/students`
- `DELETE /api/students?rollNo=<roll-number>`

## Important hosting note

This repository is the source code; GitHub Pages can host only the static frontend and cannot run this C/Winsock backend. The current C server binds to the loopback interface and the frontend calls `localhost`, so a GitHub Pages deployment by itself will **not** provide a working shared CRUD application. To make the full application usable by other people, deploy the C backend to a reachable Windows host or port/adapt the backend for a supported hosting environment, configure the frontend API URL and CORS for that deployed origin, and use persistent storage for `student.dat`.

Do not publish real student records or expose an unauthenticated public CRUD API containing personal information. Use synthetic demo records for a public demonstration and add authentication/authorization before allowing public writes.

## Repository hygiene

Generated executables, runtime database files, temporary files and backups are excluded by `.gitignore`. Keep a separate backup of any local `student.dat` file.
