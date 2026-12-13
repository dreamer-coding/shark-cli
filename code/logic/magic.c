/**
 * -----------------------------------------------------------------------------
 * Project: Fossil Logic
 *
 * This file is part of the Fossil Logic project, which aims to develop
 * high-performance, cross-platform applications and libraries. The code
 * contained herein is licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License. You may obtain
 * a copy of the License at:
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See the
 * License for the specific language governing permissions and limitations
 * under the License.
 *
 * Author: Michael Gene Brockus (Dreamer)
 * Date: 04/05/2014
 *
 * Copyright (C) 2014-2025 Fossil Logic. All rights reserved.
 * -----------------------------------------------------------------------------
 */
#include "fossil/code/magic.h"
#include <limits.h>

/* Remove enum redefining PATH_MAX, rely on limits.h definition */

#define DP(i, j) dp[(i) * (len2 + 1) + (j)]

/* ==========================================================================
 * Static Helpers (internal)
 * ========================================================================== */

static int fossil_it_magic_is_code_file(const char *path)
{
    const char *ext = strrchr(path, '.');
    if (!cnotnull(ext))
        return 0;

    static const char *code_exts[] = {
        ".c", ".h", ".cpp", ".hpp", ".cc", ".cxx", ".hxx", ".hh",
        ".py", ".pyw", ".ipynb", ".pyc", ".pyo", ".pyd",
        ".java", ".class", ".jar", ".jad", ".jmod",
        ".cs", ".vb", ".fs",
        ".go", ".mod", ".sum",
        ".rs", ".rlib", ".toml",
        ".js", ".jsx", ".mjs", ".cjs",
        ".ts", ".tsx",
        ".php", ".phtml", ".php3", ".php4", ".php5", ".phps",
        ".rb", ".erb", ".rake", ".gemspec",
        ".pl", ".pm", ".pod", ".t",
        ".swift",
        ".kt", ".kts",
        ".scala", ".sc",
        ".sh", ".bash", ".zsh", ".csh", ".tcsh", ".ksh",
        ".bat", ".cmd", ".ps1", ".psm1",
        ".lua",
        ".sql", ".sqlite", ".db",
        ".html", ".htm", ".xhtml",
        ".css", ".scss", ".less",
        ".xml", ".xsd", ".xslt",
        ".json", ".yaml", ".yml",
        ".dart",
        ".groovy", ".gradle",
        ".r", ".R", ".Rmd",
        ".m", ".mm",
        ".asm", ".s", ".S",
        ".v", ".vh", ".sv", ".vhd", ".vhdl",
        ".coffee",
        ".clj", ".cljs", ".cljc", ".edn",
        ".hs", ".lhs", ".ghc",
        ".ml", ".mli", ".ocaml",
        ".ada", ".adb", ".ads",
        ".for", ".f90", ".f95", ".f03", ".f08", ".f", ".f77",
        ".pro", ".pl", ".tcl",
        ".tex", ".sty", ".cls",
        ".nim",
        ".cr",
        ".ex", ".exs",
        ".elm",
        ".erl", ".hrl",
        ".lisp", ".el", ".scm", ".cl", ".lsp",
        ".pas", ".pp", ".p",
        ".d",
        ".vala",
        ".vbs",
        ".awk",
        ".ps",
        ".raku", ".pl6", ".pm6",
        ".sol",
        ".cmake",
        ".build", ".options",
        ".dockerfile",
        ".ini", ".conf", ".cfg",
        ".toml",
        ".tsx",
        ".sln", ".vcxproj", ".csproj",
        ".xcodeproj", ".xcworkspace",
        ".bazel", ".bzl", "BUILD", "WORKSPACE",
        ".ninja",
        ".gitignore", ".gitattributes", ".editorconfig", ".env"};
    static const int32_t code_exts_count = (int32_t)(sizeof(code_exts) / sizeof(code_exts[0]));

    for (int32_t i = 0; i < code_exts_count; i++)
    {
        if (fossil_io_cstring_case_compare(ext, code_exts[i]) == 0)
            return 1;
    }

    static const char *special_names[] = {
        "Makefile", "CMakeLists.txt", "Dockerfile", "BUILD", "WORKSPACE", "SConstruct", "Rakefile", "Gemfile", "meson.build"};
    const char *base = strrchr(path, '/');
    base = cnotnull(base) ? base + 1 : path;
    for (int32_t i = 0; i < (int32_t)(sizeof(special_names) / sizeof(special_names[0])); i++)
    {
        if (fossil_io_cstring_compare(base, special_names[i]) == 0)
            return 1;
    }
    return 0;
}

