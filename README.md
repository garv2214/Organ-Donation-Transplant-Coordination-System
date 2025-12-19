# Organ Donation & Transplant Coordination System

## Overview
A comprehensive C++ application for managing organ donation and transplant coordination. This system handles donor/recipient registration, organ inventory management, intelligent matching algorithms, transplant workflows, and maintains an immutable audit trail.

## Features
- **Identity & Registration**: Manage donors, recipients, hospitals, and doctors with unique IDs
- **Organ Inventory**: Track organ lifecycle and availability
- **Matching Engine**: Blood group compatibility, urgency scoring, waiting time prioritization
- **Transplant Workflow**: Reservation, approval, and confirmation processes
- **Audit System**: Hash-based tamper detection and immutable logs
- **Emergency Override**: Dual approval system with full audit trail

## Project Structure
```
├── CMakeLists.txt          # Build configuration
├── README.md               # Project documentation
├── include/                # Header files
│   ├── core/              # Core system headers
│   ├── models/            # Data model headers
│   ├── services/          # Business logic headers
│   ├── storage/           # Persistence headers
│   ├── security/          # Security module headers
│   └── utils/             # Utility headers
├── src/                    # Source files
│   ├── core/              # Core implementations
│   ├── models/            # Model implementations
│   ├── services/          # Service implementations
│   ├── storage/           # Storage implementations
│   ├── security/          # Security implementations
│   ├── utils/             # Utility implementations
│   └── main.cpp           # Application entry point
├── tests/                  # Unit tests
├── data/                   # Data storage (SQLite/files)
├── docs/                   # Documentation
└── simulation/             # Demo scenarios
```

## Building the Project

### Prerequisites
- C++17 compatible compiler (GCC 8+, Clang 7+, MSVC 2019+)
- CMake 3.16+
- SQLite3 development libraries

### Build Instructions
```bash
mkdir build && cd build
cmake ..
make -j$(nproc)
```

### Running
```bash
./OrganTransplantSystem
```

## System Architecture
See `docs/ARCHITECTURE.md` for detailed system design.

## License
MIT License - Academic Project

## Author
B.Tech Final Year Project

