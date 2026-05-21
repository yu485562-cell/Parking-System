# Parking System Showcase Design

## Goal

Build the current parking management program into a GitHub-ready console project that can be compiled, tested, demonstrated, and understood by another student or reviewer.

## Scope

- Keep the project as a C/C++ console application.
- Fix source file naming, Chinese text, build setup, input validation, and memory cleanup.
- Add practical features: persistent records, VIP balance handling, duplicate plate checks, parking/waiting queries, monthly financial summary, and clearer menus.
- Add a small automated test executable for core business behavior.
- Add README and repository hygiene files.

## Architecture

The program will be split into a small library and two executables:

- `include/parking.h`: public data structures and function declarations.
- `src/parking.cpp`: parking business logic, persistence, billing, VIP, reports, and cleanup.
- `src/main.cpp`: interactive console menu only.
- `tests/test_parking.cpp`: lightweight tests using `assert`.

The business functions return status values where useful, so the CLI can display friendly messages while tests can verify behavior without relying on manual input.

## Data Flow

At startup, the app initializes parking spaces and loads optional CSV files from `data/`. During use, vehicles enter spaces or the waiting area. On exit, the system calculates a fee, deducts VIP balance if possible, records the transaction, and dispatches a waiting vehicle with VIP priority. Before exit, the app saves VIP and billing records.

## Error Handling

The implementation will reject duplicate vehicle entry, invalid parking dimensions, invalid recharge amounts, invalid months, and unsafe string copies. Missing data files are treated as first-run state rather than errors.

## Testing

Core tests cover manager login, parking allocation, full-lot waiting, duplicate plate rejection, VIP recharge and discount, exit billing, record creation, and waiting-area dispatch.