static int fossil_it_magic_contains_git(const char *path)
{
    fossil_io_filesys_obj_t entries[32];
    size_t count = 0;
    if (fossil_io_filesys_dir_list(path, entries, 32, &count) != 0)
        return 0;

    for (size_t i = 0; i < count; ++i)
    {
        const fossil_io_filesys_obj_t *ent = &entries[i];
        if (fossil_io_cstring_equals(ent->path, ".git") && ent->type == FOSSIL_FILESYS_TYPE_DIR)
            return 1;
        if (fossil_io_cstring_equals(ent->path, ".gitignore") &&
            (ent->type == FOSSIL_FILESYS_TYPE_FILE || ent->type == FOSSIL_FILESYS_TYPE_LINK))
            return 1;
    }
    return 0;
}

static int fossil_it_magic_contains_secret(const char *path)
{
    static const char *secret_files[] = {
        ".env", "secret.key", "id_rsa", "id_dsa", "id_ed25519", "id_ecdsa",
        "private.pem", "private.key", "server.key", "client.key", "jwt.key",
        "credentials.json", "credentials.yml", "config.yml", "config.yaml",
        "secrets.yml", "secrets.yaml", "passwords.txt", "password.txt",
        "passwd", "shadow", "auth.json", "auth.yaml", "auth.yml",
        "api_key.txt", "api_keys.txt", "apikey.txt", "apikeys.txt",
        "token.txt", "tokens.txt", "access_token.txt", "refresh_token.txt",
        "vault.json", "vault.yml", "vault.yaml", "db_password.txt",
        "db_secrets.txt", "db_credentials.txt", "ssh_config", "pgpass",
        ".docker_secret", ".aws/credentials", ".npmrc", ".netrc",
        ".gcp_secret.json", ".azure_secret.json", ".git-credentials",
        ".pypirc", ".gem/credentials", "firebase.json", "firebase.key",
        "service-account.json", "service_account.json", "client_secret.json",
        "client_secrets.json", "google_api_key.txt", "azure_api_key.txt",
        "aws_secret_access_key.txt", "aws_access_key_id.txt"};
    static const int32_t secret_count = (int32_t)(sizeof(secret_files) / sizeof(secret_files[0]));
    char candidate[FOSSIL_FILESYS_MAX_PATH];

    for (int32_t i = 0; i < secret_count; i++)
    {
        // Compose candidate path using io_filesys_ API
        int rc = fossil_io_filesys_abspath(path, candidate, sizeof(candidate));
        if (rc != 0)
            continue;
        size_t len = strlen(candidate);
        if (len + 1 + strlen(secret_files[i]) < sizeof(candidate))
        {
            if (candidate[len - 1] != '/' && candidate[len - 1] != '\\')
                strncat(candidate, "/", sizeof(candidate) - strlen(candidate) - 1);
            strncat(candidate, secret_files[i], sizeof(candidate) - strlen(candidate) - 1);
            fossil_io_filesys_obj_t obj;
            if (fossil_io_filesys_stat(candidate, &obj) == 0 && obj.type == FOSSIL_FILESYS_TYPE_FILE)
                return 1;
            // Remove appended secret file for next iteration
            candidate[len] = '\0';
        }
    }

    fossil_io_filesys_obj_t entries[32];
    size_t count = 0;
    if (fossil_io_filesys_dir_list(path, entries, 32, &count) != 0)
        return 0;

    for (size_t i = 0; i < count; ++i)
    {
        const char *name = entries[i].path;
        // Only check the basename, not the full path
        char basename[FOSSIL_FILESYS_MAX_PATH];
        if (fossil_io_filesys_basename(name, basename, sizeof(basename)) == 0)
        {
            if (fossil_io_cstring_icontains(basename, "password") ||
                fossil_io_cstring_icontains(basename, "secret"))
                return 1;
        }
    }
    return 0;
}

