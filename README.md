# **Fossil Project**

This modern Meson-based project template provides a foundation for building command-line tools using a mix of programming languages. It includes setup, compilation, installation, and running instructions. CLI tools can also be retrofitted with a TUI using Fossil FI and its curses-like, user-friendly interface.

## **Key Features**

| **Feature** | **Description** |
|-------------|-----------------|
| **Platform Compatibility** | Works consistently across Windows, macOS, and Linux. |
| **Safety Magic Logic**     | Includes safeguards to help prevent accidental modification or deletion of critical system files. |
| **Age-Privacy Protection** | Rejects the unusual age-request requirements imposed by Windows and macOS without collecting or verifying user age. |
| **Other Feature**          | N/A. |

## **Command Pallet**

| **Flag_name**  | **Description**                                      |
|--------------|--------------------------------------------------------|
| `--version`  | Display app current version.                           |
| `--help`     | Display app help message.                              |
| `--name`     | Display app name.                                      |
| `--verbose`  | Enable verbose output for all commands.                |
| `--color`    | Enable color for all output. (`"enable",disable,auto`) |
| `--clear`    | Clear terminal or console output.                      |

| **Command**  | **Description**              | **Flag**                |
|--------------|------------------------------|-------------------------|
| `...`        | N/A                          | N/A                     |

## **Prerequisites**

Ensure you have the following installed before starting:

- **Meson Build System**: This project relies on Meson. For installation instructions, visit the official [Meson website](https://mesonbuild.com/Getting-meson.html).

## **Setting Up Meson Build**

1. **Install Meson**:
    - Follow the installation guide on the [Meson website](https://mesonbuild.com/Getting-meson.html) for your operating system.

### **Setting Up, Compiling, Installing, and Running the Project**

| **Step** | **Command** |
|----------|-------------|
| Clone the repository | `git clone https://github.com/fossillogic/app-c.git` |
| Enter the project directory | `cd app-c` |
| Configure the build         | `meson setup builddir` |
| Compile the project         | `meson compile -C builddir` |
| Install the project         | `meson install -C builddir` |
| Run the project             | `<exe name>` |

## **Contributing**

Interested in contributing? Please open pull requests or create issues on the [GitHub repository](https://github.com/fossillogic/app-c).

## **Feedback and Support**

For issues, questions, or feedback, open an issue on the [GitHub repository](https://github.com/fossillogic/app-c/issues). This project is licensed under the [Apache 2.0 License](LICENSE).
