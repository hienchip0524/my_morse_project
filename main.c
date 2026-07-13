#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_DECODE_INPUT 100
/*
    SCREEN_LIMIT:
    Nếu output dài hơn 20 ký tự thì chỉ in 20 ký tự đầu ra màn hình.
    File output vẫn lưu đầy đủ nội dung.
*/
#define SCREEN_LIMIT 20

typedef struct {
    char ch;
    const char *morse;
} MorseMap;

MorseMap table[] = {
    {'A', "+==="}, {'B', "===+++"}, {'C', "===+===+"}, {'D', "===++"}, {'E', "+"}, {'F', "++===+"},
    {'G', "======+"}, {'H', "++++"}, {'I', "++"}, {'J', "+========="}, {'K', "===+==="}, {'L', "+===++"}, 
    {'M', "======"}, {'N', "===+"}, {'O', "========="}, {'P', "+======+"}, {'Q', "======+==="}, {'R', "+===+"},
    {'S', "+++"}, {'T', "==="}, {'U', "++==="}, {'V', "+++==="}, {'W', "+======"}, 
    {'X', "===++==="}, {'Y', "===+======"}, {'Z', "======++"},

    {'0', "==============="}, {'1', "+============"}, {'2', "++========="}, {'3', "+++======"}, {'4', "++++==="}, {'5', "+++++"},
    {'6', "===++++"}, {'7', "======+++"}, {'8', "=========++"}, {'9', "============+"}
};

int table_size = sizeof(table) / sizeof(table[0]);

const char *char_to_morse(char c) {
    c = toupper((unsigned char)c);

    for (int i = 0; i < table_size; i++) {
        if (table[i].ch == c) {
            return table[i].morse;
        }
    }

    return NULL;
}

char morse_to_char(const char *morse) {
    for (int i = 0; i < table_size; i++) {
        if (strcmp(table[i].morse, morse) == 0) {
            return table[i].ch;
        }
    }

    return '\0';
}

char *read_file(const char *filename, long *length) {
    FILE *fp = fopen(filename, "rb");

    if (fp == NULL) {
        fprintf(stderr, "Error: Cannot open input file: %s\n", filename);
        return NULL;
    }

    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    rewind(fp);

    char *buffer = malloc(size + 1);
    if (buffer == NULL) {
        fprintf(stderr, "Error: Memory allocation failed\n");
        fclose(fp);
        return NULL;
    }

    size_t read_size = fread(buffer, 1, size, fp);
    buffer[read_size] = '\0';

    fclose(fp);

    if (length != NULL) {
        *length = (long)read_size;
    }

    return buffer;
}

int write_file(const char *filename, const char *content) {
    FILE *fp = fopen(filename, "w");

    if (fp == NULL) {
        fprintf(stderr, "Error: Cannot write output file: %s\n", filename);
        return 0;
    }

    fputs(content, fp);
    fclose(fp);

    return 1;
}

void print_screen_output(const char *content) {
    int len = strlen(content);

    if (len > SCREEN_LIMIT) {
        for (int i = 0; i < SCREEN_LIMIT; i++) {
            putchar(content[i]);
        }
        printf("...\n");
    } else {
        printf("%s\n", content);
    }
}

char *encode_text(const char *input) {
    long input_len = strlen(input);

    /*
        Output có thể dài hơn input khá nhiều.
        Cấp phát dư để đơn giản.
    */
    long capacity = input_len * 20 + 100;
    char *output = malloc(capacity);

    if (output == NULL) {
        fprintf(stderr, "Error: Memory allocation failed\n");
        return NULL;
    }

    output[0] = '\0';

    int first_symbol = 1;

    for (long i = 0; i < input_len; i++) {
        char c = input[i];

        if (c == '\n' || c == '\r' || c == '\t') {
            continue;
        }

        if (c == ' ') {
            strcat(output, "   ");
            first_symbol = 1;
            continue;
        }

        const char *morse = char_to_morse(c);

        if (morse == NULL) {
            fprintf(stderr, "Error: Invalid character for encoding: '%c'\n", c);
            free(output);
            return NULL;
        }

        if (!first_symbol) {
            strcat(output, " ");
        }

        strcat(output, morse);
        first_symbol = 0;
    }

    return output;
}

int is_valid_morse_token(const char *token) {
    int i = 0;

    while (token[i] != '\0') {
        if (token[i] == '+') {
            i++;
        } else if (token[i] == '=') {
            if (token[i + 1] == '=' && token[i + 2] == '=') {
                i += 3;
            } else {
                return 0;
            }
        } else {
            return 0;
        }
    }

    return 1;
}

char *decode_text(const char *input) {
    long input_len = strlen(input);

    if (input_len > MAX_DECODE_INPUT) {
        fprintf(stderr, "Error: Decode input length must not exceed 100 characters\n");
        return NULL;
    }

    char *output = malloc(input_len + 10);
    if (output == NULL) {
        fprintf(stderr, "Error: Memory allocation failed\n");
        return NULL;
    }

    output[0] = '\0';

    char token[128];
    int token_pos = 0;
    int space_count = 0;

    for (long i = 0; i <= input_len; i++) {
        char c = input[i];

        if (c == '\n' || c == '\r' || c == '\0') {
            c = ' ';
        }

        if (c == '+' || c == '=') {
            if (space_count >= 3) {
                strcat(output, " ");
            } else if (space_count == 2) {
                fprintf(stderr, "Error: Invalid Morse spacing\n");
                free(output);
                return NULL;
            }

            space_count = 0;

            if (token_pos >= 127) {
                fprintf(stderr, "Error: Morse token too long\n");
                free(output);
                return NULL;
            }

            token[token_pos++] = c;
        } else if (c == ' ') {
            if (token_pos > 0) {
                token[token_pos] = '\0';

                if (!is_valid_morse_token(token)) {
                    fprintf(stderr, "Error: Invalid Morse symbol format: %s\n", token);
                    free(output);
                    return NULL;
                }

                char decoded = morse_to_char(token);

                if (decoded == '\0') {
                    fprintf(stderr, "Error: Unknown Morse code: %s\n", token);
                    free(output);
                    return NULL;
                }

                int out_len = strlen(output);
                output[out_len] = decoded;
                output[out_len + 1] = '\0';

                token_pos = 0;
            }

            space_count++;
        } else {
            fprintf(stderr, "Error: Invalid character in Morse input: '%c'\n", c);
            free(output);
            return NULL;
        }
    }

    return output;
}

void print_usage(void) {
    printf("Usage:\n");
    printf("  my_morse -e <input_file>\n");
    printf("  my_morse -d <input_file>\n");
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        print_usage();
        return 1;
    }

    char *mode = argv[1];
    char *input_file = argv[2];

    long input_len = 0;
    char *input = read_file(input_file, &input_len);

    if (input == NULL) {
        return 1;
    }

    char *output = NULL;
    char output_file[256];

    if (strcmp(mode, "-e") == 0) {
        output = encode_text(input);
        strcpy(output_file, "encoded.txt");
    } else if (strcmp(mode, "-d") == 0) {
        output = decode_text(input);
        strcpy(output_file, "decoded.txt");
    } else {
        fprintf(stderr, "Error: Invalid mode: %s\n", mode);
        print_usage();
        free(input);
        return 1;
    }

    free(input);

    if (output == NULL) {
        return 1;
    }

    printf("Output: ");
    print_screen_output(output);

    if (!write_file(output_file, output)) {
        free(output);
        return 1;
    }

    printf("Saved to file: %s\n", output_file);

    free(output);

    return 0;
}