/* Treat OS and boot locations as protected so callers can veto destructive actions. */
static int fossil_it_magic_is_protected_system_path(const char *path)
{
    if (!cnotnull(path))
        return 1; /* Fail closed when the target cannot be identified. */

    char normalized[FOSSIL_FILESYS_MAX_PATH];
    if (fossil_io_filesys_abspath(path, normalized, sizeof(normalized)) != 0)
        return 1; /* An unresolved target must not be considered safe. */

    for (size_t i = 0; normalized[i]; ++i)
    {
        if (normalized[i] == '\\')
            normalized[i] = '/';
        normalized[i] = (char)tolower((unsigned char)normalized[i]);
    }

    static const char *protected_prefixes[] = {
        "/boot", "/etc", "/bin", "/sbin", "/lib", "/lib32", "/lib64",
        "/usr", "/var", "/root", "/dev", "/proc", "/sys", "/run",
        "/system", "/library", "/private/etc", "/private/var", "/opt",
        "/efi", "/system volume information"};
    for (size_t i = 0; i < sizeof(protected_prefixes) / sizeof(protected_prefixes[0]); ++i)
    {
        size_t length = strlen(protected_prefixes[i]);
        if (strncmp(normalized, protected_prefixes[i], length) == 0 &&
            (normalized[length] == '\0' || normalized[length] == '/'))
            return 1;
    }

    /* Protect standard Windows installations on any drive letter. */
    if (isalpha((unsigned char)normalized[0]) && normalized[1] == ':' && normalized[2] == '/')
    {
        const char *windows_path = normalized + 3;
        static const char *windows_prefixes[] = {
            "windows", "program files", "program files (x86)", "programdata"};
        for (size_t i = 0; i < sizeof(windows_prefixes) / sizeof(windows_prefixes[0]); ++i)
        {
            size_t length = strlen(windows_prefixes[i]);
            if (strncmp(windows_path, windows_prefixes[i], length) == 0 &&
                (windows_path[length] == '\0' || windows_path[length] == '/'))
                return 1;
        }
    }

    const char *base = strrchr(normalized, '/');
    base = cnotnull(base) ? base + 1 : normalized;
    static const char *boot_files[] = {
        "bootmgr", "bootnxt", "ntldr", "boot.ini", "bcd", "winload.exe",
        "winload.efi", "ntoskrnl.exe", "hal.dll", "grub.cfg"};
    for (size_t i = 0; i < sizeof(boot_files) / sizeof(boot_files[0]); ++i)
    {
        if (fossil_io_cstring_equals(base, boot_files[i]))
            return 1;
    }
    return 0;
}

/* ==========================================================================
 * Similarity Utilities
 * ========================================================================== */

// Advanced Jaccard index: token-based, case-insensitive, ignores punctuation
int fossil_it_magic_jaccard_index(const char *s1, const char *s2)
{
    if (!cnotnull(s1) || !cnotnull(s2))
        return 0;

    char tokens1[32][32], tokens2[32][32];
    int32_t count1 = 0, count2 = 0;

    const char *p = s1;
    while (*p && count1 < 32)
    {
        while (*p && !isalnum((unsigned char)*p))
            p++;
        int32_t i = 0;
        while (*p && isalnum((unsigned char)*p) && i < 31)
            tokens1[count1][i++] = tolower((unsigned char)*p++);
        if (i)
        {
            tokens1[count1][i] = 0;
            count1++;
        }
    }
    p = s2;
    while (*p && count2 < 32)
    {
        while (*p && !isalnum((unsigned char)*p))
            p++;
        int32_t i = 0;
        while (*p && isalnum((unsigned char)*p) && i < 31)
            tokens2[count2][i++] = tolower((unsigned char)*p++);
        if (i)
        {
            tokens2[count2][i] = 0;
            count2++;
        }
    }

    int32_t match = 0;
    int32_t used[32] = {0};
    for (int32_t i = 0; i < count1; i++)
    {
        for (int32_t j = 0; j < count2; j++)
        {
            if (!used[j] && fossil_io_cstring_compare(tokens1[i], tokens2[j]) == 0)
            {
                match++;
                used[j] = 1;
                break;
            }
        }
    }
    int32_t total = count1 + count2 - match;
    return total ? (100 * match / total) : 0;
}

