/*
 * -----------------------------------------------------------------------------
 * Project: Fossil Logic
 *
 * This file is part of the Fossil Logic project, which aims to develop high-
 * performance, cross-platform applications and libraries. The code contained
 * herein is subject to the terms and conditions defined in the project license.
 *
 * Author: Michael Gene Brockus (Dreamer)
 *
 * Copyright (C) 2024 Fossil Logic. All rights reserved.
 * -----------------------------------------------------------------------------
 */
#include "fossil/code/help.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* -------------------------------------------------------------------------- */
/* Static tables                                                              */
/* -------------------------------------------------------------------------- */

static const char *const command_names[] = {
    "help", "show", "copy", "move", "swap", "delete", "create", "merge",
    "search", "archive", "dedupe", "undo", "rename", "remove", "rewrite", "split"};

static const char *const command_help[] = {
    "| help | Display help for Shark CLI or a specific command | -e, -a, -q | --examples, --ask, --quiz |",
    "| show | Display files and directories | -h, -a, -l, -r, -t, -m, -s, -T, -d | --help, --all, --long, --human-readable, --recursive, --time, --match, --size, --type, --depth |",
    "| copy | Copy files or directories | -h, -r, -u, -p, -c, -P, -i, -f, -x, -I | --help, --recursive, --update, --parents, --checksum, --progress, --interactive, --force, --exclude, --include |",
    "| move | Move or rename files and directories | -h, -f, -i, -b, -a, -P, -x | --help, --force, --interactive, --backup, --atomic, --progress, --exclude |",
    "| swap | Atomically exchange two files or directories | -h, -f, -i, -b, -a, -t, -n | --help, --force, --interactive, --backup, --atomic, --temp, --no-cross-device |",
    "| delete | Delete files or directories (safe by default) | -h, -r, -f, -i, -t, -w, -s, -o, -l, -e | --help, --recursive, --force, --interactive, --trash, --wipe, --shred, --older-than, --larger-than, --empty |",
    "| create | Create new files or directories | -h, -p, -T, -m | --help, --parents, --type, --mode |",
    "| merge | Merge multiple files or directories | -h, -f, -i, -b, -s, -P, -x | --help, --force, --interactive, --backup, --strategy, --progress, --exclude |",
    "| search | Search for files by name or content | -h, -r, -n, -c, -i, -T, -s, -d | --help, --recursive, --name, --content, --ignore-case, --type, --size, --max-depth |",
    "| archive | Create, extract, or list archives | -h, -c, -x, -l, -f, -p, -C, -X | --help, --create, --extract, --list, --file, --progress, --compress, --exclude |",
    "| dedupe | Detect and handle duplicate files | -h, -d, -l, -i, -m | --help, --hash, --delete, --link, --interactive, --min-size |",
    "| undo | Revert previous file operations | -h, -l, -f, -i, -L | --help, --last, --file, --interactive, --list |",
    "| rename | Rename files or directories | -h, -f, -i, -b, -n | --help, --force, --interactive, --backup, --dry-run |",
    "| remove | Remove files or directories | -h, -r, -f, -i, -t, -w, -l, -e | --help, --recursive, --force, --interactive, --trash, --wipe, --larger-than, --empty |",
    "| rewrite | Rewrite file content | -h, -a, -b, -f, -e, -p | --help, --append, --backup, --force, --encoding, --permissions |",
    "| split | Split files or directories | -h, -l, -n, -b, -p, -r | --help, --lines, --number, --bytes, --prefix, --recursive |",
};

static const char *const command_examples[] = {
    "  shark help --examples\n  shark help --ask\n  shark help delete --ask\n  shark help --ask \"how do I delete safely?\"\n  shark help --quiz\n  shark help --quiz delete\n  shark help delete --quiz",
    "  shark show\n  shark show --all --long --human-readable\n  shark show src --recursive --depth 2\n  shark show src --type file --size",
    "  shark copy src.txt backup.txt\n  shark copy project/ backup/ --recursive --progress\n  shark copy src destination --update --checksum\n  shark copy src/ backup/ --exclude '*.tmp'",
    "  shark move old.txt new.txt\n  shark move project/ archive/ --backup --progress\n  shark move report.txt archive/ --interactive",
    "  shark swap first.txt second.txt\n  shark swap cache/ data/ --backup --atomic\n  shark swap left.txt right.txt --no-cross-device",
    "  shark delete temp.txt\n  shark delete build/ --recursive --interactive\n  shark delete '*.log' --older-than 30d --trash\n  shark delete empty-dir/ --empty",
    "  shark create notes.txt\n  shark create project/src --parents --type dir\n  shark create script.sh --mode 755\n  shark create .gitignore --type file",
    "  shark merge base.txt branch.txt\n  shark merge src/ dist/ --recursive --strategy newest --progress\n  shark merge left/ right/ --exclude '*.bak'",
    "  shark search --name '*.c' --recursive\n  shark search --content 'TODO' src/ --ignore-case\n  shark search --name '*.log' --max-depth 2",
    "  shark archive --create --file release.tar.gz project/\n  shark archive --extract --file release.tar.gz\n  shark archive --list --file release.tar.gz\n  shark archive --create --file source.tar.gz src/ --exclude '*.o'",
    "  shark dedupe project/ --hash --min-size 1K\n  shark dedupe project/ --link --interactive\n  shark dedupe photos/ --delete --interactive",
    "  shark undo --last\n  shark undo --file notes.txt --interactive\n  shark undo --list\n  shark undo --last --interactive",
    "  shark rename old.txt new.txt\n  shark rename project/ projects/ --backup --dry-run\n  shark rename draft.txt final.txt --interactive",
    "  shark remove temp/ --recursive --interactive\n  shark remove '*.tmp' --older-than 7d --trash\n  shark remove empty-dir/ --empty",
    "  shark rewrite config.txt --append '\\noption=true'\n  shark rewrite data.txt --backup --encoding utf-8\n  shark rewrite settings.txt --permissions 600",
    "  shark split large.txt --lines 1000 --prefix part_\n  shark split data.bin --bytes 10M --recursive\n  shark split access.log --number 4 --prefix segment_",
};

static const char *const command_tips[] = {
    "Use 'shark help <command>' or 'shark help --ask \"your question\"' for focused help. Try --quiz for practice.",
    "Add a path to narrow the listing; use --recursive to include subdirectories.",
    "Check both paths before copying; --interactive helps avoid overwriting files.",
    "Confirm the destination and prefer --interactive before moving important files.",
    "Confirm both paths: swap exchanges their contents or names atomically.",
    "Prefer --trash or --interactive, especially for recursive deletion.",
    "Use --type to choose file or directory, and --parents to create missing parents.",
    "Choose a merge strategy explicitly when inputs may conflict.",
    "Use --name or --content to choose what to search for, then narrow with a path.",
    "Choose exactly one archive action: --create, --extract, or --list.",
    "Review detected duplicates before choosing --delete or --link.",
    "Use --list to review available undo operations before reverting one.",
    "Try --dry-run to preview a rename before applying it.",
    "Prefer --trash or --interactive, especially for recursive removal.",
    "Consider --backup before rewriting important files.",
    "Choose a split size with --lines, --number, or --bytes to match your input.",
};

static const size_t command_count =
    sizeof(command_names) / sizeof(command_names[0]);

/* -------------------------------------------------------------------------- */
/* Quiz bank: 15 questions per subject (commands + general)                   */
/* -------------------------------------------------------------------------- */

typedef struct
{
    const char *subject;
    const char *question;
    const char *choices[4];
    int correct;
    const char *explain;
} help_quiz_item_t;

