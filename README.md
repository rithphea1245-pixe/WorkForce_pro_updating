# Worker Management System - Professional C++ OOP Project

This project is a C++ Worker Management System using:

- C++17
- OOP classes and service layers
- CMake build system
- xlnt for real Excel `.xlsx` storage
- tabulate for terminal tables
- ANSI colors, emojis, centered output, and ASCII shadow/3D dashboard titles

## Features

### Main Menu
1. Login
2. Register
3. Continue as Guest
4. About System
5. Exit

### Admin Dashboard
1. Add Worker
2. View Workers
3. Search Worker
4. Sort worker
5. Update Worker
6. Delete Worker
7. Manage Attendance
8. Manage Salary
9. View Reports
0. Logout

### Manager Dashboard
1. View Workers
2. Search Worker
3. Sort Worker
4. Mark Attendance
5. Assign Task
6. View Tasks
7. View Reports
8. Logout

### Worker Dashboard
1. View My Profile
2. View My Attendance
3. View My Salary
4. View My Tasks
5. Update Task Status
6. Logout

## Excel Files

The project stores data in real XLSX files inside the `data/` folder:

- `workers.xlsx`
- `users.xlsx`
- `attendance.xlsx`
- `tasks.xlsx`

No CSV is used.

## Default Login Accounts

| Role | Username | Password |
|---|---|---|
| Admin | admin | admin123 |
| Manager | manager | manager123 |
| Worker | worker | worker123 |

The default worker account is connected to Worker ID `W001`.

## Build on Windows with Visual Studio Generator

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
.\build\bin\worker_management.exe
```

## If You Get Old Cache or Build Error

Delete the old build folder first:

```powershell
Remove-Item -Recurse -Force build
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
.\build\bin\worker_management.exe
```

## Notes

- The first CMake configure may take time because it downloads `xlnt` and `tabulate`.
- Use a modern Windows terminal for best emoji/color support.
- The program sets Windows console UTF-8 and ANSI color support automatically.