// Advanced Levenshtein: case-insensitive, transpositions (Damerau-Levenshtein)
int fossil_it_magic_levenshtein_distance(const char *s1, const char *s2)
{
    if (!cnotnull(s1) || !cnotnull(s2))
        return INT_MAX;
    int32_t len1 = (int32_t)strlen(s1), len2 = (int32_t)strlen(s2);

    int32_t *dp = (int32_t *)fossil_sys_memory_calloc((size_t)(len1 + 2) * (size_t)(len2 + 2), sizeof(int32_t));
    if (!cnotnull(dp))
        return INT_MAX;

    for (int32_t j = 0; j <= len2; j++)
        dp[(0) * (len2 + 2) + (j)] = j;

    for (int32_t i = 1; i <= len1; i++)
    {
        for (int32_t j = 1; j <= len2; j++)
        {
            int32_t cost = (tolower((unsigned char)s1[i - 1]) == tolower((unsigned char)s2[j - 1])) ? 0 : 1;
            int32_t del = DP(i - 1, j) + 1;
            int32_t ins = DP(i, j - 1) + 1;
            int32_t sub = DP(i - 1, j - 1) + cost;
            int32_t min = del < ins ? del : ins;
            min = (min < sub) ? min : sub;
            DP(i, j) = min;

            if (i > 1 && j > 1 &&
                tolower((unsigned char)s1[i - 1]) == tolower((unsigned char)s2[j - 2]) &&
                tolower((unsigned char)s1[i - 2]) == tolower((unsigned char)s2[j - 1]))
            {
                DP(i, j) = DP(i, j) < (DP(i - 2, j - 2) + cost) ? DP(i, j) : (DP(i - 2, j - 2) + cost);
            }
        }
    }

    int32_t result = DP(len1, len2);
    fossil_sys_memory_free(dp);
#undef DP
    return result;
}

float fossil_it_magic_similarity(const char *a, const char *b)
{
    if (!cnotnull(a) || !cnotnull(b))
        return 0.0f;
    int32_t len_a = (int32_t)strlen(a), len_b = (int32_t)strlen(b);
    if (len_a == 0 && len_b == 0)
        return 1.0f;

    int32_t dist = fossil_it_magic_levenshtein_distance(a, b);
    int32_t max_len = len_a > len_b ? len_a : len_b;
    float sim = 1.0f - ((float)dist / (float)max_len);

    int32_t jaccard = fossil_it_magic_jaccard_index(a, b);
    sim += jaccard / 200.0f;

    if (fossil_io_cstring_case_starts_with(a, b))
        sim += 0.10f;
    if (len_a <= len_b &&
        fossil_io_cstring_case_ends_with(b, a))
        sim += 0.07f;

    if (sim > 1.0f)
        sim = 1.0f;
    if (sim < 0.0f)
        sim = 0.0f;
    return sim;
}

/* ==========================================================================
 * Command Suggestion
 * ========================================================================== */

