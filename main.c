#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <ctype.h>
#ifdef _WIN32
    #include <windows.h>
    #include <direct.h>
    #define PATH_SEPARATOR "\\"
    #define EXECUTE_COMMAND "start "
    #define EXECUTE_EXT ".exe"
    #define libfile "dll"
#else
    #include <dirent.h>
    #include <sys/stat.h>
    #include <unistd.h>
    #include <limits.h>
    #define PATH_SEPARATOR "/"
    #define EXECUTE_COMMAND ""
    #define EXECUTE_EXT ""
    #define libfile "a"
#endif


char* get_current_dir() {
#ifdef _WIN32
    DWORD size = GetCurrentDirectory(0, NULL); // Get required buffer size
    if (size == 0) return NULL;

    char* buffer = (char*)malloc(size);
    if (!buffer) return NULL;

    if (GetCurrentDirectory(size, buffer)) {
        return buffer;
    } else {
        free(buffer);
        return NULL;
    }
#else
    char* buffer = (char*)malloc(PATH_MAX);
    if (!buffer) return NULL;

    if (getcwd(buffer, PATH_MAX)) {
        return buffer;
    } else {
        free(buffer);
        return NULL;
    }
#endif
}

char **get_file_list(const char *folder, int *count) {
    char **file_list = NULL;
    int capacity = 10;
    *count = 0;
    file_list = malloc(capacity * sizeof(char *));

#ifdef _WIN32
    char search_path[MAX_PATH];
    snprintf(search_path, sizeof(search_path), "%s\\*", folder);

    WIN32_FIND_DATA fd;
    HANDLE hFind = FindFirstFile(search_path, &fd);
    if (hFind == INVALID_HANDLE_VALUE) return NULL;

    do {
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
            if (*count >= capacity) {
                capacity *= 2;
                file_list = realloc(file_list, capacity * sizeof(char *));
            }
            char *full_path = malloc(MAX_PATH);
            snprintf(full_path, MAX_PATH, "%s\\%s", folder, fd.cFileName);
            file_list[*count] = full_path;
            (*count)++;
        }
    } while (FindNextFile(hFind, &fd));
    FindClose(hFind);

#else
    DIR *dir = opendir(folder);
    if (!dir) return NULL;

    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_type == DT_REG) {
            if (*count >= capacity) {
                capacity *= 2;
                file_list = realloc(file_list, capacity * sizeof(char *));
            }
            char *full_path = malloc(strlen(folder) + strlen(entry->d_name) + 2);
            sprintf(full_path, "%s/%s", folder, entry->d_name);
            file_list[*count] = full_path;
            (*count)++;
        }
    }
    closedir(dir);
#endif

    return file_list;
}

char *get_absolute_path(const char *relative_path) {
#ifdef _WIN32
    char temp[MAX_PATH];
    DWORD length = GetFullPathNameA(relative_path, MAX_PATH, temp, NULL);
    if (length == 0 || length >= MAX_PATH) {
        return NULL;
    }

    char *resolved = malloc(length + 1);
    if (!resolved) return NULL;
    strcpy(resolved, temp);
    return resolved;
#else
    char temp[PATH_MAX];
    if (realpath(relative_path, temp)) {
        char *resolved = malloc(strlen(temp) + 1);
        if (!resolved) return NULL;
        strcpy(resolved, temp);
        return resolved;
    } else {
        // Fallback: construct manually if file doesn't exist
        char cwd[PATH_MAX];
        if (!getcwd(cwd, sizeof(cwd))) return NULL;

        size_t needed = strlen(cwd) + 1 + strlen(relative_path) + 1;
        char *resolved = malloc(needed);
        if (!resolved) return NULL;

        snprintf(resolved, needed, "%s/%s", cwd, relative_path);
        return resolved;
    }
#endif
}