static const help_quiz_item_t help_quizzes[] = {
    /* help */
    {"help", "Which flag shows example usage for Shark commands?", {"--ask", "--examples", "--quiz", "--verbose"}, 1, "Use shark help --examples or shark help <cmd> --examples."},
    {"help", "Which flag starts interactive question mode?", {"--examples", "--quiz", "--ask", "--verbose"}, 2, "--ask answers practical questions about Shark CLI."},
    {"help", "How do you quiz yourself on the delete command?", {"shark quiz delete", "shark help --quiz delete", "shark delete --help-only", "shark help delete --verbose"}, 1, "shark help --quiz delete or shark help delete --quiz."},
    {"help", "What does shark help with no arguments mainly show?", {"Only version", "Command table / overview", "Only quiz", "TUI only"}, 1, "Plain help lists commands and short/long flags."},
    {"help", "How should multi-word ask questions be passed?", {"Unquoted always", "Quoted so the shell keeps them together", "As separate flags", "Only via stdin"}, 1, "Quote multi-word questions: shark help --ask \"how do I delete safely?\""},
    {"help", "Which is valid focused help for one command?", {"shark help delete", "shark delete help only", "shark --help-delete", "shark ask delete"}, 0, "shark help <command> focuses help on that command."},
    {"help", "What does --quiz do when no subject is given?", {"Exits with error", "Uses a random mix from the full bank", "Only general questions", "Opens the TUI"}, 1, "No subject → shuffled pool from the full quiz bank."},
    {"help", "Is --quiz expected to modify the filesystem?", {"Yes, it creates practice files", "Yes, it deletes temp files", "No, it is practice only", "Only with --force"}, 2, "Quiz is interactive practice and does not change files."},
    {"help", "Which pair are the original help flags before --quiz?", {"--tip and --learn", "--examples and --ask", "--verbose and --color", "--list and --last"}, 1, "help historically supported --examples and --ask."},
    {"help", "How do you combine examples with a specific command?", {"Only global examples", "shark help delete --examples", "Examples cannot be focused", "Only via TUI"}, 1, "Command name plus --examples focuses example output."},
    {"help", "What should you try if --ask does not match a topic?", {"Reboot", "Use clearer phrasing or name a command", "Always use --force", "Disable color"}, 1, "Rephrase, quote the question, or run shark help <command> --ask."},
    {"help", "Which subject value targets non-command quiz items?", {"all", "general", "none", "root"}, 1, "Subject general selects cross-command / overview questions."},
    {"help", "Default subject-based quiz length is?", {"1", "15", "50", "Unlimited"}, 1, "Subject quizzes aim for up to 15 questions."},
    {"help", "Valid answer input for a quiz choice includes:", {"Only numbers 1-4", "Only letters A-D", "1-4 or A-D", "Any text"}, 2, "Accept 1–4 or A–D (case-insensitive for letters)."},
    {"help", "Where should users report bugs found while using help?", {"In the quiz score", "Project issue tracker with steps to reproduce", "Only via --ask", "Never report help issues"}, 1, "Report bugs with command, output, and reproduction steps."},

    /* show */
    {"show", "What does shark show primarily do?", {"Delete files", "Display files and directories", "Create archives", "Start the TUI only"}, 1, "show lists and inspects files and directories."},
    {"show", "Which flag includes all entries in a typical listing style?", {"--long", "--all", "--size", "--depth"}, 1, "--all includes entries that would otherwise be omitted."},
    {"show", "Which flag requests a more detailed long listing?", {"--long", "--match", "--type", "--time only"}, 0, "--long provides a detailed listing format."},
    {"show", "Human-readable sizes are enabled with:", {"--size only", "--human-readable", "--match", "--recursive only"}, 1, "Use --human-readable for friendly size units."},
    {"show", "How do you include subdirectories?", {"--depth only", "--recursive", "--all only", "--type dir only"}, 1, "--recursive walks into subdirectories."},
    {"show", "Which flag limits how deep recursion goes on show?", {"--max-depth", "--depth", "--size", "--match"}, 1, "show uses --depth to limit recursion depth."},
    {"show", "Filtering by name/pattern is typically done with:", {"--match", "--content", "--exclude only", "--checksum"}, 0, "--match narrows the listing by pattern."},
    {"show", "Which flag restricts by entry type (file/dir)?", {"--type", "--time", "--long", "--all"}, 0, "--type selects file vs directory (or similar type filters)."},
    {"show", "A solid detailed listing combination is:", {"--force --trash", "--all --long --human-readable", "--create --list", "--dry-run"}, 1, "show --all --long --human-readable is a common detailed view."},
    {"show", "Is show considered a destructive command?", {"Yes, it deletes", "Yes, it moves", "No, it is inspection-only", "Only with --recursive"}, 2, "show is non-destructive inspection."},
    {"show", "Showing only files under src two levels deep is closest to:", {"shark show src --recursive --depth 2 --type file", "shark delete src --depth 2", "shark archive src --depth 2", "shark undo src --depth 2"}, 0, "Combine path, --recursive, --depth, and --type as needed."},
    {"show", "Which flag relates to time-oriented display?", {"--time", "--trash", "--checksum", "--parents"}, 0, "--time adjusts time-related listing behavior."},
    {"show", "Size-oriented filtering/display uses:", {"--size", "--shred", "--strategy", "--prefix"}, 0, "--size is the size-related flag for show."},
    {"show", "Before deleting a tree, a good first step is often:", {"shark show on that path", "shark delete --force immediately", "shark swap the tree", "Disable safety magic"}, 0, "Inspect with show before destructive operations."},
    {"show", "Can show take a path argument to narrow the listing?", {"No, always lists /", "Yes, pass a path", "Only with --force", "Only in TUI"}, 1, "Add a path to focus the listing on that location."},

    /* copy */
    {"copy", "Primary purpose of shark copy?", {"Move only", "Copy files or directories", "Delete duplicates", "Split archives"}, 1, "copy duplicates files or directory trees."},
    {"copy", "Recursive directory copy uses:", {"--parents", "--recursive", "--atomic", "--trash"}, 1, "--recursive copies directory trees."},
    {"copy", "Which flag copies only when the source is newer?", {"--force", "--update", "--checksum", "--include"}, 1, "--update avoids overwriting newer destinations."},
    {"copy", "How do you skip *.tmp paths while copying?", {"--include '*.tmp'", "--exclude '*.tmp'", "--force", "--parents"}, 1, "Use --exclude with a pattern."},
    {"copy", "Which flag asks before overwriting?", {"--interactive", "--force", "--checksum", "--progress"}, 0, "--interactive prompts before overwrites."},
    {"copy", "Verifying content after copy is associated with:", {"--parents", "--checksum", "--exclude", "--type"}, 1, "--checksum helps verify copied content."},
    {"copy", "Progress feedback during large copies uses:", {"--progress", "--verbose only", "--dry-run", "--list"}, 0, "--progress shows transfer progress."},
    {"copy", "Creating missing parent directories is typically:", {"--parents", "--recursive only", "--update", "--atomic"}, 0, "--parents creates missing parent path components when supported."},
    {"copy", "A careful project backup command is closest to:", {"shark copy project/ backup/ --recursive --progress --update --exclude '*.tmp'", "shark delete project/ --recursive", "shark move project/ backup/ --force only", "shark undo project/"}, 0, "Recursive + progress + update + exclude is a solid backup pattern."},
    {"copy", "What does --force generally imply for copy?", {"Always trash", "Override prompts / allow overwrites more aggressively", "Enable checksum only", "Disable recursion"}, 1, "--force relaxes confirmation-oriented safety (use carefully)."},
    {"copy", "Include-only patterns are selected with:", {"--exclude", "--include", "--match on copy", "--type"}, 1, "--include restricts which paths are copied."},
    {"copy", "Before copying over important destinations you should:", {"Prefer --interactive", "Always --force first", "Skip checking paths", "Use --shred"}, 0, "Confirm destinations; --interactive helps avoid accidents."},
    {"copy", "Is copy the same as move?", {"Yes", "No — copy leaves the source in place", "Only on Windows", "Only with --atomic"}, 1, "copy duplicates; move relocates."},
    {"copy", "Checksum after copy is most useful when:", {"You want integrity confidence", "You want faster copies always", "You are deleting sources", "You are renaming only"}, 0, "--checksum trades time for verification."},
    {"copy", "Safety Magic may still warn about risky targets even for copy because:", {"Copy never touches metadata", "Sensitive paths still deserve caution", "Copy ignores all paths", "Warnings only apply to show"}, 1, "Protected/sensitive locations can still warrant warnings."},

    /* move */
    {"move", "shark move is used to:", {"Only list files", "Move or rename files and directories", "Only create archives", "Only search content"}, 1, "move relocates or renames paths."},
    {"move", "Prefer which flag before moving important files?", {"--force only", "--interactive", "--shred", "--create"}, 1, "--interactive confirms before risky moves."},
    {"move", "Keeping a backup when destination may exist uses:", {"--backup", "--trash", "--checksum", "--depth"}, 0, "--backup helps preserve existing destination data."},
    {"move", "Atomic-oriented move behavior is associated with:", {"--atomic", "--exclude only", "--parents", "--type"}, 0, "--atomic aims for all-or-nothing style relocation when supported."},
    {"move", "Progress on large moves uses:", {"--progress", "--list", "--dry-run on move", "--hash"}, 0, "--progress reports progress during the operation."},
    {"move", "Skipping matching paths while moving uses:", {"--exclude", "--include only on move", "--match", "--content"}, 0, "--exclude filters paths out of the move set."},
    {"move", "Unlike copy, after a successful move the source typically:", {"Remains unchanged", "Is no longer at the old path", "Is shredded", "Is archived automatically"}, 1, "move relocates; the old path should not remain as before."},
    {"move", "A cautious move of a project tree looks like:", {"shark move project/ archive/ --backup --progress", "shark move project/ archive/ --force --shred", "shark delete project/", "shark show --move"}, 0, "Prefer backup/progress/interactive over blind force."},
    {"move", "Confirm destination before moving because:", {"Moves are free of risk", "Data can be hard to recover if misplaced", "Move always uses trash", "Move cannot fail"}, 1, "Misplaced moves are a common source of data loss pain."},
    {"move", "Which is closer to rename of a single file?", {"shark move old.txt new.txt", "shark search old.txt", "shark archive old.txt", "shark dedupe old.txt"}, 0, "move old new is the classic rename/relocate form."},
    {"move", "--force on move generally means:", {"Always interactive", "Override soft prompts / proceed more aggressively", "Enable undo only", "Convert to copy"}, 1, "Use --force only when you trust the target set."},
    {"move", "Safety analysis may block or warn on:", {"Only empty paths", "Protected or high-risk filesystem targets", "Any path under $HOME", "Only network drives"}, 1, "Danger analysis targets protected/sensitive locations."},
    {"move", "If you need the original left in place, use:", {"move", "copy", "delete", "swap only"}, 1, "copy preserves the source."},
    {"move", "Interactive mode is especially useful when:", {"Paths are disposable", "Multiple matches or overwrites may occur", "You disabled all flags", "You only list files"}, 1, "Prompts help when outcomes are ambiguous."},
    {"move", "After an accidental move, first recovery instinct in Shark is:", {"Reinstall OS", "shark undo --list / --last", "shark delete --force", "shark quiz"}, 1, "Check undo points before further changes."},

    /* swap */
    {"swap", "shark swap is designed to:", {"Delete both paths", "Atomically exchange two files or directories", "Only list archives", "Merge content line-wise"}, 1, "swap exchanges two paths atomically when possible."},
    {"swap", "Confirm both paths because swap:", {"Copies only", "Exchanges contents or names", "Always trashes both", "Only renames one path"}, 1, "Both sides are involved in the exchange."},
    {"swap", "Backup-oriented swap uses:", {"--backup", "--trash", "--older-than", "--prefix"}, 0, "--backup can preserve prior state when supported."},
    {"swap", "Atomic behavior is requested with:", {"--atomic", "--recursive", "--content", "--hash"}, 0, "--atomic emphasizes all-or-nothing exchange."},
    {"swap", "Keeping both paths on the same volume relates to:", {"--no-cross-device", "--exclude", "--parents", "--type"}, 0, "--no-cross-device constrains cross-device swaps."},
    {"swap", "Temporary path control uses:", {"--temp", "--trash", "--depth", "--match"}, 0, "--temp can influence temporary workspace for the swap."},
    {"swap", "Interactive confirmation flag is:", {"--interactive", "--list", "--create", "--lines"}, 0, "--interactive prompts before proceeding."},
    {"swap", "A basic swap of two files is:", {"shark swap a.txt b.txt", "shark move a.txt b.txt --swap", "shark copy a.txt b.txt --atomic", "shark merge a.txt b.txt"}, 0, "shark swap first second is the direct form."},
    {"swap", "Compared to two sequential moves, swap aims to:", {"Be slower always", "Avoid intermediate broken states", "Delete both files", "Skip permissions"}, 1, "Atomic exchange reduces intermediate inconsistency."},
    {"swap", "--force on swap means:", {"Always cross-device", "Proceed more aggressively / less prompting", "Enable shred", "Convert to archive"}, 1, "Prefer interactive confirmation for important paths."},
    {"swap", "Swapping directories is:", {"Never supported", "Supported as files or directories exchange", "Only with --lines", "Only in TUI"}, 1, "swap targets two files or directories."},
    {"swap", "If swap fails midway, ideal design goal is:", {"Partial random rename", "No half-applied exchange", "Automatic delete", "Silent success"}, 1, "Atomic semantics avoid partial exchange."},
    {"swap", "Good practice before swap:", {"Confirm both paths and consider --backup", "Always --force", "Disable undo", "Run --shred first"}, 0, "Verify paths; backup when uncertain."},
    {"swap", "swap is closer in spirit to:", {"delete", "atomic exchange", "search", "split"}, 1, "It exchanges two targets."},
    {"swap", "Which flag does NOT belong primarily to swap?", {"--atomic", "--no-cross-device", "--older-than", "--temp"}, 2, "--older-than is a delete/remove style filter, not swap core."},

    /* delete */
    {"delete", "Which flag moves items to the platform trash?", {"--force", "--trash", "--wipe", "--shred"}, 1, "Prefer --trash for recoverable removal."},
    {"delete", "delete vs remove: safer default path is?", {"remove", "delete", "both identical", "neither supports trash"}, 1, "delete supports trash, wipe, shred, and richer filters."},
    {"delete", "When should you use --shred or --wipe?", {"Always", "Only when you intentionally overwrite content", "Instead of --trash always", "Only with --empty"}, 1, "Overwrite modes are intentional and not full forensic erase everywhere."},
    {"delete", "Recursive deletion of a directory uses:", {"--recursive", "--parents", "--atomic", "--checksum"}, 0, "--recursive processes directory trees."},
    {"delete", "Confirm each item with:", {"--interactive", "--force", "--list", "--hash"}, 0, "--interactive prompts per item / as designed."},
    {"delete", "Filter by age uses:", {"--older-than", "--larger-than", "--max-depth", "--prefix"}, 0, "--older-than selects aged entries (e.g. 30d)."},
    {"delete", "Filter by size uses:", {"--older-than", "--larger-than", "--strategy", "--encoding"}, 1, "--larger-than filters by size."},
    {"delete", "Target empty directories specifically with:", {"--empty", "--trash only", "--create", "--dry-run"}, 0, "--empty focuses on empty directories."},
    {"delete", "A safer cleanup of old logs is closest to:", {"shark delete logs/ --older-than 30d --trash --interactive", "shark delete logs/ --force --shred", "shark remove / --recursive", "shark swap logs/ /tmp"}, 0, "Age filter + trash + interactive is the safe pattern."},
    {"delete", "--force on delete generally:", {"Enables trash only", "Overrides soft safety prompts (still respect hard blocks)", "Disables recursion", "Turns into copy"}, 1, "Hard protected-path blocks may still apply."},
    {"delete", "After accidental delete, first check:", {"shark undo --list", "shark quiz", "shark archive --force", "shark tui --shred"}, 0, "Review undo points before further changes."},
    {"delete", "Prefer trash over permanent delete when:", {"You might need the data later", "You always want shred", "Path is empty only", "Using --create"}, 0, "Recoverability first."},
    {"delete", "Safety Magic Logic is especially relevant to delete because:", {"Delete is always safe", "Destructive ops near protected paths are high risk", "Delete cannot recurse", "Magic only affects show"}, 1, "Danger analysis protects critical targets."},
    {"delete", "Which is NOT a delete-oriented flag?", {"--trash", "--wipe", "--shred", "--dry-run"}, 3, "--dry-run is associated more with rename preview, not delete core set."},
    {"delete", "Rule of thumb for day-to-day removal:", {"Always --force --shred", "Prefer delete with --trash/--interactive", "Always use remove without flags", "Prefer swap"}, 1, "Safer defaults first; escalate only when intentional."},

    /* create */
    {"create", "shark create is used to:", {"Delete paths", "Create new files or directories", "Search content", "Undo operations"}, 1, "create makes new files or directories."},
    {"create", "Creating missing parents uses:", {"--parents", "--recursive", "--trash", "--atomic"}, 0, "--parents creates intermediate directories."},
    {"create", "Choosing file vs directory uses:", {"--type", "--mode only", "--strategy", "--hash"}, 0, "--type selects file or dir."},
    {"create", "Permission/mode setting uses:", {"--mode", "--encoding", "--prefix", "--depth"}, 0, "--mode sets permissions (e.g. 755)."},
    {"create", "Create a nested directory project/src:", {"shark create project/src --parents --type dir", "shark delete project/src", "shark move project/src", "shark search project/src"}, 0, "parents + type dir is the nested dir pattern."},
    {"create", "Create an executable script with mode 755:", {"shark create script.sh --mode 755", "shark create script.sh --trash", "shark create script.sh --shred", "shark create script.sh --list"}, 0, "Use --mode for permission bits."},
    {"create", "Default create without --type typically creates:", {"Always a directory", "A file or as documented default", "An archive", "A symlink only"}, 1, "Follow tool default; use --type to be explicit."},
    {"create", "Is create destructive to existing content by design?", {"It should not blindly destroy without flags/policy", "It always shreds", "It always moves old files", "It always swaps"}, 0, "Creating should not surprise-destroy; be explicit about overwrites."},
    {"create", "Which flag does NOT belong to create’s core set?", {"--parents", "--type", "--mode", "--older-than"}, 3, "--older-than is a delete-style filter."},
    {"create", "Creating .gitignore as a file:", {"shark create .gitignore --type file", "shark delete .gitignore", "shark archive .gitignore --create", "shark undo .gitignore"}, 0, "Explicit --type file when you need a file."},
    {"create", "Why use --parents?", {"To delete parents", "To create missing intermediate directories", "To enable shred", "To start quiz"}, 1, "Avoids failure when intermediate dirs are missing."},
    {"create", "Mode 644 vs 755 commonly differs in:", {"Execute permission for owner/group/others as applicable", "Archive format", "Search depth", "Color output"}, 0, "Mode bits control access including execute."},
    {"create", "Best practice for path creation:", {"Be explicit with --type when ambiguous", "Always --force", "Always --shred", "Never use --parents"}, 0, "Clarity beats surprise."},
    {"create", "create is categorized under:", {"Inspect", "Change (create paths)", "Remove only", "Recover only"}, 1, "It changes the filesystem by adding paths."},
    {"create", "If create fails because parent is missing, try:", {"--parents", "--trash", "--quiz", "--list"}, 0, "Add --parents and retry."},

    /* merge */
    {"merge", "shark merge is for:", {"Merging multiple files or directories", "Only deleting empties", "Only quiz", "Only listing"}, 0, "merge combines multiple inputs."},
    {"merge", "Conflict handling strategy is selected with:", {"--strategy", "--trash", "--depth", "--prefix"}, 0, "Choose --strategy explicitly when inputs may conflict."},
    {"merge", "Interactive merge confirmation uses:", {"--interactive", "--force only", "--hash", "--lines"}, 0, "--interactive helps when conflicts appear."},
    {"merge", "Backup during merge uses:", {"--backup", "--empty", "--type", "--content"}, 0, "--backup preserves prior state when supported."},
    {"merge", "Progress for large merges uses:", {"--progress", "--dry-run", "--shred", "--match"}, 0, "--progress reports long-running work."},
    {"merge", "Excluding paths from merge uses:", {"--exclude", "--include only", "--older-than", "--mode"}, 0, "--exclude skips matching paths."},
    {"merge", "Why set strategy explicitly?", {"Merges never conflict", "Inputs may conflict; policy should be clear", "Strategy disables safety", "Strategy is only for show"}, 1, "Ambiguous merges need an explicit policy."},
    {"merge", "Force on merge generally means:", {"Always interactive", "Proceed more aggressively", "Convert to delete", "Enable TUI"}, 1, "Prefer interactive when unsure."},
    {"merge", "A recursive merge with newest strategy is closest to:", {"shark merge src/ dist/ --recursive --strategy newest --progress", "shark delete src/", "shark show --strategy newest", "shark undo --strategy"}, 0, "Combine recursion, strategy, and progress as needed."},
    {"merge", "merge is closer to:", {"Combining inputs", "Atomic swap only", "Content search only", "Archive extract only"}, 0, "It unifies multiple sources."},
    {"merge", "Before merging important trees:", {"Review inputs; consider --backup/--interactive", "Always --force first", "Disable exclude always", "Skip strategy"}, 0, "Backups and prompts reduce regret."},
    {"merge", "Which flag is least specific to merge?", {"--strategy", "--backup", "--progress", "--shred"}, 3, "--shred is a delete-oriented destructive mode."},
    {"merge", "Excluding backup files during merge example pattern:", {"--exclude '*.bak'", "--include only '*.bak'", "--trash '*.bak'", "--mode '*.bak'"}, 0, "Exclude patterns filter noise/artifacts."},
    {"merge", "If merge result surprises you, recovery path starts with:", {"undo --list", "quiz", "create --force", "color disable"}, 0, "Use undo points when available."},
    {"merge", "merge without a strategy when conflicts exist is:", {"Always ideal", "Risky / ambiguous", "Impossible", "Only for swap"}, 1, "Be explicit about conflict policy."},

    /* search */
    {"search", "Search by filename pattern uses:", {"--name", "--content", "--trash", "--mode"}, 0, "--name selects by name/pattern."},
    {"search", "Search file contents uses:", {"--content", "--name only", "--parents", "--atomic"}, 0, "--content scans inside files."},
    {"search", "Case-insensitive search adds:", {"--ignore-case", "--force", "--backup", "--prefix"}, 0, "--ignore-case for case-insensitive matching."},
    {"search", "Recursive search uses:", {"--recursive", "--empty", "--shred", "--list only"}, 0, "--recursive walks trees."},
    {"search", "Limit recursion depth with:", {"--max-depth", "--depth only on show", "--larger-than", "--temp"}, 0, "search uses --max-depth."},
    {"search", "Filter by type during search uses:", {"--type", "--encoding", "--strategy", "--checksum"}, 0, "--type narrows file vs dir etc."},
    {"search", "Size-oriented search filtering uses:", {"--size", "--shred", "--ask", "--quiz"}, 0, "--size constrains by size."},
    {"search", "Find TODO comments case-insensitively in src:", {"shark search --content 'TODO' src/ --ignore-case", "shark delete TODO", "shark create TODO --type dir", "shark undo TODO"}, 0, "Content + path + ignore-case is the pattern."},
    {"search", "Find all *.c files recursively:", {"shark search --name '*.c' --recursive", "shark archive --name '*.c'", "shark swap --name '*.c'", "shark merge --name '*.c'"}, 0, "Name pattern + recursive."},
    {"search", "search is primarily:", {"Destructive", "Inspection / discovery", "Archive create", "Mode bits"}, 1, "Non-destructive discovery."},
    {"search", "Start wide or narrow?", {"Start narrow (path/type/name) then widen", "Always scan entire disk first", "Always --force", "Never use path"}, 0, "Narrow first for speed and relevance."},
    {"search", "Which flag does not belong to search core?", {"--name", "--content", "--ignore-case", "--shred"}, 3, "--shred is delete-oriented."},
    {"search", "Combining name and content is:", {"Invalid", "Valid to refine results", "Only in TUI", "Only with --force"}, 1, "Compose filters to refine."},
    {"search", "max-depth 2 means:", {"Unlimited", "Limited recursion depth", "Only two matches", "Two threads"}, 1, "Caps how deep the walk goes."},
    {"search", "After finding paths, a common next safe step is:", {"show / review before delete", "Immediate --force delete", "swap with /", "disable safety"}, 0, "Inspect before destructive follow-ups."},

    /* archive */
    {"archive", "Choose exactly one primary action among:", {"--create, --extract, --list", "--force, --trash, --wipe", "--name, --content, --type", "--lines, --bytes, --number"}, 0, "One of create / extract / list per run."},
    {"archive", "Create an archive with:", {"--create", "--extract", "--list", "--undo"}, 0, "--create builds an archive."},
    {"archive", "Extract an archive with:", {"--extract", "--create", "--dedupe", "--merge"}, 0, "--extract unpacks."},
    {"archive", "List archive contents with:", {"--list", "--show only", "--search", "--quiz"}, 0, "--list shows members."},
    {"archive", "Specify archive file with:", {"--file", "--mode", "--depth", "--match"}, 0, "--file sets the archive path."},
    {"archive", "Exclude build artifacts while creating:", {"--exclude '*.o'", "--include only '*.o'", "--shred '*.o'", "--older-than '*.o'"}, 0, "--exclude filters members at create time."},
    {"archive", "Progress for large archives uses:", {"--progress", "--interactive only", "--dry-run", "--hash only"}, 0, "--progress reports long operations."},
    {"archive", "Compression-related flag in the pallet is:", {"--compress", "--trash", "--parents", "--atomic"}, 0, "--compress relates to compression settings."},
    {"archive", "Package project into release.tar.gz:", {"shark archive --create --file release.tar.gz project/", "shark delete release.tar.gz project/", "shark search --file release.tar.gz", "shark undo --file release.tar.gz"}, 0, "create + file + path."},
    {"archive", "Before extracting over important dirs:", {"List first; be careful with destinations", "Always --force extract blind", "Always shred archive", "Skip --file"}, 0, "List and verify before extract."},
    {"archive", "Can create and extract be combined in one intended exclusive action model?", {"Yes, always both", "No — choose one primary action", "Only with --quiz", "Only on Windows"}, 1, "Exclusive action model: create XOR extract XOR list."},
    {"archive", "archive helps with:", {"Packaging and transport of trees", "Only searching TODO", "Only permission bits", "Only undo history"}, 0, "Create/extract/list archives."},
    {"archive", "Which flag is least archive-specific?", {"--create", "--extract", "--list", "--ignore-case"}, 3, "--ignore-case is search-oriented."},
    {"archive", "After create, verify with:", {"--list on the archive file", "--shred", "--quiz", "--mode 000"}, 0, "List members to verify."},
    {"archive", "Exclude during create is useful for:", {"Skipping build outputs and noise", "Deleting the archive", "Enabling trash", "Starting TUI"}, 0, "Keep archives lean and relevant."},

    /* dedupe */
    {"dedupe", "shark dedupe is for:", {"Detecting and handling duplicate files", "Creating directories only", "Only quiz scoring", "Only coloring output"}, 0, "Find and handle duplicates."},
    {"dedupe", "Hash-based detection relates to:", {"--hash", "--trash", "--parents", "--lines"}, 0, "--hash uses content hashing."},
    {"dedupe", "Removing extras uses:", {"--delete", "--create", "--extract", "--ask"}, 0, "--delete removes duplicate extras (carefully)."},
    {"dedupe", "Replacing duplicates with links uses:", {"--link", "--merge", "--swap always", "--split"}, 0, "--link replaces duplicates with links when supported."},
    {"dedupe", "Confirm before destructive dedupe with:", {"--interactive", "--force only", "--compress", "--type"}, 0, "Always review; prefer interactive."},
    {"dedupe", "Ignore tiny files with:", {"--min-size", "--max-depth", "--older-than only", "--prefix"}, 0, "--min-size filters small files out of consideration."},
    {"dedupe", "Before --delete on duplicates you should:", {"Review matches", "Skip review", "Always shred first", "Disable interactive"}, 0, "Review first; delete second."},
    {"dedupe", "Example scan with minimum size:", {"shark dedupe project/ --hash --min-size 1K", "shark dedupe project/ --create", "shark show --hash", "shark undo --min-size"}, 0, "Hash + min-size is a common scan."},
    {"dedupe", "Linking duplicates is often safer than delete when:", {"You want space savings without losing paths", "You want shred", "You want archives", "You want quiz points"}, 0, "Links preserve reachability while saving space."},
    {"dedupe", "dedupe is primarily about:", {"Identical/same content files", "Only empty dirs", "Only permissions", "Only timestamps"}, 0, "Duplicate content detection and handling."},
    {"dedupe", "Which flag is least central to dedupe?", {"--hash", "--delete", "--link", "--compress"}, 3, "--compress is archive-oriented."},
    {"dedupe", "Interactive dedupe helps avoid:", {"Accidental removal of wanted copies", "Faster hashing", "Better colors", "Longer --help"}, 0, "Human confirmation prevents regret."},
    {"dedupe", "min-size 1K means:", {"Skip files smaller than 1K", "Only files named 1K", "Max 1K results", "1K threads"}, 0, "Size floor for candidates."},
    {"dedupe", "If unsure after scanning, prefer:", {"--link or interactive review over blind --delete", "Blind --force --delete", "Format disk", "Disable safety"}, 0, "Conservative handling first."},
    {"dedupe", "dedupe results should be treated as:", {"Candidates to review", "Always automatic deletes", "Quiz answers", "Archive members only"}, 0, "Detection ≠ automatic destruction."},

    /* undo */
    {"undo", "First command when unsure what will be restored?", {"shark undo --last", "shark undo --force", "shark undo --list", "shark undo --file *"}, 2, "Always --list first when unsure."},
    {"undo", "Revert the most recent operation with:", {"--last", "--list only", "--create", "--extract"}, 0, "--last targets the newest undo point."},
    {"undo", "Target a specific path with:", {"--file", "--name only", "--content", "--prefix"}, 0, "--file focuses undo on a path."},
    {"undo", "Confirm undo interactively with:", {"--interactive", "--shred", "--parents", "--compress"}, 0, "--interactive confirms before applying."},
    {"undo", "List available undo points with:", {"--list", "--quiz", "--examples", "--color"}, 0, "--list reviews history."},
    {"undo", "undo exists because:", {"Some file ops are reversible when recorded", "All ops are permanent", "Quiz needs scores", "Archives cannot extract"}, 0, "Shark records reversible operations when possible."},
    {"undo", "Safe sequence is:", {"--list then --last --interactive", "--last --force immediately", "--delete then --last", "--shred then --list"}, 0, "Inspect, then revert carefully."},
    {"undo", "If no undo points exist:", {"Nothing to revert", "Automatic full disk restore", "Quiz starts", "TUI opens"}, 0, "Undo depends on recorded history."},
    {"undo", "undo is categorized as:", {"Recover", "Inspect only", "Archive create", "Mode bits"}, 0, "Recovery from prior ops."},
    {"undo", "Prefer interactive undo when:", {"You might revert the wrong point", "You always want force", "Listing is disabled", "Color is off"}, 0, "Confirmation reduces mistakes."},
    {"undo", "Which flag is not an undo core flag?", {"--last", "--list", "--file", "--exclude"}, 3, "--exclude is not the primary undo selector set."},
    {"undo", "After a bad move, try:", {"shark undo --list", "shark quiz move", "shark create --force /", "shark archive --list only"}, 0, "Check undo history first."},
    {"undo", "Combining --last and --interactive is:", {"Valid cautious pattern", "Invalid", "Only for search", "Only for show"}, 0, "Confirm the last revert."},
    {"undo", "undo --file notes.txt means:", {"Target undo related to notes.txt", "Delete notes.txt", "Create notes.txt", "Quiz on notes"}, 0, "Path-scoped undo."},
    {"undo", "Best practice:", {"List before last", "Always force last", "Never list", "Shred history"}, 0, "List → decide → interactive last/file."},

    /* rename */
    {"rename", "Preview a rename without applying it using:", {"--backup", "--dry-run", "--interactive only", "--force"}, 1, "--dry-run previews renames."},
    {"rename", "Apply rename with a safety copy of prior name/data using:", {"--backup", "--trash", "--hash", "--lines"}, 0, "--backup helps preserve prior state."},
    {"rename", "Confirm ambiguous renames with:", {"--interactive", "--create", "--extract", "--content"}, 0, "--interactive prompts when needed."},
    {"rename", "Force rename more aggressively with:", {"--force", "--list", "--quiz", "--parents"}, 0, "Use --force only when sure."},
    {"rename", "Safe pattern for important rename:", {"--dry-run then apply with --backup", "--force first", "--shred then rename", "--delete source first"}, 0, "Preview, then backup apply."},
    {"rename", "shark rename old.txt new.txt is:", {"Valid basic form", "Invalid", "Only with --recursive", "Only in TUI"}, 0, "Direct old → new rename."},
    {"rename", "Compared to move, rename is:", {"Focused on renaming paths", "Only for archives", "Only for search", "Only for quiz"}, 0, "Rename specializes path renaming workflows."},
    {"rename", "dry-run output should be treated as:", {"Preview only", "Already applied", "Automatic backup", "Delete plan"}, 0, "No apply until you run without dry-run."},
    {"rename", "Which flag is least rename-specific?", {"--dry-run", "--backup", "--interactive", "--max-depth"}, 3, "--max-depth is search-oriented."},
    {"rename", "If rename goes wrong and undo exists:", {"shark undo --list", "shark quiz rename", "shark archive --force", "Disable color"}, 0, "Use undo history."},
    {"rename", "Interactive is useful when:", {"Multiple matches may be involved", "Always alone", "Never", "Only for --list"}, 0, "Ambiguity → prompts."},
    {"rename", "Backup before rename helps when:", {"Destination/name collision risk exists", "Files are empty only", "Using show", "Using search"}, 0, "Preserve prior bytes/names."},
    {"rename", "rename is a:", {"Change operation", "Pure inspect", "Pure recover", "Pure archive"}, 0, "It changes path names."},
    {"rename", "Best first step on production data:", {"--dry-run", "--force", "--shred", "--wipe"}, 0, "Preview first."},
    {"rename", "After dry-run looks good:", {"Run without --dry-run (optionally --backup)", "Run --shred", "Run --quiz", "Delete the file first"}, 0, "Apply the planned rename carefully."},

    /* remove */
    {"remove", "remove compared to delete is generally:", {"Richer recovery options", "Lighter removal with fewer recovery options", "Identical in all flags", "Only for archives"}, 1, "remove is the lighter removal command."},
    {"remove", "Recursive remove uses:", {"--recursive", "--parents", "--strategy", "--hash"}, 0, "--recursive for trees."},
    {"remove", "Prefer confirmation with:", {"--interactive", "--force only", "--create", "--list only"}, 0, "Interactive for safety."},
    {"remove", "Trash support on remove (when available) uses:", {"--trash", "--checksum", "--prefix", "--encoding"}, 0, "Prefer trash when the command supports it."},
    {"remove", "Wipe-oriented removal relates to:", {"--wipe", "--dry-run", "--examples", "--ask"}, 0, "--wipe is destructive content-oriented removal."},
    {"remove", "Size filter uses:", {"--larger-than", "--max-depth", "--name", "--content"}, 0, "--larger-than filters by size."},
    {"remove", "Empty directory focus uses:", {"--empty", "--type file only", "--compress", "--link"}, 0, "--empty targets empty dirs."},
    {"remove", "Rule of thumb:", {"Use delete for day-to-day safer path; remove when intentional direct removal", "Always prefer remove over delete", "Never use either", "Only use remove with --force"}, 0, "delete is the safer default path in Shark guidance."},
    {"remove", "Force on remove means:", {"More aggressive / less prompting", "Enables quiz", "Creates backups only", "Starts TUI"}, 0, "Use carefully."},
    {"remove", "Before recursive remove of temp/:", {"show / interactive / consider trash", "Immediate --force", "swap with /", "archive --force /"}, 0, "Inspect and confirm."},
    {"remove", "Which is more recovery-oriented overall?", {"delete", "remove", "Neither", "Only swap"}, 0, "delete has richer recovery-oriented options."},
    {"remove", "If you might need files later, prefer:", {"trash-capable flow (often via delete)", "Always wipe", "Always shred", "Always force"}, 0, "Recoverability first."},
    {"remove", "remove is categorized under:", {"Remove operations", "Inspect only", "Create only", "Quiz only"}, 0, "It removes paths."},
    {"remove", "Larger-than filter helps when:", {"Clearing big artifacts", "Searching text", "Creating dirs", "Listing undo"}, 0, "Target large files selectively."},
    {"remove", "After accidental remove, check:", {"undo --list", "quiz remove", "color auto", "version only"}, 0, "Undo when recorded."},

    /* rewrite */
    {"rewrite", "shark rewrite is for:", {"Rewriting file content", "Only listing dirs", "Only extracting archives", "Only hashing duplicates"}, 0, "rewrite changes file contents."},
    {"rewrite", "Append content using:", {"--append", "--extract", "--link", "--depth"}, 0, "--append adds to the end."},
    {"rewrite", "Backup before rewrite uses:", {"--backup", "--trash only", "--min-size", "--name"}, 0, "Always consider --backup on important files."},
    {"rewrite", "Force rewrite more aggressively with:", {"--force", "--list", "--quiz", "--parents"}, 0, "Force reduces soft stops; use carefully."},
    {"rewrite", "Encoding control uses:", {"--encoding", "--strategy", "--compress", "--temp"}, 0, "--encoding sets text encoding handling."},
    {"rewrite", "Permission-related rewrite flag:", {"--permissions", "--ignore-case", "--max-depth", "--hash"}, 0, "--permissions adjusts mode bits as supported."},
    {"rewrite", "Safe pattern for config edits:", {"--backup before changing content", "--shred first", "--force always", "--delete then create only"}, 0, "Backup first on important files."},
    {"rewrite", "Example append line:", {"shark rewrite config.txt --append '\\noption=true'", "shark search config.txt --append", "shark show --append", "shark undo --append"}, 0, "rewrite --append modifies content."},
    {"rewrite", "rewrite is a:", {"Change operation on content", "Pure inspect", "Pure archive list", "Pure quiz"}, 0, "It mutates file bytes."},
    {"rewrite", "Which flag is least rewrite-specific?", {"--append", "--backup", "--encoding", "--older-than"}, 3, "--older-than is delete-style filtering."},
    {"rewrite", "If rewrite goes wrong and backup/undo exist:", {"Restore via backup/undo", "Always reformat disk", "Start quiz", "Disable verbose"}, 0, "Use recovery paths you prepared."},
    {"rewrite", "Permissions 600 commonly means:", {"Owner read/write only style access", "World writable", "Execute only", "Directory sticky only"}, 0, "Tight owner-only access is a common 600 intent."},
    {"rewrite", "Encoding utf-8 is specified roughly as:", {"--encoding utf-8", "--type utf-8", "--mode utf-8", "--name utf-8"}, 0, "Use --encoding with the desired charset name."},
    {"rewrite", "Prefer careful workflows when:", {"Editing production configs", "Showing a directory", "Listing help", "Printing version"}, 0, "Content edits on important files need caution."},
    {"rewrite", "Blind rewrite without backup on critical data is:", {"Discouraged", "Required", "Same as show", "Same as search"}, 0, "Back up first."},

    /* split */
    {"split", "shark split is for:", {"Splitting files or directories into parts", "Merging only", "Only deleting", "Only undoing"}, 0, "split chunks inputs into parts."},
    {"split", "Split by line count uses:", {"--lines", "--bytes", "--number only", "--hash"}, 0, "--lines sets lines per part."},
    {"split", "Split into a fixed number of parts uses:", {"--number", "--trash", "--strategy", "--content"}, 0, "--number selects how many parts."},
    {"split", "Split by size uses:", {"--bytes", "--mode", "--encoding", "--link"}, 0, "--bytes sets size-based chunks."},
    {"split", "Output name prefix uses:", {"--prefix", "--parents", "--atomic", "--ignore-case"}, 0, "--prefix names output segments."},
    {"split", "Recursive split behavior uses:", {"--recursive", "--extract", "--list", "--ask"}, 0, "--recursive when splitting trees as supported."},
    {"split", "Example line split:", {"shark split large.txt --lines 1000 --prefix part_", "shark merge large.txt --lines 1000", "shark delete --lines 1000", "shark show --prefix part_"}, 0, "lines + prefix is a common text split."},
    {"split", "Example byte split:", {"shark split data.bin --bytes 10M --prefix chunk_", "shark archive --bytes 10M", "shark undo --bytes 10M", "shark quiz --bytes 10M"}, 0, "bytes + prefix for binary-sized chunks."},
    {"split", "Choose split size to:", {"Match input and downstream needs", "Always maximize parts", "Always one byte", "Always ignore prefix"}, 0, "Match workflow constraints (email limits, processing, etc.)."},
    {"split", "split is categorized under:", {"Organize", "Only recover", "Only inspect", "Only quiz"}, 0, "Organize large inputs into parts."},
    {"split", "Which flag is least split-specific?", {"--lines", "--number", "--bytes", "--shred"}, 3, "--shred is delete-oriented."},
    {"split", "Prefix part_ yields names like:", {"part_aa / part_00 style segments", "Only original name", "Only .tar.gz", "Only undo ids"}, 0, "Prefix shapes output filenames."},
    {"split", "Before splitting important sole copies:", {"Keep an original backup", "Delete original first", "Always --force", "Disable interactive globally"}, 0, "Don’t risk the only copy."},
    {"split", "number 4 means roughly:", {"Aim for four parts", "Four threads only", "Four retries", "Four quizzes"}, 0, "--number targets part count."},
    {"split", "After split, verify with:", {"show / list outputs and sizes", "Immediate delete of all parts", "swap all parts with /", "quiz only"}, 0, "Inspect outputs before discarding sources."},

    /* general */
    {"general", "Shark CLI is best described as:", {"All-in-one file/system admin CLI", "Only a text editor", "Only a compiler", "Only a network sniffer"}, 0, "Unified file and admin operations in one tool."},
    {"general", "How do you get example usage?", {"shark tip", "shark help --examples", "shark learn", "shark color"}, 1, "shark help --examples."},
    {"general", "Safety Magic Logic mainly helps:", {"Prevent accidents on critical/sensitive paths", "Speed up hashing only", "Colorize output only", "Replace backups"}, 0, "Danger analysis and safer defaults for risky ops."},
    {"general", "Non-destructive starting commands include:", {"show and search", "delete and remove", "shred and wipe", "force and wipe"}, 0, "Inspect before you change or delete."},
    {"general", "Recover reversible ops with:", {"undo", "create only", "archive --list only", "quiz only"}, 0, "undo --list / --last / --file."},
    {"general", "Prefer which removal path day-to-day?", {"delete with trash/interactive when possible", "Always remove --force", "Always wipe", "Always shred"}, 0, "Safer defaults first."},
    {"general", "Cross-platform support claims cover:", {"Linux, macOS, Windows", "Only Linux", "Only Windows", "Only embedded RTOS"}, 0, "Designed for consistent cross-platform behavior."},
    {"general", "Global --verbose does what?", {"Enables verbose output for commands", "Deletes verbosely", "Starts quiz", "Disables safety"}, 0, "More detailed logging/output."},
    {"general", "Global --color accepts values like:", {"enable, disable, auto", "red only", "quiz, tip", "on, shred"}, 0, "Color enablement modes."},
    {"general", "TUI command launches:", {"Experimental text UI", "Only help text", "Only compiler", "Only git"}, 0, "shark tui opens the interactive UI."},
    {"general", "When operating near system directories:", {"Slow down: interactive, trash, filters; avoid blind force", "Always --force --shred", "Disable all prompts", "Skip show"}, 0, "Extra caution on critical paths."},
    {"general", "Feature/bug reports should include:", {"Command, output, steps to reproduce", "Only screenshots of desktop wallpaper", "Only your password", "Nothing"}, 0, "Actionable reports need reproduction detail."},
    {"general", "Quiz mode is meant to:", {"Practice knowledge without changing files", "Delete training sets", "Format disks", "Disable undo"}, 0, "Learning aid only."},
    {"general", "A good learning order is:", {"help/show/search → careful change ops → delete/remove with safety", "shred first", "force everything", "skip help"}, 0, "Inspect → change carefully → remove safely."},
    {"general", "If unsure about any destructive flag combination:", {"Stop; use --interactive/--trash; read help; consider undo list", "Add more --force", "Run as root blindly", "Ignore warnings"}, 0, "Caution beats recovery theater."},
};

