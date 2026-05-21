# Parking System Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Turn the existing parking management files into a polished, buildable, testable GitHub project.

**Architecture:** Create a small C++17 console application with a reusable parking library, an interactive CLI, and a lightweight assert-based test executable. Preserve the original learning-project spirit while improving reliability and presentation.

**Tech Stack:** C++17, CMake, standard library only, Git.

---

### Task 1: Repository Structure

**Files:**
- Create: `CMakeLists.txt`
- Create: `.gitignore`
- Create: `README.md`
- Create: `include/parking.h`
- Create: `src/parking.cpp`
- Create: `src/main.cpp`
- Create: `tests/test_parking.cpp`

- [ ] Add CMake targets `parking_app` and `parking_tests`.
- [ ] Ignore generated build folders, binaries, and runtime CSV data.
- [ ] Keep old `.txt` source files untouched as original reference files.

### Task 2: Core Model And Business Logic

**Files:**
- Modify: `include/parking.h`
- Modify: `src/parking.cpp`
- Modify: `tests/test_parking.cpp`

- [ ] Implement manager registration and login.
- [ ] Implement parking space allocation, duplicate plate detection, full-lot waiting area, and VIP-priority dispatch.
- [ ] Implement fee calculation with a configurable billing unit and VIP discount.
- [ ] Implement record storage and monthly summary.
- [ ] Implement cleanup for allocated parking memory.

### Task 3: Persistence

**Files:**
- Modify: `include/parking.h`
- Modify: `src/parking.cpp`
- Modify: `src/main.cpp`
- Modify: `tests/test_parking.cpp`

- [ ] Add CSV save/load for VIP cars and billing records.
- [ ] Treat missing CSV files as empty state.
- [ ] Save data when the user exits from the menu.

### Task 4: Console Experience

**Files:**
- Modify: `src/main.cpp`
- Modify: `README.md`

- [ ] Replace corrupted Chinese text with clear UTF-8 Chinese prompts.
- [ ] Add robust input helpers.
- [ ] Add menu options for vehicle query, VIP listing, and report display.
- [ ] Document example workflows in README.

### Task 5: Verification And Publishing

**Files:**
- Modify: `README.md`

- [ ] Run CMake configure, build, and tests.
- [ ] Initialize Git if needed and commit intended project files.
- [ ] Publish to GitHub using available authenticated tooling, or stop with exact commands if authentication tooling is unavailable.