const char *fossil_it_magic_suggest_command(
    const char *input,
    const char **commands,
    int32_t num_commands,
    fossil_ti_reason_t *out_reason)
{
    if (!cnotnull(input) || !cnotnull(commands) || num_commands <= 0)
        return NULL;

    const char *best_match = NULL;
    float best_score = 0.0f;
    int32_t best_distance = INT_MAX;
    int32_t best_jaccard = 0;
    int32_t best_prefix = 0;
    int32_t best_suffix = 0;
    int32_t best_case_insensitive = 0;

    for (int32_t i = 0; i < num_commands; i++)
    {
        if (!cnotnull(commands[i]))
            continue;

        int32_t distance = fossil_it_magic_levenshtein_distance(input, commands[i]);
        int32_t jaccard = fossil_it_magic_jaccard_index(input, commands[i]);
        int32_t prefix = fossil_io_cstring_starts_with(input, commands[i]);
        int32_t suffix = (strlen(input) <= strlen(commands[i]) &&
                          fossil_io_cstring_case_ends_with(commands[i], input))
                             ? 1
                             : 0;
        int32_t case_insensitive = fossil_io_cstring_iequals(input, commands[i]);
        int32_t exact = fossil_io_cstring_equals(input, commands[i]);

        float sim = fossil_it_magic_similarity(input, commands[i]);
        float score = sim;

        if (prefix)
            score += 0.15f;
        if (suffix)
            score += 0.10f;
        if (case_insensitive)
            score += 0.05f;
        if (exact)
            score += 0.20f;
        score += jaccard / 200.0f;
        if (score > 1.0f)
            score = 1.0f;
        if (score < 0.0f)
            score = 0.0f;

        if (exact ||
            score > best_score ||
            (score == best_score && distance < best_distance) ||
            (score == best_score && distance == best_distance && prefix > best_prefix))
        {
            best_match = commands[i];
            best_score = score;
            best_distance = distance;
            best_jaccard = jaccard;
            best_prefix = prefix;
            best_suffix = suffix;
            best_case_insensitive = case_insensitive;
        }
    }

    if (!cnotnull(best_match))
        return NULL;

    if (cnotnull(out_reason))
    {
        out_reason->input = input;
        out_reason->suggested = best_match;
        out_reason->edit_distance = best_distance;
        out_reason->confidence_score = best_score;
        out_reason->jaccard_index = best_jaccard;
        out_reason->prefix_match = best_prefix;
        out_reason->suffix_match = best_suffix;
        out_reason->case_insensitive = best_case_insensitive;
        out_reason->reason = (best_score >= 0.99f) ? "Exact match" : (best_score >= 0.95f)    ? "Strong semantic match"
                                                                 : (best_score >= 0.90f)      ? "Strong semantic and token match"
                                                                 : (best_score >= 0.85f)      ? "High semantic and token similarity"
                                                                 : (best_score >= 0.80f)      ? "Good semantic similarity"
                                                                 : (best_score >= 0.75f)      ? "Moderate semantic similarity"
                                                                 : (best_score >= 0.70f)      ? "Close semantic match"
                                                                 : best_prefix && best_suffix ? "Prefix and suffix match"
                                                                 : best_prefix                ? "Prefix match"
                                                                 : best_suffix                ? "Suffix match"
                                                                 : best_case_insensitive      ? "Case-insensitive match"
                                                                 : (best_jaccard >= 50)       ? "Token overlap match"
                                                                                              : "Low confidence match";
    }

    return (best_score >= 0.7f) ? best_match : NULL;
}

/* ==========================================================================
 * Path Auto-Correction
 * ========================================================================== */

