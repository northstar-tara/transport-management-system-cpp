# Transport Management System (C++)

![C++](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)
![Storage](https://img.shields.io/badge/Persistence-nlohmann%2Fjson-orange)
![Architecture](https://img.shields.io/badge/Design-OOP%20%7C%20RAII%20%7C%20Soft--Delete-brightgreen)

A role-based console **Transport Management System** built in **C++** with persistent **JSON** storage (`nlohmann/json`), polymorphic fleet modeling, live passenger bus signaling, and an integrated incident/complaint helpdesk.

---

## Core Modules & Features

| Dashboard Role | Capabilities |
| :--- | :--- |
| **Passenger** | View active routes and live seat availability, **Signal a Bus** while waiting at a stop, file complaints, and track ticket resolution status. |
| **Driver** | View assigned vehicle and waiting passenger signals, toggle duty status (`ON ROUTE` / `AT TERMINAL`), log stop-by-stop boarding/alighting with automatic shift cash calculation, and report field incidents. |
| **Admin** | Assign drivers and routes to active vehicles, configure routes and flat fares (`flat_fares.txt`), resolve or archive helpdesk tickets, soft-delete/restore entities safely, and generate daily fleet revenue reports. |

---

## Build & Run

### 1. Clone the Repository
```bash
git clone [https://github.com/northstar-tara/transport-management-system-cpp.git](https://github.com/northstar-tara/transport-management-system-cpp.git)
cd transport-management-system-cpp
```

### 2. Compile (GCC / MinGW)
```bash
g++ -std=c++17 TransportManagementSystem.cpp -o tms
```

### 3. Run
* **Windows:** `.\tms.exe`
* **Linux / macOS:** `./tms`

*(Keep `routes.json`, `drivers.json`, `fleet.json`, `tickets.json`, and `flat_fares.txt` in the same working directory as the executable so RAII state persistence loads and saves properly.)*

---

## Project Structure
```text
transport-management-system-cpp/
├── TransportManagementSystem.cpp   # Core OOP models, RAII database & role dashboards
├── json.hpp                        # Single-header nlohmann/json library
├── routes.json                     # Transit route definitions
├── drivers.json                    # Registered driver records
├── fleet.json                      # Bus (40-seat) & Microbus (14-seat) fleet state
├── tickets.json                    # Incident & complaint helpdesk store
├── flat_fares.txt                  # Route flat-fare lookup table
└── TMS.pptx                        # System design & workflow presentation
```