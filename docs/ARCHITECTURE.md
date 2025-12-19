# System Architecture

## Overview
The Organ Donation & Transplant Coordination System follows a layered architecture with clear separation of concerns.

## Architecture Layers

### 1. Presentation Layer
- **Main Application** (`main.cpp`)
- **Demo/Simulation** (`simulation/demo.cpp`)
- Handles user interactions and system initialization

### 2. Service Layer
Business logic and coordination between modules:
- **IdentityService**: User and entity registration/management
- **OrganInventoryService**: Organ lifecycle and availability tracking
- **MatchingEngine**: Intelligent organ-recipient matching
- **TransplantWorkflowService**: Transplant process management
- **AuditService**: Immutable logging and integrity verification

### 3. Core Layer
Fundamental system components:
- **System**: Main coordinator and lifecycle management
- **Configuration**: System settings and parameters
- **Logger**: Centralized logging with different levels

### 4. Model Layer
Data representations and business entities:
- **Person**: Base class for individuals
- **Donor**: Organ donor specific data and behavior
- **Recipient**: Organ recipient with urgency and medical data
- **Hospital**: Healthcare facility information
- **Organ**: Individual organ with compatibility data
- **AuditLog**: Immutable audit trail entries

### 5. Storage Layer
Persistence and data management:
- **DatabaseManager**: SQLite database operations
- **FileStorage**: File-based persistence (backup/alternative)

### 6. Security Layer
Security and access control:
- **CryptoUtils**: Hashing, encryption utilities
- **AccessController**: Role-based access control

### 7. Utility Layer
Common utilities and helpers:
- **UUIDGenerator**: Unique identifier generation
- **DateUtils**: Date/time manipulation
- **Validator**: Input validation and sanitization

## Data Flow

```
User Input → Main Application → Services → Models → Storage
                ↓
            Audit Service → Audit Storage
                ↓
            Security Layer → Access Control
```

## Core Design Patterns

### 1. Service Layer Pattern
- Services encapsulate business logic
- Loose coupling between services and storage
- Single responsibility per service

### 2. Repository Pattern
- Storage abstraction through DatabaseManager
- Multiple storage backends supported

### 3. Observer Pattern (for audit)
- Audit events automatically logged
- Decoupled audit from business logic

### 4. Factory Pattern
- UUID generation for unique IDs
- Entity creation and validation

### 5. Strategy Pattern
- Different matching algorithms
- Extensible scoring mechanisms

## Key Design Principles

### SOLID Principles
- **Single Responsibility**: Each class has one clear purpose
- **Open/Closed**: Open for extension, closed for modification
- **Liskov Substitution**: Derived classes can substitute base classes
- **Interface Segregation**: Focused interfaces for specific clients
- **Dependency Inversion**: Depend on abstractions, not concretions

### Security Considerations
- Input validation and sanitization
- Role-based access control
- Audit trail integrity
- Secure data storage

### Performance Considerations
- Efficient matching algorithms (O(n log n))
- Indexed database queries
- Memory management with smart pointers
- Concurrent access handling

## Data Models Relationships

```
Person (abstract)
├── Donor
├── Recipient
└── Doctor (extends Person)

Hospital
├── contains Doctors
└── serves Recipients

Organ
├── has Donor
└── can match Recipients

AuditLog
├── tracks all system actions
└── uses hash chaining for integrity
```

## Matching Algorithm Flow

1. **Pre-filtering**: Blood type, organ type compatibility
2. **Scoring**: Urgency, waiting time, distance, medical factors
3. **Ranking**: Priority queue based on composite score
4. **Selection**: Top-ranked recipient with dual approval
5. **Verification**: Medical and legal compliance check
6. **Allocation**: Confirmed transplant slot reservation

## Error Handling Strategy

- **Exceptions**: For critical system errors
- **Result Objects**: For business operation outcomes
- **Logging**: All errors logged with context
- **Graceful Degradation**: System continues operating despite failures