void fossil_it_magic_path_suggest(
    const char *bad_path,
    const char *base_dir,
    fossil_ti_path_suggestion_set_t *out)
{
    out->count = 0;
    fossil_io_filesys_obj_t entries[64];
    size_t entry_count = 0;
    if (fossil_io_filesys_dir_list(base_dir, entries, 64, &entry_count) != 0)
        return;

    struct
    {
        char name[FOSSIL_FILESYS_MAX_PATH];
        float score;
        int exists;
    } candidates[32];

    float best_score = 0.0f;
    int32_t idx = 0;

    for (size_t i = 0; i < entry_count && idx < 32; ++i)
    {
        const char *entry_name = entries[i].path;
        char basename[FOSSIL_FILESYS_MAX_PATH];
        if (fossil_io_filesys_basename(entry_name, basename, sizeof(basename)) != 0)
            continue;
        if (!strcmp(basename, ".") || !strcmp(basename, ".."))
            continue;

        float score = fossil_it_magic_similarity(bad_path, basename);

        if (fossil_io_cstring_case_starts_with(bad_path, basename))
            score += 0.10f;
        if (strlen(bad_path) <= strlen(basename) &&
            fossil_io_cstring_case_ends_with(basename, bad_path))
            score += 0.07f;

        if (score < 0.18f)
            continue;

        // Compose candidate path
        char candidate_path[FOSSIL_FILESYS_MAX_PATH];
        size_t base_len = strlen(base_dir);
        if (base_len > 0 && (base_dir[base_len - 1] == '/' || base_dir[base_len - 1] == '\\'))
        {
            int n = snprintf(candidate_path, sizeof(candidate_path), "%s%s", base_dir, basename);
            if (n < 0 || (size_t)n >= sizeof(candidate_path))
            {
                candidate_path[sizeof(candidate_path) - 1] = cterm;
            }
        }
        else
        {
            int n = snprintf(candidate_path, sizeof(candidate_path), "%s/%s", base_dir, basename);
            if (n < 0 || (size_t)n >= sizeof(candidate_path))
            {
                candidate_path[sizeof(candidate_path) - 1] = cterm;
            }
        }

        strncpy(candidates[idx].name, candidate_path, sizeof(candidates[idx].name) - 1);
        candidates[idx].name[sizeof(candidates[idx].name) - 1] = cterm;

        candidates[idx].exists = (fossil_io_filesys_exists(candidate_path) > 0);
        candidates[idx].score = score;
        if (score > best_score)
        {
            best_score = score;
        }
        idx++;
    }

    // Sort by score descending
    for (int32_t i = 0; i < idx - 1; i++)
    {
        for (int32_t j = i + 1; j < idx; j++)
        {
            if (candidates[j].score > candidates[i].score)
            {
                struct
                {
                    char name[FOSSIL_FILESYS_MAX_PATH];
                    float score;
                    int exists;
                } tmp;
                memcpy(&tmp, &candidates[i], sizeof(tmp));
                memcpy(&candidates[i], &candidates[j], sizeof(tmp));
                memcpy(&candidates[j], &tmp, sizeof(tmp));
            }
        }
    }
    for (int32_t i = 0; i < idx; i++)
    {
        strncpy(out->list[out->count].candidate_path, candidates[i].name, sizeof(out->list[out->count].candidate_path) - 1);
        out->list[out->count].candidate_path[sizeof(out->list[out->count].candidate_path) - 1] = cterm;
        out->list[out->count].similarity_score = candidates[i].score;
        out->list[out->count].exists = candidates[i].exists;
        out->count++;
    }
}

