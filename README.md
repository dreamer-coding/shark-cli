<p align="center">
    <img src=".github/logo.png" alt="Shark Tool Logo" width="620"/>
</p>

Shark CLI is a modern, all-in-one file and system administration power tool built with the Fossil Logic. It consolidates essential file management, automation, inspection, and system utilities into a single, consistent command-line interface — designed to get the job done in one bite. The tool can also be used with a full Text User Interface powered by Fossil Fi.

## **Key Features**

| **Feature**                  | **Description** |
|-----------------------------|-----------------|
| **Platform Compatibility**  | Works consistently across Windows, macOS, and Linux. |
| **Safety Magic Logic**      | Includes safeguards to help prevent accidental modification or deletion of critical system files. |
| **Age-Privacy Protection**  | Rejects the unusual age-request requirements imposed by Windows and macOS without collecting or verifying user age. |
| **TUI via Fossil Fi**       | Optional modern Text User Interface built with Fossil Fi (curses-like, lightweight, zero external dependencies). |
| **All-in-One Power Tool**   | Unified interface for file operations, search, archiving, syncing, process management, and more. |

## **Command Pallet**

| **Flag_name**  | **Description**                                      |
|--------------|--------------------------------------------------------|
| `--version`  | Display app current version.                           |
| `--help`     | Display app help message.                              |
| `--name`     | Display app name.                                      |
| `--verbose`  | Enable verbose output for all commands.                |
| `--color`    | Enable color for all output. (`"enable",disable,auto`) |
| `--clear`    | Clear terminal or console output.                      |

| **Command**     | **Description**                                      | **Command_Key_Flags**                                                                 | **Subcommands**                          |
|-----------------|------------------------------------------------------|-------------------------------------------------------------------------------|------------------------------------------|
| `help`          | Display help for Shark CLI or a specific command     | `--examples`, `--manual`, `--ask`                                            | —                                        |
| `show`          | Display files and directories                        | `-a`, `-l`, `-h`, `-r`, `--time`, `--match`, `--size`, `--type`, `--depth`  | `this`, `sort`, `format`, `tree`, `help` |
| `copy`          | Copy files or directories                            | `-r`, `-u`, `-p`, `--checksum`, `--progress`, `-i`, `-f`, `--exclude`, `--include` | `help`                             |
| `move`          | Move or rename files and directories                 | `-f`, `-i`, `-b`, `--atomic`, `--progress`, `--exclude`                      | `help`                                   |
| `swap`          | Atomically exchange two files or directories         | `-f`, `-i`, `-b`, `--atomic`, `--temp`, `--no-cross-device`                  | `help`                                   |
| `delete`        | Delete files or directories (safe by default)        | `-r`, `-f`, `-i`, `--trash`, `--wipe`, `--shred`, `--older-than`, `--larger-than`, `--empty` | `help`                    |
| `create`        | Create new files or directories                      | `-p`, `--type`, `--mode`                                                     | `file`, `dir`, `help`                    |
| `merge`         | Merge multiple files or directories                  | `-f`, `-i`, `-b`, `--strategy`, `--progress`, `--exclude`                    | `help`                                   |
| `search`        | Search for files by name or content                  | `-r`, `-n`, `-c`, `-i`, `--type`, `--size`, `--max-depth`                    | `name`, `content`, `help`                |
| `archive`       | Create, extract, or list archives                    | `-c`, `-x`, `-l`, `-f`, `-p`, `--compress`, `--exclude`                      | `create`, `extract`, `list`, `help`      |
| `introspect`    | Deep inspection of a file                            | `--head`, `--tail`, `--count`, `--size`, `--time`, `--type`, `--find`, `--meta` | `head`, `tail`, `meta`, `type`, `help` |
| `dedupe`        | Detect and handle duplicate files                    | `--hash`, `--delete`, `--link`, `--interactive`, `--min-size`                | `scan`, `remove`, `link`, `help`         |
| `undo`          | Revert previous file operations                      | `--last`, `--file`, `--interactive`, `--list`                                | `list`, `last`, `help`                   |

## **Prerequisites**

Ensure you have the following installed before starting:

- **Meson Build System**: This project relies on Meson. For installation instructions, visit the official [Meson website](https://mesonbuild.com/Getting-meson.html).

## **Setting Up Meson Build**

1. **Install Meson**:
    - Follow the installation guide on the [Meson website](https://mesonbuild.com/Getting-meson.html) for your operating system.

### **Setting Up, Compiling, Installing, and Running the Project**

| **Step** | **Command** |
|----------|-------------|
| Clone the repository | `git clone https://github.com/fossillogic/shark-cli.git` |
| Enter the project directory | `cd shark-cli` |
| Configure the build         | `meson setup builddir` |
| Compile the project         | `meson compile -C builddir` |
| Install the project         | `meson install -C builddir` |
| Run the project             | `shark` |

## **Contributing**

Interested in contributing? Please open pull requests or create issues on the [GitHub repository](https://github.com/fossillogic/shark-cli).

## **Feedback and Support**

For issues, questions, or feedback, open an issue on the [GitHub repository](https://github.com/fossillogic/shark-cli/issues). This project is licensed under the [Apache 2.0 License](LICENSE).