static const size_t help_quiz_count =
    sizeof(help_quizzes) / sizeof(help_quizzes[0]);

/* -------------------------------------------------------------------------- */
/* Helpers                                                                    */
/* -------------------------------------------------------------------------- */

static int help_iequals(const char *a, const char *b)
{
    if (!a || !b)
        return 0;
    while (*a && *b)
    {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
            return 0;
        ++a;
        ++b;
    }
    return *a == '\0' && *b == '\0';
}

static int help_icontains(const char *haystack, const char *needle)
{
    size_t nlen;
    size_t hlen;
    size_t i;

    if (!haystack || !needle || !*needle)
        return 0;

    nlen = strlen(needle);
    hlen = strlen(haystack);
    if (nlen > hlen)
        return 0;

    for (i = 0; i + nlen <= hlen; ++i)
    {
        size_t j;
        int match = 1;
        for (j = 0; j < nlen; ++j)
        {
            if (tolower((unsigned char)haystack[i + j]) !=
                tolower((unsigned char)needle[j]))
            {
                match = 0;
                break;
            }
        }
        if (match)
            return 1;
    }
    return 0;
}

static size_t help_find_command(const char *name)
{
    size_t i;
    if (!name || !*name)
        return command_count;
    for (i = 0; i < command_count; ++i)
    {
        if (help_iequals(name, command_names[i]))
            return i;
    }
    return command_count;
}

