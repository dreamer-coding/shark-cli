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

| **Command**     | **Description**                              | **Flags / Subcommands** |
|-----------------|----------------------------------------------|-------------------------|
| `show`          | Display files and directories                | `-a, --all`<br>`-l, --long`<br>`-h, --human`<br>`-r, --recursive`<br>`-d, --depth <n>`<br>`--as <list\|tree\|graph>`<br>`--time`<br>`--sort <asc\|desc>`<br>`--match <pattern>`<br>`--size <filter>`<br>`--type <file\|dir\|link>` |
| `copy`          | Copy files or directories                    | `-r, --recursive`<br>`-u, --update`<br>`-p, --preserve`<br>`--checksum`<br>`--progress`<br>`--dry-run`<br>`--exclude <pat>`<br>`--include <pat>` |
| `move`          | Move or rename files/directories             | `-f, --force`<br>`-i, --interactive`<br>`-b, --backup`<br>`--atomic`<br>`--progress`<br>`--dry-run` |
| `remove`        | Delete files or directories (safe by default)| `-r, --recursive`<br>`-f, --force`<br>`-i, --interactive`<br>`--trash`<br>`--wipe`<br>`--shred <passes>`<br>`--older-than <time>`<br>`--larger-than <size>` |
| `create`        | Create new files or directories              | `-p, --parents`<br>`-t, --type <file\|dir>` |
| `rename`        | Rename files or directories                  | `-f, --force`<br>`-i, --interactive` |
| `link`          | Create hard or symbolic links                | `--hard`<br>`--symbolic`<br>`--relative`<br>`--overwrite` |
| `swap`          | Atomically swap two paths                    | `-f, --force`<br>`-i, --interactive`<br>`-b, --backup`<br>`--atomic`<br>`--dry-run` |
| `merge`         | Merge directories                            | `-f, --force`<br>`-i, --interactive`<br>`-b, --backup`<br>`--strategy <overwrite\|keep-both\|skip>`<br>`--progress`<br>`--dry-run` |
| `search`        | Search by filename or content                | `-r, --recursive`<br>`-n, --name <pattern>`<br>`-c, --content <pattern>`<br>`-i, --ignore-case` |
| `introspect`    | Deep inspection of a file                    | `--head <n>`<br>`--tail <n>`<br>`--count`<br>`--size`<br>`--time`<br>`--type`<br>`--find <pattern>` |
| `compare`       | Compare two files or directories             | `-t, --text`<br>`-b, --binary`<br>`--context <n>`<br>`--ignore-case` |
| `archive`       | Create, extract, or list archives            | **Subcommands:** `create`, `extract`, `list`<br>`-f <zip\|tar\|gz>`<br>`-p, --password <pw>`<br>`--compress <0-9>` |
| `sync`          | Synchronize directories                      | `-r, --recursive`<br>`-u, --update`<br>`--delete`<br>`--backup` |
| `watch`         | Monitor filesystem events                    | `-r, --recursive`<br>`-e, --events <create,modify,delete>` |
| `dedupe`        | Find and handle duplicate files              | `--hash`<br>`--delete`<br>`--link`<br>`--interactive` |
| `process`       | Manage and inspect processes                 | **Subcommands:** `list`, `info`, `terminate`, `suspend`, `resume`<br>`--pid <n>`<br>`--name <name>` |
| `perm`          | View or change permissions                   | `--grant <perm>`<br>`--revoke <perm>`<br>`--list`<br>`--recursive` |
| `undo`          | Revert previous file operations              | `--last <n>`<br>`--file <path>`<br>`--interactive`<br>`--dry-run` |
| `tui`           | Launch interactive Text User Interface (Fossil Fi) | (no extra flags) |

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
