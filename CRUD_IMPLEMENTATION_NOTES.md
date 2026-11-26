# StudentHub CRUD implementation

## API routes

- `GET /api/health` — existing health check (unchanged)
- `GET /api/students` — existing student list (unchanged)
- `POST /api/students` — add a student; JSON body contains `rollNo`, `name`, `branch`, `semester`, `cgpa`
- `PUT /api/students` — update a student identified by `rollNo`; same JSON body
- `DELETE /api/students?rollNo=BTMC26O1045` — delete by roll number

The C backend validates the fields and rewrites the binary `student.dat` file through `temp.dat`, retaining a temporary `student.bak` during replacement. The frontend now wires Add, Edit and Delete actions to these endpoints. Edit keeps the existing roll number unchanged.

## Build on Windows (MinGW GCC)

From the project root:

```bash
gcc main.c -o studenthub.exe -lws2_32
```

Run `studenthub.exe`, then open `frontend/index.html` through VS Code Live Server (typically `http://localhost:5500`). Keep `student.dat` in the same working directory from which the server is launched.

## Notes

- Keep a backup of `student.dat` before testing destructive operations.
- This environment did not have MinGW/Winsock available, so a Windows executable could not be built or the endpoints runtime-tested here. The C source passed a syntax check against Winsock stubs and `frontend/script.js` passed `node --check`.
- Do not commit real student records, `.exe` files, or backups to a public GitHub repository.