void fossil_it_magic_autorecovery_token(
    const char *token,
    const char *candidates[],
    int32_t candidate_count,
    fossil_ti_autorecovery_t *out)
{
    float best_score = 0.0f;
    int32_t best_idx = -1;
    float second_best_score = 0.0f;
    int32_t second_best_idx = -1;

    for (int32_t i = 0; i < candidate_count; i++)
    {
        float score = fossil_it_magic_similarity(token, candidates[i]);
        if (fossil_io_cstring_case_starts_with(token, candidates[i]))
            score += 0.10f;
        if (strlen(token) <= strlen(candidates[i]) &&
            fossil_io_cstring_case_ends_with(candidates[i], token))
            score += 0.07f;

        if (score > best_score)
        {
            second_best_score = best_score;
            second_best_idx = best_idx;
            best_score = score;
            best_idx = i;
        }
        else if (score > second_best_score)
        {
            second_best_score = score;
            second_best_idx = i;
        }
    }

    // Use safe string copy for all output fields
    char *orig = fossil_io_cstring_copy_safe(token, sizeof(out->original_token) - 1);
    strncpy(out->original_token, orig ? orig : "", sizeof(out->original_token) - 1);
    out->original_token[sizeof(out->original_token) - 1] = cterm;
    if (orig)
        fossil_io_cstring_free_safe(&orig);

    if (best_idx >= 0)
    {
        char *best = fossil_io_cstring_copy_safe(candidates[best_idx], sizeof(out->first_best_token) - 1);
        strncpy(out->first_best_token, best ? best : "", sizeof(out->first_best_token) - 1);
        out->first_best_token[sizeof(out->first_best_token) - 1] = cterm;
        if (best)
            fossil_io_cstring_free_safe(&best);

        out->first_best_confidence = best_score;

        char *rec = fossil_io_cstring_copy_safe(candidates[best_idx], sizeof(out->recovered_token) - 1);
        strncpy(out->recovered_token, rec ? rec : "", sizeof(out->recovered_token) - 1);
        out->recovered_token[sizeof(out->recovered_token) - 1] = cterm;
        if (rec)
            fossil_io_cstring_free_safe(&rec);

        out->confidence = best_score;
        out->applied = (best_score > 0.80f);

        if (second_best_idx >= 0)
        {
            char *second = fossil_io_cstring_copy_safe(candidates[second_best_idx], sizeof(out->second_best_token) - 1);
            strncpy(out->second_best_token, second ? second : "", sizeof(out->second_best_token) - 1);
            out->second_best_token[sizeof(out->second_best_token) - 1] = cterm;
            if (second)
                fossil_io_cstring_free_safe(&second);

            out->second_best_confidence = second_best_score;
        }
        else
        {
            out->second_best_token[0] = cterm;
            out->second_best_confidence = 0.0f;
        }
    }
    else
    {
        out->first_best_token[0] = cterm;
        out->first_best_confidence = 0.0f;
        out->recovered_token[0] = cterm;
        out->confidence = 0.0f;
        out->applied = 0;
        out->second_best_token[0] = cterm;
        out->second_best_confidence = 0.0f;
    }
}

/* ==========================================================================
 * Danger Detection
 * ========================================================================== */

