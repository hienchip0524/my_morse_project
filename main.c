#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

const int MAX_DECODE_INPUT = 100;
const int MAX_ENCODE_INPUT = 10000000;
#define MAX_DECODE_OUTPUT (MAX_DECODE_INPUT * 2)
#define MAX_TOKEN_LEN 15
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

char *read_file(const char *filename, long *length, long max_size) {
    FILE *fp = fopen(filename, "r"); 
    /*
    khi goi fopen, hdh tao ra 1 cau truc FILE trong bo nho RAM. Ban chat cua fp: luu dia chi cua vung nho FILE dc luu trong RAM
    va tra ve con tro FILE. Con tro nay duoc su dung ham doc/ghi file biet vi tri hien tai cua file, va cac thong tin khac ve file
    de thuan tien cho viec doc/ghi file. Khi goi fclose, hdh giai phong vung nho FILE trong RAM, dong file va cap nhat 
    cac thong tin ve file tren o cung.
    */ 

    if (fp == NULL) {
        fprintf(stderr, "Error: Cannot open input file: %s\n", filename);
        return NULL;
    }

    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    rewind(fp);

    /*
        Nếu max_size >= 0 thì kiểm tra giới hạn kích thước file.
        Dùng để chặn encode input > 10.000.000 ký tự trước khi malloc/encode.
    */
    if (max_size >= 0 && size > max_size) {
        fprintf(stderr, "Error: Encode input length must not exceed 10000000 characters\n");
        fclose(fp);
        return NULL;
    }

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

    if (input_len > MAX_ENCODE_INPUT) {
        fprintf(stderr, "Error: Encode input length must not exceed 10000000 characters\n");
        return NULL;
    }

    long capacity = input_len * 20 + 100;
    char *output = malloc(capacity);

    if (output == NULL) {
        fprintf(stderr, "Error: Memory allocation failed\n");
        return NULL;
    }

    output[0] = '\0';

    /*
        p luôn trỏ tới vị trí cuối hiện tại của output.
        Viết tới đâu, p chạy tới đó.
    */
    char *p = output;

    int first_symbol = 1;
    /*
        pending_word_space:
        = 1 nghĩa là vừa gặp một hoặc nhiều whitespace.
        Nhưng chưa thêm "   " ngay.
        Chỉ khi gặp ký tự hợp lệ tiếp theo thì mới thêm "   ".
        
        Cách này giúp:
        - Bỏ qua whitespace đầu dòng.
        - Bỏ qua whitespace cuối dòng.
        - Gộp nhiều space/newline/tab thành một ranh giới từ.
    */
    int pending_word_space = 0;

    for (long i = 0; i < input_len; i++) {
        char c = input[i];

        /*
            Space, newline, carriage return, tab đều được xem là khoảng trắng.
            Nhiều khoảng trắng liên tiếp chỉ tạo một ranh giới từ.
        */
        if (c == ' ' || c == '\n' || c == '\r' || c == '\t') {
            if (p != output) {
                pending_word_space = 1;
            }

            first_symbol = 1;
            continue;
        }

        const char *morse = char_to_morse(c);

        if (morse == NULL) {
            fprintf(stderr, "Error: Invalid character for encoding: '%c'\n", c);
            free(output);
            return NULL;
        }

        /*
            Nếu trước đó có một hoặc nhiều whitespace,
            thêm đúng 3 dấu cách giữa hai từ.
        */
        if (pending_word_space) {
            p += sprintf(p, "   ");
            pending_word_space = 0;
            first_symbol = 1;
        } else if (!first_symbol) {
            /*
                Thêm 1 dấu cách giữa hai ký tự Morse trong cùng một từ.
            */
            p += sprintf(p, " ");
        }

        /*
            Ghi mã Morse của ký tự hiện tại vào output.
        */
        p += sprintf(p, "%s", morse);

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

/* =====================================================
   DECODE FILE
   ===================================================== */

int decode_file(const char *filename, char output[]){
    FILE *fin = fopen(filename, "r"); 
    

    if (fin == NULL){
        fprintf(
            stderr,
            "Error: Cannot open input file: %s\n",
            filename
        );

        return 0;
    }

    /*
        Token Morse dài nhất có 15 ký tự.
        Thêm một vị trí cho '\0'.
    */
    char token[MAX_TOKEN_LEN + 1];

    int token_pos = 0; //Vị trí đang ghi trong token.
    int output_pos = 0; //Vị trí đang ghi trong output.
    int input_count = 0; //Đếm số ký tự input để kiểm tra giới hạn decode tối đa 100 ký tự.

    /*
        Đếm số space giữa hai token Morse.
    */
    int space_count = 0;

    /*
        = 1 nếu đã gặp newline giữa hai token.
    */
    int newline_boundary = 0;

    /*
        Dùng int vì fgetc() có thể trả về EOF.
    */
    int c;

    output[0] = '\0';

    while ((c = fgetc(fin)) != EOF){
        /*
            Không tính '\n' và '\r'
            vào giới hạn 100 ký tự.
        */
        if (c != '\n' && c != '\r'){
            input_count++;

            if (input_count > MAX_DECODE_INPUT){
                fprintf(stderr, "Error: Decode input length must not exceed %d characters\n", MAX_DECODE_INPUT);
                fclose(fin);
                return 0;
            }
        }

        /* =================================================
           TRƯỜNG HỢP 1: GẶP '+' HOẶC '='
           ================================================= */

        if (c == '+' || c == '=')
        {
            /*
                token_pos == 0:
                ký tự hiện tại bắt đầu một token mới.

                Trước khi đọc token mới, xử lý khoảng cách
                nằm giữa token cũ và token mới.
            */
            if (token_pos == 0){
                /*
                    Chưa có output:
                    bỏ qua khoảng trắng đầu file.
                */
                if (output_pos == 0){
                    space_count = 0;
                    newline_boundary = 0;
                }

                /*
                    Newline giữa hai token:
                    tạo một khoảng trắng giữa hai từ.
                */
                else if (newline_boundary == 1){
                    if (output_pos >= MAX_DECODE_OUTPUT){
                        fprintf(stderr, "Error: Decode output is too long\n");
                        fclose(fin);
                        return 0;
                    }
                    output[output_pos] = ' ';
                    output_pos++;
                }

                /*
                    Một space:
                    phân cách hai ký tự Morse trong cùng từ.

                    Không thêm space vào output.
                */
                else if (space_count == 1)
                {
                    /* Không làm gì. */
                }

                /*
                    Đúng hai space:
                    không hợp lệ.
                */
                else if (space_count == 2){
                    fprintf(stderr, "Error: Invalid Morse spacing: 2 spaces\n");
                    fclose(fin);
                    return 0;
                }

                /*
                    Từ ba space trở lên:
                    phân cách hai từ.

                    Dù có 3, 4, 5 hay nhiều space,
                    output chỉ thêm đúng một space.
                */
                else if (space_count >= 3){
                    if (output_pos >= MAX_DECODE_OUTPUT){
                        fprintf(stderr, "Error: Decode output is too long\n");
                        fclose(fin);
                        return 0;
                    }
                    output[output_pos] = ' ';
                    output_pos++;
                }

                /*
                    Xử lý xong khoảng cách trước token mới.
                */
                space_count = 0;
                newline_boundary = 0;
            }

            /*
                Không cho token dài hơn 15 ký tự.
            */
            if (token_pos >= MAX_TOKEN_LEN)
            {
                fprintf(
                    stderr,
                    "Error: Morse token is too long\n"
                );

                fclose(fin);
                return 0;
            }

            token[token_pos] = (char)c;
            token_pos++;
        }

        /* =================================================
           TRƯỜNG HỢP 2:
           GẶP SPACE, NEWLINE HOẶC CARRIAGE RETURN
           ================================================= */

        else if (c == ' ' || c == '\n' || c == '\r')
        {
            /*
                Nếu đang có token,
                whitespace làm token kết thúc.
            */
            if (token_pos > 0){
                /*
                    Thêm '\0' để token trở thành chuỗi C.
                */
                token[token_pos] = '\0';

                /*
                    Kiểm tra cấu trúc + và ===.
                */
                if (!is_valid_morse_token(token)){
                    fprintf(stderr, "Error: Invalid Morse symbol format: %s\n",token);
                    fclose(fin);
                    return 0;
                }

                /*
                    Tra token trong bảng Morse.
                */
                char decoded = morse_to_char(token);

                if (decoded == '\0'){
                    fprintf(stderr, "Error: Unknown Morse code: %s\n",token);
                    fclose(fin);
                    return 0;
                }
                if (output_pos >= MAX_DECODE_OUTPUT){
                    fprintf(stderr, "Error: Decode output is too long\n");
                    fclose(fin);
                    return 0;
                }

                /*
                    Ghi ký tự decode vào output.
                */
                output[output_pos] = decoded;
                output_pos++;

                /*
                    Reset để đọc token tiếp theo.
                */
                token_pos = 0;
            }

            /*
                Gặp space.
            */
            if (c == ' '){
                /*
                    Space đầu file được bỏ qua.
                */
                if (output_pos == 0){
                    continue;
                }

                /*
                    Nếu chưa gặp newline thì đếm space.

                    Nếu đã gặp newline thì newline đã được
                    xem là ranh giới từ, không cần đếm
                    các space đứng sau newline.
                */
                if (newline_boundary == 0){
                    space_count++;
                }
            }
            else{
                /*
                    c là '\n' hoặc '\r'.

                    Nếu đã có output thì newline trở thành
                    ranh giới giữa hai từ.
                */
                if (output_pos > 0){
                    newline_boundary = 1;
                }

                /*
                    Space trước newline được bỏ qua.
                */
                space_count = 0;
            }
        }

        /* =================================================
           TRƯỜNG HỢP 3: KÝ TỰ KHÔNG HỢP LỆ
           ================================================= */

        else{
            fprintf(stderr, "Error: Invalid character in Morse input: '%c'\n",c);
            fclose(fin);
            return 0;
        }
    }

    /*
        Kiểm tra lỗi đọc file.
    */
    if (ferror(fin)){
        fprintf(stderr,"Error: Cannot read input file\n");
        fclose(fin);
        return 0;
    }

    /*
        Xử lý token cuối cùng nếu file kết thúc
        ngay sau '+' hoặc '=' mà không có space.
    */
    if (token_pos > 0)
    {
        token[token_pos] = '\0';

        if (!is_valid_morse_token(token))
        {
            fprintf(stderr, "Error: Invalid Morse symbol format: %s\n",token);
            fclose(fin);
            return 0;
        }

        char decoded = morse_to_char(token);

        if (decoded == '\0')
        {
            fprintf(
                stderr,
                "Error: Unknown Morse code: %s\n",
                token
            );

            fclose(fin);
            return 0;
        }

        if (output_pos >= MAX_DECODE_OUTPUT)
        {
            fprintf(
                stderr,
                "Error: Decode output is too long\n"
            );

            fclose(fin);
            return 0;
        }

        output[output_pos] = decoded;
        output_pos++;
    }

    /*
        Kết thúc chuỗi output.
    */
    output[output_pos] = '\0';

    fclose(fin);
    return 1;
}



void print_usage(void) {
    printf("Usage:\n");
    printf("  my_morse -e <input_file>\n");
    printf("  my_morse -d <input_file>\n");
}

int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        print_usage();
        return 1;
    }

    const char *mode = argv[1];
    const char *input_file = argv[2];

    /* =================================================
       ENCODE
       ================================================= */

    if (strcmp(mode, "-e") == 0)
    {
        remove("encoded.txt");

        long input_len = 0;

        char *input = read_file(input_file, &input_len, MAX_ENCODE_INPUT);

        if (input == NULL)
        {
            return 1;
        }

        char *output = encode_text(input);

        /*
            input được tạo bởi malloc()
            trong read_file().
        */
        free(input);

        if (output == NULL)
        {
            return 1;
        }

        /*
            File rỗng là hợp lệ.
        */
        if (output[0] != '\0')
        {
            printf("Output: ");
            print_screen_output(output);
        }

        if (!write_file("encoded.txt", output))
        {
            free(output);
            remove("encoded.txt");
            return 1;
        }

        printf("Saved to file: encoded.txt\n");

        /*
            output được tạo bởi malloc()
            trong encode_text().
        */
        free(output);

        return 0;
    }

    /* =================================================
       DECODE
       ================================================= */

    if (strcmp(mode, "-d") == 0)
    {
        remove("decoded.txt");

        /*
            Decode tối đa 100 ký tự nên dùng mảng
            trên stack, không cần malloc().
        */
        char output[MAX_DECODE_OUTPUT + 1];

        if (!decode_file(input_file, output))
        {
            remove("decoded.txt");
            return 1;
        }

        /*
            File rỗng:
            không in dòng Output.
        */
        if (output[0] != '\0')
        {
            printf("Output: ");
            print_screen_output(output);
        }

        if (!write_file("decoded.txt", output))
        {
            remove("decoded.txt");
            return 1;
        }

        printf("Saved to file: decoded.txt\n");

        return 0;
    }

    fprintf(
        stderr,
        "Error: Invalid mode: %s\n",
        mode
    );

    print_usage();
    return 1;
}
