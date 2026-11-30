# 🚀 C++ Projects Hub

Welcome to my **C++ Projects** repository! 👋 

This repository is a hands-on collection of C++ applications and tools I've built, ranging from interactive desktop GUI software using **Qt 6** to fast, algorithmic console utilities. Whether you are exploring modern C++ practices, Qt desktop GUI architecture, or practical software engineering patterns, you'll find real-world code and runnable projects here.

---

## 📌 Projects at a Glance

| Project | Type | Key Tech | Description |
| :--- | :--- | :--- | :--- |
| [**Employee Management System (EMS)**](#-1-employee-management-system-ems) | Desktop GUI Application | C++, Qt 6 (Widgets), CMake, CSV | A clean desktop system to add, search, edit, delete, and view workforce records with persistent CSV storage. |
| [**Scientific Calculator**](#-2-scientific-calculator) | Terminal / CLI Utility | Modern C++, `<cmath>`, Standard Library | An interactive CLI calculator capable of arithmetic, trigonometric, logarithmic, and exponential operations with input safety checks. |

---

## 🏢 1. Employee Management System (EMS)

The **Employee Management System (EMS)** is a desktop GUI application designed to handle organizational workforce administration without requiring heavy database installations. It leverages lightweight, reliable CSV-based persistence and a modular dialog architecture built with **Qt 6**.

### ✨ Highlights & Features
* **📋 View & Refresh Records**: Instantly loads and displays all employees in an interactive, structured table.
* **➕ Add Employee**: A dedicated dialog modal to capture detailed staff profiles:
  * Employee ID, Full Name, Department / Role, Salary, Age, Address, Phone Number, and Work Experience.
* **🔍 Multi-Field Search**: Quick-lookup engine supporting queries by:
  * Employee ID
  * Name
  * Department
  * Phone Number
  * *Results dynamically populate an isolated search results grid.*
* **✏️ Edit Employee**: Update existing personnel details without disrupting data integrity.
* **🗑️ Safe Deletion**: Select an entry from the main view and remove it with an explicit safety confirmation dialog to prevent accidental data loss.
* **💾 Zero-Configuration Persistence**: All records are read from and written to `employee.csv` located in the application run path.

### 🛠️ Architecture & Tech Stack
* **Language**: C++17 / C++20
* **Framework**: Qt 6 (Qt Core, Qt Widgets, Qt GUI)
* **Build System**: CMake (minimum 3.19)
* **UI Design**: Qt Designer XML forms (`.ui`) coupled with idiomatic C++ signal/slot handling.

### 🚀 How to Build & Run EMS

#### Option A: Using Qt Creator (Recommended)
1. Launch **Qt Creator**.
2. Click **Open File or Project...** and select `EMS/CMakeLists.txt`.
3. Choose your preferred Qt 6 kit (e.g., Qt 6.5+ MinGW 64-bit or MSVC).
4. Hit **Run** (`Ctrl + R`) to compile and launch.

#### Option B: Using the Command Line (CMake + MinGW / Ninja)
```bash
# Navigate to the EMS folder
cd EMS

# Configure build directory
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release

# Build the executable
cmake --build build --config Release

# Run the application
./build/EMS.exe
```

> **Note**: Ensure `employee.csv` is located in the working directory / application binary path when running.

---

## 🧮 2. Scientific Calculator

A fast, interactive command-line scientific calculator built in clean, readable C++. Designed with robust user feedback and mathematical edge-case validation.

### ✨ What It Does
* **Basic Arithmetic**: Addition (`+`), Subtraction (`-`), Multiplication (`*`), Division (`/`)
* **Advanced Math**:
  * Exponential power ($x^y$)
  * Square roots ($\sqrt{x}$)
  * Trigonometry ($\sin, \cos, \tan$) working with radian inputs
  * Natural Logarithm ($\ln$) and Base-10 Logarithm ($\log_{10}$)
* **Error Prevention**:
  * Prevents division by zero with friendly alerts.
  * Guards against negative inputs for square roots.
  * Ensures positive arguments for logarithmic evaluations.
* **Interactive Session**: Loops seamlessly so you can chain calculations, with a quick exit command (`q` or `Q`).

### 🚀 How to Compile & Run Calculator

Using `g++` / MinGW:
```bash
# Compile
g++ -O2 calculator.cpp -o calculator.exe

# Run
./calculator.exe
```

Using `clang++`:
```bash
clang++ -std=c++17 calculator.cpp -o calculator.exe
./calculator.exe
```

---

## 📂 Repository Structure

```text
C++Projects/
├── .gitignore             # Ignores build artifacts, Qt caches, and IDE state
├── README.md              # Documentation and walkthrough guide
├── calculator.cpp         # Source code for the Scientific Calculator
└── EMS/                   # Employee Management System (Qt6 Desktop App)
    ├── CMakeLists.txt     # Modern CMake configuration
    ├── employee.csv       # Persistent storage file for employee records
    ├── main.cpp           # Application entry point
    ├── mainwindow.h/.cpp  # Main dashboard window (table display & navigation)
    ├── mainwindow.ui      # Qt Designer form for the main window
    ├── add.h/.cpp         # Add Employee dialog controller & logic
    ├── add.ui             # Qt Designer form for adding employees
    ├── edit.h/.cpp        # Edit Employee dialog controller & logic
    ├── edit.ui            # Qt Designer form for editing employees
    ├── search.h/.cpp      # Search dialog controller & querying logic
    └── search.ui          # Qt Designer form for search interface
```

---

## 💻 Prerequisites & Setup

To get the most out of these projects on your local machine, here is what is recommended:

* **C++ Compiler**: GCC (MinGW-w64 on Windows), Clang, or MSVC with C++17 support or newer.
* **CMake**: Version 3.19 or higher.
* **Qt 6**: Qt 6.5+ (specifically `Qt6::Core` and `Qt6::Widgets`).
* **IDE (Optional)**: [Qt Creator](https://www.qt.io/product/development-tools) or [VS Code](https://code.visualstudio.com/) with C/C++ and CMake Tools extensions.

---

## 💡 Roadmap & Future Ideas

Here are a few enhancements planned for these projects:
- [ ] Add CSV export/import options and sortable column headers to EMS.
- [ ] Implement dark mode styling via Qt Style Sheets (QSS).
- [ ] Extend the Scientific Calculator to support full expression parsing (e.g., Shunting-yard algorithm).
- [ ] Add automated unit tests for math modules and data parsers.

---

## 🤝 Contributing & Feedback

Got ideas, optimizations, or questions? Contributions and feedback are always welcome!
1. Fork this repository.
2. Create your feature branch (`git checkout -b feature/amazing-feature`).
3. Commit your changes (`git commit -m "Add some amazing feature"`).
4. Push to the branch (`git push origin feature/amazing-feature`).
5. Open a Pull Request!

---

## 👤 Author

Crafted with dedication by **[Tharshan Karthick](https://github.com/tharshankarthick)**.

If you find these projects helpful or interesting, consider leaving a ⭐ on the repository!