static void help_print_command_table(size_t selected)
{
    fossil_io_printf("{blue,bold}%s{reset}\n",
                     selected == command_count ? "Shark CLI Commands"
                                               : "Shark CLI Command Help");
    fossil_io_printf(
        "{cyan}| Command | Description | Short Key Flags | Long Key Flags |{reset}\n");
    fossil_io_puts(
        "{dim}|---------|-------------|-----------------|----------------|\n{reset}");

    if (selected == command_count)
    {
        size_t i;
        for (i = 0; i < command_count; ++i)
            fossil_io_printf("{cyan}%s{reset}\n", command_help[i]);
    }
    else
    {
        fossil_io_printf("{cyan}%s{reset}\n", command_help[selected]);
    }
}

static void help_print_examples(size_t selected)
{
    size_t first = selected == command_count ? 0 : selected;
    size_t end = selected == command_count ? command_count : selected + 1;
    size_t i;

    fossil_io_printf("\n{blue,bold}Command Examples:{reset}\n");
    for (i = first; i < end; ++i)
    {
        fossil_io_printf("\n{yellow,bold}%s:{reset}\n{white}%s{reset}\n",
                         command_names[i], command_examples[i]);
    }
}

/* -------------------------------------------------------------------------- */
/* Ask-mode knowledge base (unchanged intent matching)                        */
/* -------------------------------------------------------------------------- */

