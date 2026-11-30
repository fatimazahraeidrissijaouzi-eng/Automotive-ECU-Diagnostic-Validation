# Automotive Embedded Software & ECU Diagnostic Validation

## Project Overview

Development and software validation of a virtual automotive
Electronic Control Unit (ECU) implemented in C, with simulated
CAN, CAN FD and LIN communication, UDS diagnostics, fault
injection and automated Python testing.

## Technologies

- Embedded C (C99)
- GCC / MinGW
- Python
- pytest
- python-can
- ctypes
- CAN / CAN FD / LIN
- UDS (ISO 14229 concepts)
- Git / GitHub

## System Architecture

    Python Test Environment
             |
    Virtual CAN / CAN FD Bus
             |
    C/Python Interface (DLL)
             |
    +------------------------+
    |      Virtual ECU       |
    |------------------------|
    | CAN Message Processing |
    | CAN FD Processing      |
    | LIN Processing         |
    | UDS Diagnostics        |
    | DTC Management         |
    | Fault Detection        |
    +------------------------+

## Implemented Features

### ECU Application

- Vehicle speed processing
- Engine temperature monitoring
- Ignition state management
- Overheating detection
- Fault recovery
- Diagnostic Trouble Code management

### Automotive Communication

- CAN message processing
- CAN FD payloads up to 64 bytes
- DLC validation
- LIN protected identifier parity
- LIN classic and enhanced checksums
- Invalid message rejection
- Virtual CAN communication

### UDS Diagnostics

Selected diagnostic services:

| SID | Service |
|-----|---------|
| 0x10 | Diagnostic Session Control |
| 0x14 | Clear Diagnostic Information |
| 0x19 | Read DTC Information |
| 0x22 | Read Data By Identifier |
| 0x3E | Tester Present |

- Default and extended diagnostic sessions
- ECU identification
- Positive and negative responses
- Diagnostic session restrictions
- Active and stored DTC management

## Verification and Validation

- Unit testing
- Integration testing
- Fault injection
- Boundary value testing
- Randomized testing
- Regression testing
- Communication timeout testing
- Repeated fault recovery
- Automated Python testing

## Test Results

| Test Campaign | Passed | Total |
|---------------|--------|-------|
| ECU | 8 | 8 |
| CAN | 10 | 10 |
| CAN FD | 14 | 14 |
| LIN | 14 | 14 |
| UDS | 19 | 19 |
| Fault Injection | 14 | 14 |
| C/Python Interface | 10 | 10 |
| Virtual CAN Bus | 14 | 14 |
| Functional pytest | 33 | 33 |
| Advanced pytest | 33 | 33 |
| **Total** | **169** | **169** |

All recorded test campaigns passed.

The total includes regression tests and overlapping
functional checks across different verification layers.

## Automated Testing Results

- 66/66 pytest tests passed
- Zero failed tests
- Zero errors
- Zero skipped tests
- 100% pass rate for the executed test suite

## Requirements Traceability

40 selected requirements mapped to test evidence.

The traceability matrix follows requirements-based
testing principles associated with the V-Model and ASPICE.

## Repository Structure

    Automotive_ECU_Validation/
    |-- src/
    |-- include/
    |-- tests/
    |-- python/
    |-- reports/
    |-- docs/
    |-- config/
    |-- README.md
    |-- requirements.txt
    |-- .gitignore

## Installation

Requirements:

- Python 3
- GCC / MinGW-w64
- Windows PowerShell

Install Python dependencies:

    python -m pip install -r requirements.txt

Build the ECU shared library in PowerShell:

    New-Item -ItemType Directory -Force build

    gcc -std=c99 -Wall -Wextra -Werror -shared "-Wl,--export-all-symbols" -Iinclude src/ecu.c src/can_bus.c src/can_fd.c src/lin_bus.c src/uds.c -o build/automotive_ecu.dll

Run automated validation:

    python -m pytest -v

Generate HTML and XML reports:

    python -m pytest -v --html=reports/pytest_report.html --self-contained-html --junitxml=reports/pytest_results.xml

Generate CSV reports:

    python python/generate_reports.py

## Validation Reports

- [HTML Test Report](reports/pytest_report.html)
- [XML Test Results](reports/pytest_results.xml)
- [CSV Test Results](reports/pytest_results.csv)
- [Test Summary](reports/pytest_summary.csv)
- [Requirements Traceability](docs/requirements_traceability.csv)

## Project Scope and Limitations

This academic project focuses on software-level automotive
communication and diagnostic validation.

CAN, CAN FD and LIN behavior is simulated. The UDS
implementation covers selected diagnostic services.

Physical ECU deployment, electrical bus validation,
full protocol conformance, HIL testing and ASPICE
certification are outside the project scope.

## Author

Fatima-Zahrae Idrissi Jaouzi

M.Sc. Student in Embedded Systems and Robotics

Automotive Embedded Software | Testing & Validation
