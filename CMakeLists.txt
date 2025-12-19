
cmake_minimum_required(VERSION 3.16)
project(OrganTransplantSystem VERSION 1.0.0 LANGUAGES CXX)

# C++17 standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find SQLite3
find_package(PkgConfig REQUIRED)
pkg_check_modules(SQLITE3 REQUIRED sqlite3)

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include/core)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include/models)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include/services)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include/utils)

# Source files
set(CORE_SOURCES
    src/core/system.cpp
    src/core/configuration.cpp
    src/core/logger.cpp
)

set(MODEL_SOURCES
    src/models/person.cpp
    src/models/donor.cpp
    src/models/recipient.cpp
    src/models/hospital.cpp
    src/models/organ.cpp
    src/models/audit_log.cpp
)

set(SERVICE_SOURCES
    src/services/identity_service.cpp
    src/services/organ_inventory_service.cpp
    src/services/matching_engine.cpp
    src/services/transplant_workflow_service.cpp
    src/services/audit_service.cpp
)

set(UTILS_SOURCES
    src/utils/uuid_generator.cpp
    src/utils/date_utils.cpp
    src/utils/validator.cpp
)

set(MAIN_SOURCES
    src/main.cpp
)

# Create executable
add_executable(OrganTransplantSystem ${MAIN_SOURCES} ${CORE_SOURCES} ${MODEL_SOURCES} ${SERVICE_SOURCES} ${UTILS_SOURCES})

# Link libraries
target_link_libraries(OrganTransplantSystem ${SQLITE3_LIBRARIES})

# Compiler flags for warnings and optimization
target_compile_options(OrganTransplantSystem PRIVATE -Wall -Wextra -O2)

# Set output directory
set_target_properties(OrganTransplantSystem PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

