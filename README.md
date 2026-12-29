# Dress Shop Billing System

A console-based mini project written in C that simplifies billing in a small dress shop. MySQL Server 8.0 stores dress details and bill records.

## Features

- Add, view, update and delete dresses
- Create a bill with multiple items
- Automatic discount: 5% from ₹2000, 10% from ₹5000
- View past bills with date and time

## Requirements

- Windows
- GCC (64-bit)
- MySQL Server 8.0
- VS Code (optional)

## Setup

1. Create the database. Log in to MySQL and run the script (adjust the path to where you saved the project):

   ```sql
   source C:/dressshop/database.sql
   ```

2. Compile (PowerShell):

   ```powershell
   gcc dressshop.c -o dressshop.exe -I"C:\Program Files\MySQL\MySQL Server 8.0\include" -L"C:\Program Files\MySQL\MySQL Server 8.0\lib" -lmysql
   ```

3. Copy the required DLLs:

   ```powershell
   copy "C:\Program Files\MySQL\MySQL Server 8.0\lib\libmysql.dll" .
   copy "C:\Program Files\MySQL\MySQL Server 8.0\bin\libssl*.dll" .
   copy "C:\Program Files\MySQL\MySQL Server 8.0\bin\libcrypto*.dll" .
   ```

4. Run:

   ```powershell
   .\dressshop.exe
   ```

   Enter your MySQL root password when asked.

## Menu

| Choice | Action |
|---|---|
| 1 | Add Dress |
| 2 | View Dresses |
| 3 | Update Price |
| 4 | Delete Dress |
| 5 | New Bill |
| 6 | View Bills |
| 0 | Exit |

## Files

- `dressshop.c`: program source
- `database.sql`: database and table setup

## Limitation

Only each bill's totals are saved, not the individual items.