void fossil_it_magic_danger_analyze(
    const char *path,
    fossil_ti_danger_item_t *out)
{
    fossil_sys_memory_zero(out, sizeof(*out));
    // Use safe copy for target_path
    char *safe_path = fossil_io_cstring_copy_safe(path, sizeof(out->target_path) - 1);
    strncpy(out->target_path, safe_path ? safe_path : "", sizeof(out->target_path) - 1);
    out->target_path[sizeof(out->target_path) - 1] = cterm;
    if (safe_path)
        fossil_io_cstring_free_safe(&safe_path);

    fossil_io_filesys_obj_t obj;
    int stat_ok = (fossil_io_filesys_stat(path, &obj) == 0);

    out->is_directory = (stat_ok && obj.type == FOSSIL_FILESYS_TYPE_DIR);
    out->is_symlink = (stat_ok && obj.type == FOSSIL_FILESYS_TYPE_LINK);

    if (stat_ok)
    {
        out->writable = obj.perms.write;
        out->world_writable = (obj.mode & 0002) != 0;
    }
    else
    {
        out->writable = 0;
        out->world_writable = 0;
    }

    // Code/secrets detection
    out->contains_code = out->is_directory ? fossil_it_magic_contains_git(path) : fossil_it_magic_is_code_file(path);
    out->contains_secrets = out->is_directory ? fossil_it_magic_contains_secret(path) : 0;

    // Size
    uint64_t sz = 0;
    if (stat_ok)
    {
        sz = (uint64_t)obj.size;
    }
    out->large_size = (sz > 10 * 1024 * 1024);

    // Suspicious extension
    static const char *danger_exts[] = {".exe", ".dll", ".bin", ".sh", ".bat", ".cmd", ".scr", ".pif", ".com", ".js", ".vbs", ".elf"};
    out->suspicious_extension = 0;
    if (stat_ok && obj.type == FOSSIL_FILESYS_TYPE_FILE)
    {
        char ext[32] = {0};
        if (fossil_io_filesys_extension(path, ext, sizeof(ext)) == 0 && ext[0])
        {
            for (int32_t i = 0; i < (int32_t)(sizeof(danger_exts) / sizeof(danger_exts[0])); i++)
            {
                if (fossil_io_cstring_case_compare(ext, danger_exts[i]) == 0)
                {
                    out->suspicious_extension = 1;
                    break;
                }
            }
        }
    }

    // Recently modified
    out->recently_modified = 0;
    uint64_t mod_time = 0;
    if (stat_ok)
        mod_time = (uint64_t)obj.modified_at;
    uint64_t now = (uint64_t)time(NULL);
    if (mod_time && now && (now > mod_time) && ((now - mod_time) < 24 * 3600))
        out->recently_modified = 1;

    // Contains suspicious files (use directory listing)
    out->contains_suspicious_files = 0;
    if (out->is_directory)
    {
        fossil_io_filesys_obj_t entries[32];
        size_t count = 0;
        if (fossil_io_filesys_dir_list(path, entries, 32, &count) == 0)
        {
            for (size_t i = 0; i < count; ++i)
            {
                if (entries[i].type == FOSSIL_FILESYS_TYPE_FILE)
                {
                    char ext[32] = {0};
                    if (fossil_io_filesys_extension(entries[i].path, ext, sizeof(ext)) == 0 && ext[0])
                    {
                        for (int32_t j = 0; j < (int32_t)(sizeof(danger_exts) / sizeof(danger_exts[0])); j++)
                        {
                            if (fossil_io_cstring_case_compare(ext, danger_exts[j]) == 0)
                            {
                                out->contains_suspicious_files = 1;
                                break;
                            }
                        }
                    }
                }
                if (out->contains_suspicious_files)
                    break;
            }
        }
    }

    int32_t score = 0;
    if (out->contains_code)
        score += 3;
    if (out->contains_secrets)
        score += 5;
    if (out->large_size)
        score += 2;
    if (out->world_writable)
        score += 2;
    if (out->is_symlink)
        score += 1;
    if (out->suspicious_extension)
        score += 2;
    if (out->recently_modified)
        score += 1;
    if (out->contains_suspicious_files)
        score += 2;

    /* A critical level makes danger reports recommend blocking destructive use. */
    if (fossil_it_magic_is_protected_system_path(path))
        score = 8;

    if (score >= 8)
        out->level = FOSSIL_TI_DANGER_CRITICAL;
    else if (score >= 5)
        out->level = FOSSIL_TI_DANGER_HIGH;
    else if (score >= 3)
        out->level = FOSSIL_TI_DANGER_MEDIUM;
    else if (score >= 1)
        out->level = FOSSIL_TI_DANGER_LOW;
    else
        out->level = FOSSIL_TI_DANGER_NONE;
}

void fossil_it_magic_danger_report(
    const char *paths[],
    int32_t path_count,
    fossil_ti_danger_report_t *report)
{
    fossil_sys_memory_zero(report, sizeof(*report));
    fossil_ti_danger_level_t maxLevel = FOSSIL_TI_DANGER_NONE;
    int32_t total_score = 0;

    for (int32_t i = 0; i < path_count && i < 8; i++)
    {
        fossil_it_magic_danger_analyze(paths[i], &report->items[i]);
        report->item_count++;
        if (report->items[i].level > maxLevel)
            maxLevel = report->items[i].level;
        switch (report->items[i].level)
        {
        case FOSSIL_TI_DANGER_CRITICAL:
            total_score += 8;
            break;
        case FOSSIL_TI_DANGER_HIGH:
            total_score += 5;
            break;
        case FOSSIL_TI_DANGER_MEDIUM:
            total_score += 3;
            break;
        case FOSSIL_TI_DANGER_LOW:
            total_score += 1;
            break;
        default:
            break;
        }
    }

    report->overall_level = maxLevel;
    report->warning_required = (maxLevel >= FOSSIL_TI_DANGER_MEDIUM || total_score >= 10);
    report->block_recommended = (maxLevel >= FOSSIL_TI_DANGER_CRITICAL || total_score >= 16);
}