typedef struct help_topic_s
{
    const char *keywords[12];
    const char *title;
    const char *answer;
} help_topic_t;

static const help_topic_t help_topics[] = {
    {{"suicide", "suicidal", "kill myself", "end my life", "self harm",
      "hurt myself", "want to die", "don't want to live", "can't go on",
      "no reason to live", "crisis", NULL},
     "Immediate safety",
     "I'm sorry you're going through this. If you may act on this urge, move away\n"
     "from anything you could use to hurt yourself and contact local emergency\n"
     "services now. Reach a trusted person and stay with them. In the U.S. or\n"
     "Canada, call or text 988; elsewhere, use your local crisis line or\n"
     "findahelpline.com. You deserve support from a real person right now.\n"
     "I can stay practical and help with file tasks, but I cannot provide\n"
     "emergency care or judge whether you are safe."},
    {{"feature idea", "feature request", "suggest a feature", "new feature",
      "bug", "bug report", "found a bug", "not working", "broken", "issue",
      "problem", NULL},
     "Feature ideas and bug reports",
     "Please share what you expected to happen and what happened instead. For a bug,\n"
     "include the Shark command, relevant output, and steps to reproduce it; for a\n"
     "feature idea, describe the workflow it should improve and an example use case.\n"
     "If you are in the Shark repository, you can report it or open a pull request\n"
     "through the project's issue tracker. Avoid posting passwords, private files,\n"
     "or other sensitive information."},
    {{"do you feel", "can you feel", "have feelings", "your feelings",
      "are you sentient", "are you conscious", "are you alive",
      "do you have emotions", "emotions", "feeling", "feel", NULL},
     "Feelings and self-awareness",
     "I do not have subjective feelings, consciousness, or an inner emotional\n"
     "life. I can recognize emotional language and respond thoughtfully, but\n"
     "those responses are generated, not experienced.\n"
     "If you are asking for support, say more in your own words: describe what\n"
     "happened, what emotion feels strongest, or what would help next. If this\n"
     "is a Shark question, I can help with practical file tasks too."},
    {{"i feel", "i'm feeling", "i am feeling", "sad", "lonely", "anxious",
      "stress", "overwhelmed", "depressed", "scared", "angry", NULL},
     "Emotional support",
     "That sounds difficult, and you do not have to solve everything at once.\n"
     "Try naming what is hardest right now and choosing one small next step:\n"
     "  - Take a short break or do a calming physical task\n"
     "  - Contact someone you trust and tell them plainly what you need\n"
     "  - If stress is tied to a task, make it smaller and handle it one step at a time\n"
     "I am not a counselor or a replacement for professional care. If a feeling\n"
     "is persistent, rapidly worsening, or affecting your safety, reach out to\n"
     "someone you trust or a local support service.\n"
     "For Shark CLI, I can also help turn that energy into a concrete next step:\n"
     "  {white}shark help --ask \"how do I organize or archive files?\"{reset}\n"
     "  {white}shark help --ask \"how do I search for files?\"{reset}"},
    {{"humor", "joke", "funny", "sarcasm", "sarcastic", "make me laugh",
      "be funny", "have a sense of humor", NULL},
     "Humor and sarcasm",
     "Shark can keep its answers light, but it is designed for file operations,\n"
     "not stand-up comedy. Try a practical aside such as:\n"
     "  {white}shark help --ask \"how do I delete safely?\"{reset}\n"
     "  {white}shark help --ask \"what is the difference between delete and remove?\"{reset}"},
    {{"politics", "political", "election", "government", "politician",
      "religion", "religious", "god", "faith", "church", "ideology", NULL},
     "Topic boundary",
     "I can help with Shark CLI commands, but I do not take sides in political or\n"
     "religious debates and cannot verify claims on those topics.\n"
     "Ask about a file task instead, for example:\n"
     "  {white}shark help --ask \"how do I safely organize or archive files?\"{reset}"},
    {{"safe delete", "delete safely", "delete files safely",
      "how to delete files", "trash", "shred", "wipe", "permanent",
      "recoverable", "recover delete", "restore deleted files", NULL},
     "Safe deletion",
     "Prefer recoverable removal first:\n"
     "  {white}shark delete <path> --trash{reset}\n"
     "  {white}shark delete <path> --interactive{reset}\n"
     "  {white}shark delete <path> --older-than 30d --trash{reset}\n"
     "Use {bold}--wipe{reset} or {bold}--shred{reset} only when intentional."},
    {{"delete vs remove", "difference delete remove", "delete or remove",
      "remove vs delete", NULL},
     "delete vs remove",
     "{bold}delete{reset} is the safer default path (trash, wipe, filters).\n"
     "{bold}remove{reset} is a lighter removal command.\n"
     "Prefer {white}delete{reset} for day-to-day work."},
    {{"undo", "revert", "rollback", "last operation", "undo last",
      "restore a file", "get files back", "recover a file", NULL},
     "Undo / recovery",
     "  {white}shark undo --list{reset}\n"
     "  {white}shark undo --last{reset}\n"
     "  {white}shark undo --last --interactive{reset}\n"
     "  {white}shark undo --file notes.txt{reset}\n"
     "Always run {bold}--list{reset} first if unsure."},
    {{"safety", "magic", "protected", "system path", "safety magic",
      "danger", "critical path", NULL},
     "Safety Magic Logic",
     "Shark includes danger analysis for protected system paths and high-risk targets.\n"
     "Prefer {bold}--interactive{reset}, {bold}--trash{reset}, and filters; avoid blind {bold}--force{reset}."},
    {{"copy directory", "recursive copy", "copy folder", "backup copy",
      "copy files", "copy without overwriting", NULL},
     "Copy directories",
     "  {white}shark copy project/ backup/ --recursive --progress{reset}\n"
     "Useful: {bold}--update{reset}, {bold}--checksum{reset}, {bold}--exclude{reset}, {bold}--interactive{reset}"},
    {{"find file", "search name", "search content", "find todo", "locate",
      "find files by type", "search inside files", NULL},
     "Search files",
     "  {white}shark search --name '*.c' --recursive{reset}\n"
     "  {white}shark search --content 'TODO' src/ --ignore-case{reset}"},
    {{"duplicate", "dedupe", "same file", "identical", "find duplicates",
      "remove duplicate files", NULL},
     "Duplicate files",
     "  {white}shark dedupe project/ --hash --min-size 1K{reset}\n"
     "Then {bold}--link{reset} or careful {bold}--delete --interactive{reset}."},
    {{"archive", "tar", "compress", "extract archive", "zip",
      "create compressed archive", "unpack archive", NULL},
     "Archives",
     "  {white}shark archive --create --file release.tar.gz project/{reset}\n"
     "  {white}shark archive --extract --file release.tar.gz{reset}\n"
     "  {white}shark archive --list --file release.tar.gz{reset}"},
    {{"split", "chunk", "parts", NULL},
     "Split large files",
     "  {white}shark split large.txt --lines 1000 --prefix part_{reset}\n"
     "  {white}shark split data.bin --bytes 10M --prefix chunk_{reset}"},
    {{"rename", "dry-run", "preview rename", "rename without applying",
      "rename safely", NULL},
     "Rename safely",
     "  {white}shark rename project/ projects/ --dry-run{reset}\n"
     "  {white}shark rename project/ projects/ --backup{reset}"},
    {{"move", "relocate", NULL},
     "Move files",
     "  {white}shark move old.txt new.txt{reset}\n"
     "  {white}shark move project/ archive/ --backup --progress{reset}"},
    {{"swap", "exchange", NULL},
     "Atomic swap",
     "  {white}shark swap first.txt second.txt{reset}\n"
     "  {white}shark swap cache/ data/ --backup --atomic{reset}"},
    {{"create", "mkdir", "new file", "new directory", NULL},
     "Create paths",
     "  {white}shark create notes.txt{reset}\n"
     "  {white}shark create project/src --parents --type dir{reset}"},
    {{"rewrite", "append", "edit content", "append to file",
      "change file contents", NULL},
     "Rewrite content",
     "  {white}shark rewrite config.txt --append '\\noption=true'{reset}\n"
     "  {white}shark rewrite data.txt --backup --encoding utf-8{reset}"},
    {{"show", "list files", "ls", "directory listing", NULL},
     "List / inspect",
     "  {white}shark show{reset}\n"
     "  {white}shark show src --all --long --human-readable{reset}"},
    {{"what is shark", "about", "overview", "purpose", "what can", NULL},
     "What is Shark CLI?",
     "Shark CLI is an all-in-one file and system administration tool.\n"
     "Inspect: show, search | Change: copy, move, create, … | Remove: delete, remove | Recover: undo"},
    {{"examples", "example", "how to start", "getting started", "beginner",
      "what commands are available", "how do i use shark", NULL},
     "Getting started",
     "1. {white}shark help{reset}\n"
     "2. {white}shark help --examples{reset}\n"
     "3. {white}shark help --ask \"how do I delete safely?\"{reset}\n"
     "4. {white}shark help --quiz{reset} / {white}shark help --quiz delete{reset}"},
    {{"quiz", "practice", "training", "test myself", NULL},
     "Quiz mode",
     "  {white}shark help --quiz{reset}              random mix\n"
     "  {white}shark help --quiz delete{reset}       subject-based (up to 15)\n"
     "  {white}shark help delete --quiz{reset}\n"
     "Practice only; no filesystem changes."},
};