static const char base64_table[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+-";

// Base64 decoding table
static const unsigned char base64_reverse_table[256] = {
    ['A'] =  0, ['B'] =  1, ['C'] =  2, ['D'] =  3, ['E'] =  4, ['F'] =  5, ['G'] =  6, ['H'] =  7,
    ['I'] =  8, ['J'] =  9, ['K'] = 10, ['L'] = 11, ['M'] = 12, ['N'] = 13, ['O'] = 14, ['P'] = 15,
    ['Q'] = 16, ['R'] = 17, ['S'] = 18, ['T'] = 19, ['U'] = 20, ['V'] = 21, ['W'] = 22, ['X'] = 23,
    ['Y'] = 24, ['Z'] = 25, ['a'] = 26, ['b'] = 27, ['c'] = 28, ['d'] = 29, ['e'] = 30, ['f'] = 31,
    ['g'] = 32, ['h'] = 33, ['i'] = 34, ['j'] = 35, ['k'] = 36, ['l'] = 37, ['m'] = 38, ['n'] = 39,
    ['o'] = 40, ['p'] = 41, ['q'] = 42, ['r'] = 43, ['s'] = 44, ['t'] = 45, ['u'] = 46, ['v'] = 47,
    ['w'] = 48, ['x'] = 49, ['y'] = 50, ['z'] = 51, ['0'] = 52, ['1'] = 53, ['2'] = 54, ['3'] = 55,
    ['4'] = 56, ['5'] = 57, ['6'] = 58, ['7'] = 59, ['8'] = 60, ['9'] = 61, ['+'] = 62, ['-'] = 63
};

char *base64_encode(const unsigned char *data, size_t input_length, size_t *output_length) {
    *output_length = 4 * ((input_length + 2) / 3);
    char *encoded = malloc(*output_length + 1);
    if (!encoded) return NULL;

    for (size_t i = 0, j = 0; i < input_length;) {
        uint32_t a = i < input_length ? data[i++] : 0;
        uint32_t b = i < input_length ? data[i++] : 0;
        uint32_t c = i < input_length ? data[i++] : 0;

        uint32_t triple = (a << 16) | (b << 8) | c;

        encoded[j++] = base64_table[(triple >> 18) & 0x3F];
        encoded[j++] = base64_table[(triple >> 12) & 0x3F];
        encoded[j++] = base64_table[(triple >> 6) & 0x3F];
        encoded[j++] = base64_table[triple & 0x3F];
    }

    for (size_t i = 0; i < (3 - input_length % 3) % 3; i++)
        encoded[*output_length - 1 - i] = '=';

    encoded[*output_length] = '\0';
    return encoded;
}

unsigned char *base64_decode(const char *data, size_t input_length, size_t *output_length) {
    if (input_length % 4 != 0) return NULL;

    *output_length = input_length / 4 * 3;
    if (data[input_length - 1] == '=') (*output_length)--;
    if (data[input_length - 2] == '=') (*output_length)--;

    unsigned char *decoded = malloc(*output_length);
    if (!decoded) return NULL;

    for (size_t i = 0, j = 0; i < input_length;) {
        uint32_t a = base64_reverse_table[(unsigned char)data[i++]];
        uint32_t b = base64_reverse_table[(unsigned char)data[i++]];
        uint32_t c = base64_reverse_table[(unsigned char)data[i++]];
        uint32_t d = base64_reverse_table[(unsigned char)data[i++]];

        uint32_t triple = (a << 18) | (b << 12) | (c << 6) | d;

        if (j < *output_length) decoded[j++] = (triple >> 16) & 0xFF;
        if (j < *output_length) decoded[j++] = (triple >> 8) & 0xFF;
        if (j < *output_length) decoded[j++] = triple & 0xFF;
    }

    return decoded;
}

char *decode_base64_file(const char *filepath) {
    FILE *fp = fopen(filepath, "r");
    if (!fp) {
        perror("Failed to open file");
        return NULL;
    }

    fseek(fp, 0, SEEK_END);
    long filesize = ftell(fp);
    rewind(fp);

    char *content = malloc(filesize + 1);
    if (!content) {
        fclose(fp);
        return NULL;
    }

    size_t read = fread(content, 1, filesize, fp);
    fclose(fp);
    content[read] = '\0';

    size_t decoded_len;
    unsigned char *decoded = base64_decode(content, strlen(content), &decoded_len);
    free(content);

    if (!decoded) return NULL;

    char *text = malloc(decoded_len + 1);
    if (!text) {
        free(decoded);
        return NULL;
    }

    memcpy(text, decoded, decoded_len);
    text[decoded_len] = '\0';

    free(decoded);
    return text;
}

char *encode_base64(const char *filepath, int write_to_file) {
    FILE *fp = fopen(filepath, "rb");
    if (!fp) {
        perror("Failed to open file for reading");
        return NULL;
    }

    fseek(fp, 0, SEEK_END);
    long filesize = ftell(fp);
    rewind(fp);

    unsigned char *content = malloc(filesize);
    if (!content) {
        perror("Memory allocation failed");
        fclose(fp);
        return NULL;
    }

    size_t read = fread(content, 1, filesize, fp);
    fclose(fp);

    size_t encoded_len;
    char *encoded = base64_encode(content, read, &encoded_len);
    free(content);

    if (!encoded) {
        fprintf(stderr, "Base64 encoding failed\n");
        return NULL;
    }

    if (write_to_file) {
        fp = fopen(filepath, "w");
        if (!fp) {
            perror("Failed to open file for writing");
            free(encoded);
            return NULL;
        }

        fwrite(encoded, 1, encoded_len, fp);
        fclose(fp);
    }

    return encoded;  // Caller still owns this memory and must free it
}

char *read_file(const char *filename) {
    FILE *fp = fopen(filename, "rb");  // Open in binary mode to preserve \n
    if (!fp) return NULL;

    // Seek to end to get file size
    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    rewind(fp);

    // Allocate buffer (+1 for null terminator)
    char *buffer = malloc(size + 1);
    if (!buffer) {
        fclose(fp);
        return NULL;
    }

    // Read file into buffer
    size_t read_size = fread(buffer, 1, size, fp);
    buffer[read_size] = '\0';  // Null-terminate

    fclose(fp);
    return buffer;
}

char *run_command(const char *cmd) {
    FILE *fp;
    char buffer[1024];
    size_t result_size = 1; // Start with space for null terminator
    char *result = malloc(result_size);
    if (!result) return NULL;
    result[0] = '\0';

    fp = popen(cmd, "r");
    if (fp == NULL) {
        free(result);
        return NULL;
    }

    while (fgets(buffer, sizeof(buffer), fp) != NULL) {
        size_t len = strlen(buffer);
        char *temp = realloc(result, result_size + len);
        if (!temp) {
            free(result);
            pclose(fp);
            return NULL;
        }
        result = temp;
        strcpy(result + result_size - 1, buffer);
        result_size += len;
    }

    pclose(fp);
    return result;
}

const char *get_file_extension(const char *filepath) {
    const char *dot = strrchr(filepath, '.');
    if (!dot || dot == filepath) {
        printf("No extension found %s\n", strrchr(filepath, '.'));
        return NULL;  // No extension found
    }
    return dot + 1;   // Skip the dot
}

char *get_filename_without_extension(const char *filepath) {
    const char *slash = strrchr(filepath, '/');  // For Unix-style paths
    const char *backslash = strrchr(filepath, '\\');  // For Windows-style paths
    const char *start = slash ? slash + 1 : (backslash ? backslash + 1 : filepath);

    const char *dot = strrchr(start, '.');
    size_t len = dot ? (size_t)(dot - start) : strlen(start);

    char *name = malloc(len + 1);
    if (!name) return NULL;

    strncpy(name, start, len);
    name[len] = '\0';
    return name;
}

char *trim_whitespace(char *str) {
    while (isspace((unsigned char)*str)) str++;  // Trim leading

    if (*str == '\0') return strdup("");  // Empty string

    char *end = str + strlen(str) - 1;
    while (end > str && isspace((unsigned char)*end)) end--;  // Trim trailing

    size_t len = end - str + 1;
    char *trimmed = malloc(len + 1);
    if (trimmed) {
        strncpy(trimmed, str, len);
        trimmed[len] = '\0';
    }
    return trimmed;
}

int create_element(char *name, char *values_name[], char *values[], int values_amount, char *file) {
    FILE *fp = fopen(file, "ab");
    if (!fp) {
        perror("Failed to open file");
        return 0;
    }

    size_t statement_len = strlen(name) + 4;  
    char *statement = malloc(statement_len);
    if (!statement) {
        fclose(fp);
        return 0;
    }

    snprintf(statement, statement_len, "%s {\n", name);
    fwrite(statement, 1, strlen(statement), fp);
    free(statement);

    for (int I = 0; I < values_amount; I++) {
        if (!values[I] || !values_name[I]) {
            fprintf(stderr, "Null pointer at index %d\n", I);
            fclose(fp);
            return 0;
        }

        size_t line_len = strlen(values[I]) + strlen(values_name[I]) + 4; 
        char *line = malloc(line_len);
        if (!line) {
            fclose(fp);
            return 0;
        }
        snprintf(line, line_len, "%s: %s\n", values_name[I], values[I]);
        if (!line) {
            perror("Memory allocation failed for line");
            fclose(fp);
            return 0;
        }
        fwrite(line, 1, strlen(line), fp);
        free(line);
    }


    fwrite("}\n", 1, 2, fp);
    fclose(fp);
    return 1;
}

int read_element(char *name, char ***value_name, char ***value, int *value_amount, char *file) {
    FILE *fp = fopen(file, "rb");
    if (!fp) {
        perror("Failed to open file");
        return 0;
    }

    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    rewind(fp);

    char *file_contents = malloc(size + 1);
    if (!file_contents) {
        perror("Memory allocation failed");
        fclose(fp);
        return 0;
    }

    fread(file_contents, 1, size, fp);
    file_contents[size] = '\0';
    fclose(fp);

    size_t header_len = strlen(name) + 3;
    char *element_header = malloc(header_len);
    if (!element_header) {
        perror("Memory allocation failed for header");
        free(file_contents);
        return 0;
    }
    snprintf(element_header, header_len, "%s {", name);

    char *start = strstr(file_contents, element_header);
    free(element_header);
    if (!start) {
        free(file_contents);
        return 0;
    }

    start = strchr(start, '{');
    if (!start) {
        free(file_contents);
        return 0;
    }

    // Match closing brace
    int brace_depth = 1;
    char *end = start + 1;
    while (*end && brace_depth > 0) {
        if (*end == '{') brace_depth++;
        else if (*end == '}') brace_depth--;
        end++;
    }
    if (brace_depth != 0) {
        free(file_contents);
        return 0;
    }

    // Trim trailing '}' and newlines
    size_t block_size = end - start - 1;
    while (block_size > 0 && (start[1 + block_size - 1] == '}' || start[1 + block_size - 1] == '\n' || start[1 + block_size - 1] == '\r')) {
        block_size--;
    }

    char *block = malloc(block_size + 1);
    if (!block) {
        perror("Memory allocation failed");
        free(file_contents);
        return 0;
    }
    memcpy(block, start + 1, block_size);
    block[block_size] = '\0';

    *value_name = NULL;
    *value = NULL;
    *value_amount = 0;

    char *line = strtok(block, "\n");
    int in_block = 0;
    char *key = NULL;
    char *value_buffer = NULL;

    while (line) {
        while (*line == ' ' || *line == '\t') line++;  // Trim leading whitespace

        if (!in_block) {
            char *colon = strchr(line, ':');
            if (colon) {
                *colon = '\0';
                key = trim_whitespace(line);
                char *val_start = colon + 1;
                while (*val_start == ' ' || *val_start == '\t') val_start++;

                if (strncmp(val_start, "+-", 2) == 0) {
                    in_block = 1;
                    value_buffer = strdup(val_start + 2);
                } else {
                    char *val = trim_whitespace(val_start);
                    if (!key || !val) {
                        perror("Memory allocation failed");
                        break;
                    }

                    char **new_names = realloc(*value_name, (*value_amount + 1) * sizeof(char *));
                    char **new_values = realloc(*value, (*value_amount + 1) * sizeof(char *));
                    if (!new_names || !new_values) {
                        perror("Memory allocation failed");
                        free(key);
                        free(val);
                        break;
                    }

                    *value_name = new_names;
                    *value = new_values;
                    (*value_name)[*value_amount] = key;
                    (*value)[*value_amount] = val;
                    (*value_amount)++;
                    key = NULL;
                }
            }
        } else {
            if (strncmp(line, "-+", 2) == 0) {
                in_block = 0;
                char *val = strdup(value_buffer);
                free(value_buffer);
                value_buffer = NULL;

                if (!key || !val) {
                    perror("Memory allocation failed");
                    break;
                }

                char **new_names = realloc(*value_name, (*value_amount + 1) * sizeof(char *));
                char **new_values = realloc(*value, (*value_amount + 1) * sizeof(char *));
                if (!new_names || !new_values) {
                    perror("Memory allocation failed");
                    free(key);
                    free(val);
                    break;
                }

                *value_name = new_names;
                *value = new_values;
                (*value_name)[*value_amount] = key;
                (*value)[*value_amount] = val;
                (*value_amount)++;
                key = NULL;
            } else {
                size_t old_len = value_buffer ? strlen(value_buffer) : 0;
                size_t add_len = strlen(line) + 2;
                value_buffer = realloc(value_buffer, old_len + add_len);
                strcat(value_buffer, "\n");
                strcat(value_buffer, line);
            }
        }

        line = strtok(NULL, "\n");
    }

    free(block);
    free(file_contents);
    return 1;
}


int read_element_from_string(char *name, char ***value_name, char ***value, int *value_amount, char *input) {

    // Build header string like "Info {"
    size_t header_len = strlen(name) + 3;
    char *element_header = malloc(header_len);
    if (!element_header) {
        perror("[ERROR] Memory allocation failed for header");
        return 0;
    }
    snprintf(element_header, header_len, "%s {", name);

    // Locate block start
    char *start = strstr(input, element_header);
    free(element_header);
    if (!start) {
        printf("[DEBUG] Element header not found.\n");
        return 0;
    }

    start = strchr(start, '{');
    if (!start) return 0;

    // Match closing brace
    int brace_depth = 1;
    char *end = start + 1;
    while (*end && brace_depth > 0) {
        if (*end == '{') brace_depth++;
        else if (*end == '}') brace_depth--;
        end++;
    }
    if (brace_depth != 0) {
        printf("[DEBUG] Unmatched braces in block.\n");
        return 0;
    }

    // Extract block content
    size_t block_size = end - start - 1;
    while (block_size > 0 && (start[1 + block_size - 1] == '}' || start[1 + block_size - 1] == '\n' || start[1 + block_size - 1] == '\r')) {
        block_size--;
    }
    char *block = malloc(block_size + 1);
    if (!block) {
        perror("[ERROR] Memory allocation failed for block");
        return 0;
    }
    memcpy(block, start + 1, block_size);
    block[block_size] = '\0';

    // Initialize output
    *value_name = NULL;
    *value = NULL;
    *value_amount = 0;

    char *line = strtok(block, "\n");
    int in_block = 0;
    char *key = NULL;
    char *value_buffer = NULL;

    while (line) {

        if (!in_block) {
            char *colon = strchr(line, ':');
            if (colon) {
                *colon = '\0';
                key = trim_whitespace(line);
                char *val_start = colon + 1;
                while (*val_start == ' ' || *val_start == '\t') val_start++;

                if (strncmp(val_start, "+-", 2) == 0) {
                    in_block = 1;
                    value_buffer = strdup(val_start + 2);
                } else {
                    char *val = trim_whitespace(val_start);
                    if (!key || !val) {
                        perror("Memory allocation failed");
                        break;
                    }
                    // Store pair
                    char **new_names = realloc(*value_name, (*value_amount + 1) * sizeof(char *));
                    char **new_values = realloc(*value, (*value_amount + 1) * sizeof(char *));
                    if (!new_names || !new_values || !key || !val) {
                        perror("[ERROR] Memory allocation failed during storage");
                        free(key);
                        free(val);
                        break;
                    }
                    *value_name = new_names;
                    *value = new_values;
                    (*value_name)[*value_amount] = key;
                    (*value)[*value_amount] = val;
                    (*value_amount)++;
                    key = NULL;
                }
            } else {
                printf("[DEBUG] No colon found in line, skipping.\n");
            }
        } else {
            if (strncmp(line, "-+", 2) == 0) {
                in_block = 0;
                char *val = strdup(value_buffer);
                free(value_buffer);
                value_buffer = NULL;

                // Store pair
                char **new_names = realloc(*value_name, (*value_amount + 1) * sizeof(char *));
                char **new_values = realloc(*value, (*value_amount + 1) * sizeof(char *));
                if (!new_names || !new_values || !key || !val) {
                    perror("[ERROR] Memory allocation failed during storage");
                    free(key);
                    free(val);
                    break;
                }
                *value_name = new_names;
                *value = new_values;
                (*value_name)[*value_amount] = key;
                (*value)[*value_amount] = val;
                (*value_amount)++;
                key = NULL;
            } else {
                size_t old_len = value_buffer ? strlen(value_buffer) : 0;
                size_t add_len = strlen(line) + 2;
                value_buffer = realloc(value_buffer, old_len + add_len);
                strcat(value_buffer, "\n");
                strcat(value_buffer, line);
            }
        }

        line = strtok(NULL, "\n");
    }

    free(block);
    return 1;
}

char **get_items_ordered_string(char *ordered_string, int *item_amount) {
    if (!ordered_string || !item_amount) return NULL;

    int count = 1;
    for (int i = 0; ordered_string[i] != '\0'; i++) {
        if (ordered_string[i] == ',') count++;
    }

    char **string_array = malloc((count + 1) * sizeof(char *));
    if (!string_array) return NULL;

    int start = 0, index = 0;
    int len = strlen(ordered_string);

    for (int i = 0; i <= len; i++) {
        if (ordered_string[i] == ',' || ordered_string[i] == '\0') {
            int word_len = i - start;
            char *word = malloc(word_len + 1);
            if (!word) {
                for (int j = 0; j < index; j++) free(string_array[j]);
                free(string_array);
                return NULL;
            }
            strncpy(word, &ordered_string[start], word_len);
            word[word_len] = '\0';
            string_array[index++] = word;
            start = i + 1;
        }
    }

    string_array[index] = NULL;
    *item_amount = count;
    return string_array;
}

char *strcat_alloc(const char *a, const char *b) {
    if (!a && !b) return NULL;
    if (!a) return strdup(b);
    if (!b) return strdup(a);

    size_t len_a = strlen(a);
    size_t len_b = strlen(b);
    char *result = malloc(len_a + len_b + 1); // +1 for null terminator

    if (!result) return NULL;

    strcpy(result, a);
    strcat(result, b);
    return result;
}

char *remove_library(const char *input, const char *lib_import_keyword, char **libraries, int lib_amount) {
    if (!input || !lib_import_keyword || !libraries || lib_amount <= 0) return NULL;

    char *copy = strdup(input);
    if (!copy) return NULL;

    char *result = calloc(strlen(copy) + 1, sizeof(char));
    if (!result) {
        free(copy);
        return NULL;
    }

    char format[64];
    snprintf(format, sizeof(format), "%s %%255s", lib_import_keyword);

    char *line = strtok(copy, "\n");
    while (line) {
        int skip = 0;

        if (strncmp(line, lib_import_keyword, strlen(lib_import_keyword)) == 0) {
            char macro[256];
            if (sscanf(line, format, macro) == 1) {
                size_t len = strlen(macro);
                if ((macro[0] == '<' && macro[len - 1] == '>') ||
                    (macro[0] == '"' && macro[len - 1] == '"')) {
                    macro[len - 1] = '\0';
                    memmove(macro, macro + 1, len - 1);
                }

                char *dot = strrchr(macro, '.');
                if (dot) *dot = '\0';

                for (int k = 0; macro[k]; k++) {
                    if (macro[k] == '-') macro[k] = '_';
                }

                for (int i = 0; i < lib_amount; i++) {
                    char lib[256];
                    strncpy(lib, libraries[i], sizeof(lib));
                    lib[sizeof(lib) - 1] = '\0';

                    for (int k = 0; lib[k]; k++) {
                        if (lib[k] == '-') lib[k] = '_';
                    }

                    if (strcmp(macro, lib) == 0) {
                        skip = 1;
                        break;
                    }
                }
            }
        }

        if (!skip) {
            strcat(result, line);
            strcat(result, "\n");
        }

        line = strtok(NULL, "\n");
    }

    free(copy);
    return result;
}

char *make_command(char *code) {
#ifdef _WIN32
    #define begin ""
    #define quote "\""
#else
    #define begin "\""
    #define quote "\\\""
#endif

    char *code_proc = strdup("");  

    code_proc = strcat_alloc(code_proc, "(echo ");
    code_proc = strcat_alloc(code_proc, begin);

    for (int I = 0; code[I] != '\0'; I++) {
        if (code[I] == '\n') {
            code_proc = strcat_alloc(code_proc, begin); 
            code_proc = strcat_alloc(code_proc, ") & (echo ");
            code_proc = strcat_alloc(code_proc, begin);  
        } else if (code[I] == 'n' & code[I - 1] == '\\') {
            code_proc = strcat_alloc(code_proc, "\\\\n");
        } else {
            char ch[2] = {code[I], '\0'};
            if (code[I] == '\"') {
                code_proc = strcat_alloc(code_proc, quote);  
            } else {
                code_proc = strcat_alloc(code_proc, ch);
            }
        }
    }

    code_proc = strcat_alloc(code_proc, begin);  // final closing quote
    code_proc = strcat_alloc(code_proc, ")");    // final closing echo

    return code_proc;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Usage: %s -e|-c <filepath>\n", argv[0]);
        return 1;
    }

    int flag_L = 0; int flag_K = 0; int flag_T = 0; int flag_C = 0; int file_num = 4;

    if (argv[2][0] == '-' && argv[2][1] == 'L') {
       flag_L = 1;
    } else if (argv[2][0] == '-' && argv[2][1] == 'K') { // expand
        flag_K = 1;
    } else if (argv[2][0] == '-' && argv[2][1] == 'T') {
        flag_T = 1;
    } else if (argv[2][0] == '-' && argv[2][1] == 'C') { 
        flag_C = 1;
    } else if (argv[2][0] != '-') {
        file_num = 3;
    } else {
        printf("Unknown option: %s\n", argv[2]);
    }
    // -B./c/tinycc
    char *cmd;
    char *mainfile;
    if (!mainfile) {
        fprintf(stderr, "Failed to decode base64 file\n");
        exit(1);
    }

    if (argv[1][0] == '-' && argv[1][1] == 'e') { // expand
       file_num = 2;
       mainfile = decode_base64_file(argv[file_num]);
       char **names;
       char **values;
       char *exe_name;
       char *cmd = strdup(""); 
       char *lang;
       char *libraries;
       
       int values_amount;

       if (read_element_from_string("Info", &names, &values, &values_amount, mainfile)) {
            for (int i = 0; i < values_amount; i++) {
                if (!names[i] || !values[i]) continue;
                if (strcmp(names[i], "Language") == 0) {
                    lang = strdup(values[i]);
                } else if (strcmp(names[i], "Name") == 0) {
                    exe_name = strdup(values[i]);
                } else if (strcmp(names[i], "Libraries") == 0) {
                    libraries = strdup(values[i]);
                }
            }
        } else {
            printf("Failed to parse element.\n");
        }

        if (!lang || !exe_name || !libraries) {
            printf("[ERROR] Name language or libraries is not set");
            return 1;
        }

        int lib_count;
        char **lib_names = get_items_ordered_string(libraries, &lib_count);

        if (strcmp(lang, "c") == 0) {
           if (read_element_from_string("Code", &names, &values, &values_amount, mainfile)) {
               for (int i = 0; i < values_amount; i++) {
                   if (strcmp(names[i], "Source_Code") == 0) {
                       cmd = strcat_alloc(cmd, values[i]);
                       cmd = strcat_alloc(cmd, "\n");
                   } else {
                       for (int j = 0; j < lib_count; j++) {
                           if (strcmp(names[i], lib_names[j]) == 0) {
                               cmd = strcat_alloc(cmd, values[i]);
                               cmd = strcat_alloc(cmd, "\n");
                               break;
                           }
                       }
                   }
               }

               cmd = remove_library(cmd, "#include", lib_names, lib_count);
           } else {
              printf("Failed to parse element.\n");
           }

           cmd = make_command(cmd);

           int cmd_bs_len = strlen(EXECUTE_COMMAND)
               + strlen(get_absolute_path("./c/tinycc/tcc"))
               + strlen(EXECUTE_EXT)
               + strlen(" -B")
               + strlen(get_absolute_path("./c/tinycc"));
            /* cmd = malloc(cmd_bs_len + strlen(exe_name) + strlen(cmd) + 16); //argv[3] = name */
            snprintf(cmd, cmd_bs_len + strlen(exe_name) + strlen(cmd) + 16, "(%s) | %s%s%s -B%s -o %s - ",
            cmd,
            EXECUTE_COMMAND,
            get_absolute_path("./c/tinycc/tcc"),
            EXECUTE_EXT,
            get_absolute_path("./c/tinycc"),
            exe_name
            );
            //printf("%s\n", cmd);
            printf("Tcc îs a bit buggy so I run it 3 times, if you see a number with nothing beside it, it worked\n1.\n");
            run_command(cmd);
            printf("2.\n");
            run_command(cmd);
            printf("3.\n");
            run_command(cmd);
        } else if (lang[0] == 'p' && lang[1] == 'y') {
           char *python_code = strdup(""); 
           if (read_element_from_string("Code", &names, &values, &values_amount, mainfile)) {
               for (int i = 0; i < values_amount; i++) {
                   if (strcmp(names[i], "Source_Code") == 0) {
                       python_code = strcat_alloc(python_code, values[i]);
                       python_code = strcat_alloc(python_code, "\n");
                   } else {
                       for (int j = 0; j < lib_count; j++) {
                           if (strcmp(names[i], lib_names[j]) == 0) {
                               python_code = strcat_alloc(python_code, values[i]);
                               python_code = strcat_alloc(python_code, "\n");
                               break;
                           }
                       }
                   }
               }
               //python_code = remove_library(python_code, "import", NULL, 0);
           } else {
              printf("Failed to parse element.\n");
           }

           size_t len = strlen(python_code);

           // Escape quotes and newlines
           char *escaped_code = malloc(strlen(python_code) * 4 + 1); 
           if (!escaped_code) {
               fprintf(stderr, "Memory allocation failed\n");
               return 1;
           }

           char *stage1 = malloc(strlen(python_code) * 2 + 1);
           char *dst1 = stage1;
           for (const char *src = python_code; *src; src++) {
               switch (*src) {
                   case '\\': *dst1 ++ = '\\'; *dst1++ = '\\'; break;
                   case '\"': *dst1++ = '\\'; *dst1++ = '\"'; break;
                   case '\n': *dst1 ++ = '\\'; *dst1++ = 'n'; break;
                   case '\r': *dst1 ++ = '\\'; *dst1++ = 'r'; break;
                   case '\t': *dst1 ++ = '\\'; *dst1++ = 't'; break;
                   default: *dst1++ = *src; break;
               }
           }
           *dst1 = '\0';

           char *dst2 = escaped_code;
           for (const char *src = stage1; *src; src++) {
               switch (*src) {
                   case '\\': *dst2++ = '\\'; *dst2++ = '\\'; break;
                   /* case '\"': *dst2++ = '\\'; *dst2++ = '\"'; break; */
                   case '\n': *dst2++ = '\\'; *dst2++ = 'n'; break;
                   case '\r': *dst2++ = '\\'; *dst2++ = 'r'; break;
                   case '\t': *dst2++ = '\\'; *dst2++ = 't'; break;
                   default: *dst2++ = *src; break;
               }
           }
           *dst2 = '\0';


           size_t buffer_size = strlen(escaped_code) + strlen(get_absolute_path("./Python/python")) + strlen(get_absolute_path("./Python/python/Lib")) + 1024;
           cmd = malloc(buffer_size);
           if (!cmd) {
               free(escaped_code);
               return 1;
           }

           snprintf(cmd, buffer_size,
               "echo '#include <Python.h>\\n"
               "int main() {\\n"
               "PyStatus status;\\n"
               "PyConfig config;\\n"
               "PyConfig_InitPythonConfig(&config);\\n"
               "config.program_name = Py_DecodeLocale(\"%s\", NULL);\\n"
               "config.executable = Py_DecodeLocale(\"%s\", NULL);\\n"
               "config.home = Py_DecodeLocale(\"%s\", NULL);\\n"
               "config.module_search_paths_set = 1;"
               "PyWideStringList_Append(&config.module_search_paths, Py_DecodeLocale(\"%s\", NULL));\\n"
               "PyWideStringList_Append(&config.module_search_paths, Py_DecodeLocale(\"%s\", NULL));\\n"
               "status = Py_InitializeFromConfig(&config);\\n"
               "if (PyStatus_Exception(status)) Py_ExitStatusException(status);\\n"
               "const char *code = \"%s\";\\n"
               "PyRun_SimpleString(code);\\n"
               "Py_Finalize();\\n"
               "PyConfig_Clear(&config);\\n"
               "return 0;\\n"
               "}'",
               exe_name,
               get_absolute_path("./Python/python/python.exe"),
               get_absolute_path("./Python/python"),
               get_absolute_path("./Python/python/Lib"),
               get_absolute_path("./Python/python/Lib/site-packages"),
               escaped_code);

           int cmd_bs_len = strlen(EXECUTE_COMMAND)
               + strlen(get_absolute_path("./c/tinycc/tcc"))
               + strlen(EXECUTE_EXT)
               + strlen(get_absolute_path("./c/tinycc"))
               + strlen(get_absolute_path("./Python/python/Include"))
               + ( strlen(get_absolute_path("./Python/python")) * 2)
               + 3;
            char *final_cmd = malloc(cmd_bs_len + strlen(exe_name) + strlen(cmd) + 128);
            if (!final_cmd) {
                printf("Memory allocation failed\n");
                free(cmd);
                return 1;
            }
            snprintf(final_cmd, cmd_bs_len + strlen(exe_name) + strlen(cmd) + 128,
                "( %s ) | %s%s%s -I%s -I%s -L%s -lpython3.15 -ldl -lm -lpthread -lutil -B%s -o %s - ",
                cmd,
                EXECUTE_COMMAND,
                get_absolute_path("./c/tinycc/tcc"),
                EXECUTE_EXT,
                get_absolute_path("./Python/python/Include"),
                get_absolute_path("./Python/python"),
                get_absolute_path("./Python/python"),
                get_absolute_path("./c/tinycc"),
                exe_name
            );

           printf("final_cmd = %s\n", final_cmd);
           run_command(final_cmd);

        } else {
            printf("Unkown language %s, I'm lazy to write this part\n", lang);
        }
    } else if (argv[1][0] == '-' && argv[1][1] == 'c') { // creates
       mainfile = malloc(strlen(argv[file_num]));
       mainfile = argv[file_num];
       const char *ext = get_file_extension(mainfile);
       char *cupfile = malloc(strlen(argv[file_num]) + 5);
       snprintf(cupfile, strlen(argv[file_num - 1]) + 5, "%s.cup", argv[file_num - 1]);
       FILE *clfl = fopen(cupfile, "wb");
       fclose(clfl);
       int value_amount = 2;
       char **value = malloc(sizeof(char *) * value_amount);
       char **value_name = malloc(sizeof(char *) * value_amount);
       if (flag_L) {
          value_amount++;
          char **tmp_value = realloc(value, sizeof(char *) * value_amount);
          char **tmp_value_name = realloc(value_name, sizeof(char *) * value_amount);

          if (!tmp_value || !tmp_value_name) {
              printf("Memory allocation failed, exiting"); 
              free(tmp_value); 
              free(value); 
              free(tmp_value_name); 
              free(value_name);
              return 0;
          } else {
              value = tmp_value;
              value_name = tmp_value_name;
          }
          value_name[2] = strdup("Libraries");
          value[2] = malloc(1);
          value[2][0] = '\0';
          for (int I = file_num + 1; I < argc; I++) {
              char *lib = get_filename_without_extension(argv[I]);
              size_t new_len = strlen(value[2]) + strlen(lib) + 5;
              value[2] = realloc(value[2], new_len);
              strcat(value[2], lib);
              if (I + 1 < argc) {
                 strcat(value[2], ", "); 
              }
          }
       } 
       value[0] = argv[file_num - 1];
       value[1] = (char *)ext;
       value_name[0] = strdup("Name");
       value_name[1] = strdup("Language"); 
       create_element("Info", value_name, value, value_amount, cupfile); 
       for (int I = 0; I < value_amount; I++) {
           free(value_name[I]);
           if (I >= 2) { free(value[I]); }
       }
       free(value);
       free(value_name);
       int code_blocks_num = 0;
       char **code_blocks = NULL;
       char **code = NULL;

       if (flag_L) {
           int extra_files = argc - (file_num + 1);
           code_blocks_num = extra_files + 1;        // +1 for Source_Code

           code_blocks = malloc(sizeof(char *) * code_blocks_num);
           code = malloc(sizeof(char *) * code_blocks_num);
           if (!code_blocks || !code) {
               printf("Initial memory allocation failed, exiting\n");
               free(code_blocks);
               free(code);
               return 0;
           }

           int block_index = 0;
           for (int I = file_num + 1; I < argc; I++) {
               code_blocks[block_index] = get_filename_without_extension(argv[I]);
               char *filecnt = read_file(argv[I]);
               if (!filecnt) {
                   printf("Error reading file: %s\n", argv[I]);
                   return 0;
               }

               code[block_index] = malloc(strlen(filecnt) + 5);
               snprintf(code[block_index], strlen(filecnt) + 5, "+-%s-+", filecnt);
               free(filecnt);
               block_index++;
           }

           code_blocks[block_index] = strdup("Source_Code");
           char *filecnt = read_file(mainfile);
           if (!filecnt) {
                   printf("Error reading main file\n");
                   return 0;
           }

           code[block_index] = malloc(strlen(filecnt) + 5);
           snprintf(code[block_index], strlen(filecnt) + 5, "+-%s-+", filecnt);
           free(filecnt);

           //for (int I = 0; I < code_blocks_num; I++) {
           //    printf("code[%d] = %s\n", I, code[I]);
           //    printf("code_blocks[%d] = %s\n", I, code_blocks[I]);
           //}
       }

       create_element("Code", code_blocks, code, code_blocks_num, cupfile);

       for (int I = 0; I < code_blocks_num; I++) {
           free(code[I]);
           free(code_blocks[I]);
       }
       free(code);
       free(code_blocks);

       encode_base64(cupfile, 1);
    } else if (argv[2][0] == '-' && argv[2][1] == 'a') { // alter
    } else if (argv[2][0] == '-' && argv[2][1] == 's') { // settings
    }

    return 0;
}

//            int args_len = 0;
//            char *xtrcmd;
//            for (int I = 4; I < argc; I++) {
//                args_len += (strlen(argv[I]) + 1); 
//            }
//            xtrcmd = malloc(args_len + 1);
//            for (int I = 4; I < argc; I++) {
//                snprintf(xtrcmd, args_len + 1, "%s %s", xtrcmd, argv[I]);
//            }