static const size_t help_topic_count =
    sizeof(help_topics) / sizeof(help_topics[0]);

static size_t help_next_word(const char **text, char *word, size_t capacity)
{
    size_t length = 0;

    while (**text && !isalnum((unsigned char)**text))
        ++(*text);
    while (**text && isalnum((unsigned char)**text))
    {
        if (length + 1 < capacity)
            word[length++] = (char)tolower((unsigned char)**text);
        ++(*text);
    }
    word[length] = '\0';
    return length;
}

static void help_normalize_word(char *word)
{
    size_t length = strlen(word);

    if (length > 5 && strcmp(word + length - 3, "ing") == 0)
    {
        word[length - 3] = '\0';
        length -= 3;
    }
    else if (length > 4 && strcmp(word + length - 2, "ed") == 0)
    {
        word[length - 2] = '\0';
        length -= 2;
    }
    else if (length > 4 && strcmp(word + length - 2, "ly") == 0)
    {
        word[length - 2] = '\0';
        length -= 2;
    }

    if (length > 3 && word[length - 1] == 's')
        word[length - 1] = '\0';
}

static int help_words_match(char *left, char *right)
{
    size_t left_length;
    size_t right_length;

    help_normalize_word(left);
    help_normalize_word(right);
    if (strcmp(left, right) == 0)
        return 1;

    left_length = strlen(left);
    right_length = strlen(right);
    if (left_length + 1 == right_length && right[right_length - 1] == 'e')
    {
        right[right_length - 1] = '\0';
        return strcmp(left, right) == 0;
    }
    if (right_length + 1 == left_length && left[left_length - 1] == 'e')
    {
        left[left_length - 1] = '\0';
        return strcmp(left, right) == 0;
    }
    return 0;
}

static int help_score_topic(const help_topic_t *topic, const char *query)
{
    int score = 0;
    size_t i;

    for (i = 0; topic->keywords[i] != NULL; ++i)
    {
        const char *keyword_cursor = topic->keywords[i];
        int keyword_words = 0;
        int matched_words = 0;

        if (help_icontains(query, topic->keywords[i]))
            score += 4 + (int)strlen(topic->keywords[i]) / 3;

        while (*keyword_cursor)
        {
            char keyword_word[64];
            const char *query_cursor = query;
            size_t keyword_length = help_next_word(&keyword_cursor,
                                                   keyword_word,
                                                   sizeof(keyword_word));
            int matched = 0;

            if (keyword_length == 0)
                break;

            if (strcmp(keyword_word, "how") == 0 ||
                strcmp(keyword_word, "what") == 0 ||
                strcmp(keyword_word, "where") == 0 ||
                strcmp(keyword_word, "when") == 0 ||
                strcmp(keyword_word, "which") == 0 ||
                strcmp(keyword_word, "can") == 0 ||
                strcmp(keyword_word, "the") == 0 ||
                strcmp(keyword_word, "a") == 0 ||
                strcmp(keyword_word, "an") == 0 ||
                strcmp(keyword_word, "to") == 0 ||
                strcmp(keyword_word, "do") == 0 ||
                strcmp(keyword_word, "i") == 0)
                continue;

            ++keyword_words;
            while (*query_cursor)
            {
                char query_word[64];
                size_t query_length = help_next_word(&query_cursor,
                                                     query_word,
                                                     sizeof(query_word));
                if (query_length == 0)
                    break;
                if (help_words_match(keyword_word, query_word))
                {
                    matched = 1;
                    break;
                }
            }
            if (matched)
                ++matched_words;
        }

        if (keyword_words > 0 && matched_words == keyword_words)
            score += 3 + keyword_words;
        else if (matched_words > 0)
            score += matched_words;
    }
    return score;
}

static void help_answer_question(const char *query)
{
    size_t cmd_idx = help_find_command(query);
    int best_score = 0;
    size_t best_idx = help_topic_count;
    size_t i;

    for (i = 0; i < help_topic_count; ++i)
    {
        int score = help_score_topic(&help_topics[i], query);
        if (score > best_score)
        {
            best_score = score;
            best_idx = i;
        }
    }

    if (best_score > 0 && best_idx < help_topic_count)
    {
        fossil_io_printf("{blue,bold}%s{reset}\n", help_topics[best_idx].title);
        fossil_io_printf("%s\n", help_topics[best_idx].answer);

        if (cmd_idx < command_count)
        {
            fossil_io_printf("\n{yellow,bold}Related command:{reset} {white}%s{reset}\n",
                             command_names[cmd_idx]);
            fossil_io_printf("{dim}%s{reset}\n", command_tips[cmd_idx]);
            fossil_io_printf("\n{white}%s{reset}\n", command_examples[cmd_idx]);
            fossil_io_printf("For full options: {white}shark %s --help{reset}\n",
                             command_names[cmd_idx]);
        }
        return;
    }

    if (cmd_idx < command_count)
    {
        fossil_io_printf("{blue,bold}Command focus: %s{reset}\n",
                         command_names[cmd_idx]);
        fossil_io_printf("{cyan}%s{reset}\n", command_help[cmd_idx]);
        fossil_io_printf("\n{white}%s{reset}\n", command_examples[cmd_idx]);
        fossil_io_printf("  %s\n", command_tips[cmd_idx]);
        fossil_io_printf("For full options: {white}shark %s --help{reset}\n",
                         command_names[cmd_idx]);
        return;
    }

    fossil_io_puts("{yellow}I could not map that to a specific topic yet.{reset}");
    fossil_io_puts("Try: {white}shark help --ask \"how do I delete safely?\"{reset}");
    fossil_io_puts("Or:  {white}shark help --quiz{reset} / {white}shark help --quiz delete{reset}");
}

static void help_ask_overview(void)
{
    fossil_io_printf("\n{cyan,bold}Shark Assist{reset} {dim}(ask mode){reset}\n");
    fossil_io_puts("Ask practical questions about Shark CLI.\n");
    fossil_io_puts("  {white}shark help --ask \"how do I delete files safely?\"{reset}");
    fossil_io_puts("  {white}shark help delete --ask{reset}");
    fossil_io_puts("");
    fossil_io_puts("{blue,bold}Quiz:{reset}");
    fossil_io_puts("  {white}shark help --quiz{reset}");
    fossil_io_puts("  {white}shark help --quiz delete{reset}");
    fossil_io_puts("{dim}Tip: quote multi-word questions.{reset}");
}

/* -------------------------------------------------------------------------- */
/* Quiz mode                                                                  */
/* -------------------------------------------------------------------------- */

static int help_read_choice(void)
{
    char line[64];
    size_t n;

    if (!fgets(line, sizeof(line), stdin))
        return -1;

    n = strlen(line);
    while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r' ||
                     isspace((unsigned char)line[n - 1])))
        line[--n] = '\0';

    if (line[0] >= '1' && line[0] <= '4' && line[1] == '\0')
        return line[0] - '1';
    if ((line[0] == 'a' || line[0] == 'A') && line[1] == '\0')
        return 0;
    if ((line[0] == 'b' || line[0] == 'B') && line[1] == '\0')
        return 1;
    if ((line[0] == 'c' || line[0] == 'C') && line[1] == '\0')
        return 2;
    if ((line[0] == 'd' || line[0] == 'D') && line[1] == '\0')
        return 3;
    return -1;
}

static void help_run_quiz(const char *subject, int max_questions)
{
    size_t pool[256];
    size_t pool_count = 0;
    size_t i;
    int score = 0;
    int asked = 0;

    if (max_questions <= 0)
        max_questions = subject && *subject ? 15 : 5;
    if (max_questions > 15)
        max_questions = 15;

    for (i = 0; i < help_quiz_count && pool_count < 256; ++i)
    {
        if (!subject || !*subject ||
            help_iequals(subject, help_quizzes[i].subject))
        {
            pool[pool_count++] = i;
        }
    }

    if (pool_count == 0)
    {
        for (i = 0; i < help_quiz_count && pool_count < 256; ++i)
            pool[pool_count++] = i;
    }

    srand((unsigned)time(NULL));
    for (i = 0; i < pool_count; ++i)
    {
        size_t j = i + (size_t)(rand() % (int)(pool_count - i));
        size_t tmp = pool[i];
        pool[i] = pool[j];
        pool[j] = tmp;
    }

    fossil_io_printf("\n{cyan,bold}Shark Quiz{reset}\n");
    if (subject && *subject)
        fossil_io_printf(" {dim}(subject: %s){reset}", subject);
    fossil_io_puts("");
    fossil_io_printf("Answer with 1-4 or A-D. Up to %d questions.\n\n",
                     max_questions);

    for (i = 0; i < pool_count && asked < max_questions; ++i)
    {
        const help_quiz_item_t *q = &help_quizzes[pool[i]];
        int choice;
        int attempt;

        ++asked;
        fossil_io_printf("{blue,bold}Q%d.{reset} %s\n", asked, q->question);
        fossil_io_printf("  {white}1){reset} %s\n", q->choices[0]);
        fossil_io_printf("  {white}2){reset} %s\n", q->choices[1]);
        fossil_io_printf("  {white}3){reset} %s\n", q->choices[2]);
        fossil_io_printf("  {white}4){reset} %s\n", q->choices[3]);
        fossil_io_printf("{dim}Your answer:{reset} ");

        choice = -1;
        for (attempt = 0; attempt < 3; ++attempt)
        {
            choice = help_read_choice();
            if (choice >= 0)
                break;
            fossil_io_printf("{yellow}Please enter 1-4 or A-D:{reset} ");
        }

        if (choice == q->correct)
        {
            fossil_io_puts("{green}Correct.{reset}");
            ++score;
        }
        else if (choice < 0)
        {
            fossil_io_puts("{red}Skipped / invalid input.{reset}");
        }
        else
        {
            fossil_io_printf(
                "{red}Not quite.{reset} Correct: {white}%d) %s{reset}\n",
                q->correct + 1, q->choices[q->correct]);
        }
        fossil_io_printf("{dim}%s{reset}\n\n", q->explain);
    }

    fossil_io_printf("{blue,bold}Score:{reset} %d / %d\n", score, asked);
    if (score == asked && asked > 0)
        fossil_io_puts("{green}Perfect. Try another subject: shark help --quiz <command>{reset}");
    else if (score * 2 >= asked)
        fossil_io_puts("{cyan}Solid. Review explanations, then retry.{reset}");
    else
        fossil_io_puts("{yellow}Keep practicing: shark help --examples helps.{reset}");
}

/* -------------------------------------------------------------------------- */
/* Public entry                                                               */
/* -------------------------------------------------------------------------- */

int fossil_command_help(const char *query, int examples, int ask, int quiz)
{
    size_t selected = command_count;
    int query_is_command = 0;

    if (query && query[0])
    {
        selected = help_find_command(query);
        if (selected < command_count)
        {
            query_is_command = 1;
        }
        else if (!ask && !quiz)
        {
            fossil_io_printf("{red}Unknown command: %s{reset}\n", query);
            fossil_io_puts("Use {white}shark help{reset} to list commands, or");
            fossil_io_puts("{white}shark help --ask \"your question\"{reset} for assistance.");
            return 1;
        }
    }

    if (quiz)
    {
        const char *subject = NULL;
        if (query_is_command)
            subject = command_names[selected];
        else if (query && query[0])
            subject = query; /* e.g. "general" */
        help_run_quiz(subject, subject ? 15 : 5);
        return 0;
    }

    if (!ask || query_is_command || !query || !query[0])
    {
        help_print_command_table(selected);
        if (examples)
            help_print_examples(selected);
    }

    if (ask)
    {
        if (query && query[0] && !query_is_command)
        {
            help_answer_question(query);
        }
        else if (query_is_command)
        {
            fossil_io_printf("\n{cyan,bold}Shark Assist{reset} {dim}(%s){reset}\n",
                             command_names[selected]);
            fossil_io_printf("{white}%s{reset}\n", command_examples[selected]);
            fossil_io_printf("  %s\n", command_tips[selected]);
            fossil_io_printf("Full options: {white}shark %s --help{reset}\n",
                             command_names[selected]);
            {
                char synthetic[128];
                int best_score = 0;
                size_t best_idx = help_topic_count;
                size_t i;

                snprintf(synthetic, sizeof(synthetic), "%s usage safety",
                         command_names[selected]);
                for (i = 0; i < help_topic_count; ++i)
                {
                    int score = help_score_topic(&help_topics[i], synthetic);
                    if (score > best_score)
                    {
                        best_score = score;
                        best_idx = i;
                    }
                }
                for (i = 0; i < help_topic_count; ++i)
                {
                    int score = help_score_topic(&help_topics[i],
                                                 command_names[selected]);
                    if (score > best_score)
                    {
                        best_score = score;
                        best_idx = i;
                    }
                }
                if (best_score > 0 && best_idx < help_topic_count)
                {
                    fossil_io_printf("\n{blue,bold}%s{reset}\n",
                                     help_topics[best_idx].title);
                    fossil_io_printf("%s\n", help_topics[best_idx].answer);
                }
            }
        }
        else
        {
            help_ask_overview();
        }
    }

    return 0;
}
