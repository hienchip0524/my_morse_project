#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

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

#define LOG_FILE_NAME "my_morse.log"
#define SERVICE_NAME "my_morse"

#define LOG_VERBOSE "Verbose"
#define LOG_DEBUG "Debug"
#define LOG_INFORMATION "Information"
#define LOG_WARNING "Warning"
#define LOG_ERROR "Error"
#define LOG_FATAL "Fatal"

void write_log(const char *level,
               const char *feature_name,
               const char *function_name,
               const char *input_info,
               const char *output_info)
{
    FILE *fp = fopen(LOG_FILE_NAME, "a");
    /*
    khi goi fopen, hdh tao ra 1 cau truc FILE trong bo nho RAM. Ban chat cua fp: luu dia chi cua vung nho FILE dc luu trong RAM
    va tra ve con tro FILE. Con tro nay duoc su dung ham doc/ghi file biet vi tri hien tai cua file, va cac thong tin khac ve file
    de thuan tien cho viec doc/ghi file. Khi goi fclose, hdh giai phong vung nho FILE trong RAM, dong file va cap nhat 
    cac thong tin ve file tren o cung.
    */ 

    if (fp == NULL) {
        return;
    }

    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    char time_buffer[32];

    if (tm_info != NULL) {
        strftime(time_buffer, sizeof(time_buffer), "%Y-%m-%d %H:%M:%S", tm_info);
    } else {
        strcpy(time_buffer, "unknown-time");
    }

    fprintf(
        fp,
        "%s | %s | %s | %s | %s | input={%s} | output={%s}\n",
        time_buffer,
        SERVICE_NAME,
        feature_name != NULL ? feature_name : "-",
        function_name != NULL ? function_name : "-",
        level != NULL ? level : "-",
        input_info != NULL ? input_info : "-",
        output_info != NULL ? output_info : "-"
    );

    fclose(fp);
}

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
    char log_input[256];
    char log_output[256];
    //Biết chương trình bắt đầu đọc file nào
    snprintf(log_input, sizeof(log_input), "filename=%s, max_size=%ld", filename, max_size);
    write_log(LOG_INFORMATION, "file_io", "read_file", log_input, "start");

    FILE *fp = fopen(filename, "r");

    if (fp == NULL) {
        //Biết lỗi do không mở được input file
        write_log(LOG_ERROR, "file_io", "read_file", log_input, "result=failed, reason=cannot_open_file");
        fprintf(stderr, "Error: Cannot open input file: %s\n", filename);
        return NULL;
    }
    //Confirm fopen chạy đúng
    write_log(LOG_DEBUG, "file_io", "read_file", log_input, "file_opened_successfully");

    if (fseek(fp, 0, SEEK_END) != 0) {
        //Bắt lỗi khi không di chuyển được con trỏ file
        write_log(LOG_ERROR, "file_io", "read_file", log_input, "result=failed, reason=fseek_failed");
        fprintf(stderr, "Error: Cannot seek input file: %s\n", filename);
        fclose(fp);
        return NULL;
    }

    long size = ftell(fp);

    if (size == -1L) {
        //Bắt lỗi khi không lấy được kích thước file
        write_log(LOG_ERROR, "file_io", "read_file", log_input, "result=failed, reason=ftell_failed");
        fprintf(stderr, "Error: Cannot determine input file size: %s\n", filename);
        fclose(fp);
        return NULL;
    }

    rewind(fp);
    //Confirm file size
    snprintf(log_output, sizeof(log_output), "file_size=%ld", size);
    write_log(LOG_DEBUG, "file_io", "read_file", log_input, log_output);

    /*
        Nếu max_size >= 0 thì kiểm tra giới hạn kích thước file.
        Dùng để chặn encode input > 10.000.000 ký tự trước khi malloc/encode.
    */

    if (max_size >= 0 && size > max_size) {
        //Bắt lỗi input encode > 10.000.000
        snprintf(log_output, sizeof(log_output), "result=failed, reason=file_too_large, file_size=%ld, max_size=%ld", size, max_size);
        write_log(LOG_ERROR, "file_io", "read_file", log_input, log_output);
        fprintf(stderr, "Error: Encode input length must not exceed 10000000 characters\n");
        fclose(fp);
        return NULL;
    }

    char *buffer = malloc(size + 1);
    if (buffer == NULL) {
        //Lỗi nghiêm trọng về cấp phát bộ nhớ
        snprintf(log_output, sizeof(log_output), "result=failed, reason=malloc_failed, requested_bytes=%ld", size + 1);
        write_log(LOG_FATAL, "file_io", "read_file", log_input, log_output);
        fprintf(stderr, "Error: Memory allocation failed\n");
        fclose(fp);
        return NULL;
    }

    size_t read_size = fread(buffer, 1, size, fp);

    if (read_size < (size_t)size && ferror(fp)) {
        //Bắt lỗi đọc file không đủ
        snprintf(log_output, sizeof(log_output), "result=failed, reason=fread_failed, expected=%ld, actual=%zu", size, read_size);
        write_log(LOG_ERROR, "file_io", "read_file", log_input, log_output);
        fprintf(stderr, "Error: Cannot read input file: %s\n", filename);
        free(buffer);
        fclose(fp);
        return NULL;
    }

    buffer[read_size] = '\0';
    fclose(fp);

    if (length != NULL) {
        *length = (long)read_size;
    }
    //Ghi lại số byte đã đọc
    snprintf(log_output, sizeof(log_output), "result=success, read_size=%zu", read_size);
    write_log(LOG_INFORMATION, "file_io", "read_file", log_input, log_output);

    return buffer;
}

int write_file(const char *filename, const char *content) {
    char log_input[256];
    char log_output[256];
    //Biết chương trình chuẩn bị ghi file nào
    snprintf(log_input, sizeof(log_input), "filename=%s, content_len=%zu", filename, strlen(content));
    write_log(LOG_INFORMATION, "file_io", "write_file", log_input, "start");

    FILE *fp = fopen(filename, "w");

    if (fp == NULL) {
        //Bắt lỗi fopen(filename, "w")
        write_log(LOG_ERROR, "file_io", "write_file", log_input, "result=failed, reason=cannot_open_output_file");
        fprintf(stderr, "Error: Cannot write output file: %s\n", filename);
        return 0;
    }

    if (fputs(content, fp) == EOF) {
        //Bắt lỗi ghi nội dung vào file
        write_log(LOG_ERROR, "file_io", "write_file", log_input, "result=failed, reason=fputs_failed");
        fprintf(stderr, "Error: Cannot write output file: %s\n", filename);
        fclose(fp);
        return 0;
    }

    if (fclose(fp) != 0) {
        //Bắt lỗi khi đóng file
        write_log(LOG_ERROR, "file_io", "write_file", log_input, "result=failed, reason=fclose_failed");
        fprintf(stderr, "Error: Cannot close output file: %s\n", filename);
        return 0;
    }
    //Confirm file output đã được lưu
    snprintf(log_output, sizeof(log_output), "result=success, filename=%s", filename);
    write_log(LOG_INFORMATION, "file_io", "write_file", log_input, log_output);

    return 1;
}

void print_screen_output(const char *content) {
    char log_input[128];
    char log_output[128];

    size_t len = strlen(content);
    snprintf(log_input, sizeof(log_input), "content_len=%zu, screen_limit=%d", len, SCREEN_LIMIT);

    if (len > SCREEN_LIMIT) {
        //Biết màn hình chỉ in 20 ký tự đầu và ...
        write_log(LOG_WARNING, "screen_output", "print_screen_output", log_input, "output_truncated_on_screen");

        for (int i = 0; i < SCREEN_LIMIT; i++) {
            putchar(content[i]);
        }
        printf("...\n");
    } else {
        //Ghi nhận output được in đầy đủ
        snprintf(log_output, sizeof(log_output), "result=printed_full_content");
        write_log(LOG_VERBOSE, "screen_output", "print_screen_output", log_input, log_output);
        printf("%s\n", content);
    }
}

char *encode_text(const char *input) {
    char log_input[256];
    char log_output[256];

    size_t input_len = strlen(input);
    //Biết encode bắt đầu với input dài bao nhiêu
    snprintf(log_input, sizeof(log_input), "input_len=%zu", input_len);
    write_log(LOG_INFORMATION, "encode", "encode_text", log_input, "start");

    if (input_len > (size_t)MAX_ENCODE_INPUT) {
        //Bắt lỗi giới hạn đề bài
        snprintf(log_output, sizeof(log_output), "result=failed, reason=input_too_long, input_len=%zu, max=%d", input_len, MAX_ENCODE_INPUT);
        write_log(LOG_ERROR, "encode", "encode_text", log_input, log_output);
        fprintf(stderr, "Error: Encode input length must not exceed 10000000 characters\n");
        return NULL;
    }

    size_t capacity = input_len * 20 + 100;
    //Confirm dung lượng malloc dự kiến
    snprintf(log_output, sizeof(log_output), "capacity=%zu", capacity);
    write_log(LOG_DEBUG, "encode", "encode_text", log_input, log_output);

    char *output = malloc(capacity);

    if (output == NULL) {
        //Lỗi nghiêm trọng
        snprintf(log_output, sizeof(log_output), "result=failed, reason=malloc_failed, requested_bytes=%zu", capacity);
        write_log(LOG_FATAL, "encode", "encode_text", log_input, log_output);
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

    for (size_t i = 0; i < input_len; i++) {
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
            //Biết ký tự lỗi và vị trí lỗi
            snprintf(log_output, sizeof(log_output), "result=failed, reason=invalid_character, index=%zu, char=%c, ascii=%d", i, c, (unsigned char)c);
            write_log(LOG_ERROR, "encode", "encode_text", log_input, log_output);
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
    //Ghi output length sau khi encode
    snprintf(log_output, sizeof(log_output), "result=success, output_len=%zu", strlen(output));
    write_log(LOG_INFORMATION, "encode", "encode_text", log_input, log_output);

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
    char log_input[256];
    char log_output[256];
    //Biết file nào đang được decode
    snprintf(log_input, sizeof(log_input), "filename=%s, max_decode_input=%d", filename, MAX_DECODE_INPUT);
    write_log(LOG_INFORMATION, "decode", "decode_file", log_input, "start");

    FILE *fin = fopen(filename, "r");

    if (fin == NULL){
        //Không đọc được file Morse
        write_log(LOG_ERROR, "decode", "decode_file", log_input, "result=failed, reason=cannot_open_file");
        fprintf(stderr, "Error: Cannot open input file: %s\n", filename);
        return 0;
    }
    //Confirm fopen OK
    write_log(LOG_DEBUG, "decode", "decode_file", log_input, "file_opened_successfully");
    /*
        Token Morse dài nhất có 15 ký tự.
        Thêm một vị trí cho '\0'.
    */
    char token[MAX_TOKEN_LEN + 1];
    int token_pos = 0;
    int output_pos = 0;
    int input_count = 0;
    /*
        Đếm số space giữa hai token Morse.
    */
    int space_count = 0;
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
                //Bắt lỗi giới hạn decode
                snprintf(log_output, sizeof(log_output), "result=failed, reason=input_too_long, input_count=%d, max=%d", input_count, MAX_DECODE_INPUT);
                write_log(LOG_ERROR, "decode", "decode_file", log_input, log_output);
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
                        //Tránh ghi vượt mảng output
                        snprintf(log_output, sizeof(log_output), "result=failed, reason=output_too_long, output_pos=%d, max=%d", output_pos, MAX_DECODE_OUTPUT);
                        write_log(LOG_ERROR, "decode", "decode_file", log_input, log_output);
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
                    //Bắt lỗi spacing sai quy ước
                    write_log(LOG_ERROR, "decode", "decode_file", log_input, "result=failed, reason=invalid_spacing, space_count=2");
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
                        //Tránh ghi vượt mảng output
                        snprintf(log_output, sizeof(log_output), "result=failed, reason=output_too_long, output_pos=%d, max=%d", output_pos, MAX_DECODE_OUTPUT);
                        write_log(LOG_ERROR, "decode", "decode_file", log_input, log_output);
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
                //Tránh ghi vượt mảng token
                snprintf(log_output, sizeof(log_output), "result=failed, reason=token_too_long, token_pos=%d, max_token_len=%d", token_pos, MAX_TOKEN_LEN);
                write_log(LOG_ERROR, "decode", "decode_file", log_input, log_output);
                fprintf(stderr, "Error: Morse token is too long\n");
                fclose(fin);
                return 0;
            }

            token[token_pos] = (char)c;
            token_pos++;
        }
        /* =================================================
        TRƯỜNG HỢP 2: GẶP SPACE, NEWLINE HOẶC CARRIAGE RETURN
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
                    //Ví dụ +==, ====
                    snprintf(log_output, sizeof(log_output), "result=failed, reason=invalid_morse_symbol_format, token=%s", token);
                    write_log(LOG_ERROR, "decode", "decode_file", log_input, log_output);
                    fprintf(stderr, "Error: Invalid Morse symbol format: %s\n",token);
                    fclose(fin);
                    return 0;
                }
                /*
                    Tra token trong bảng Morse.
                */

                char decoded = morse_to_char(token);

                if (decoded == '\0'){
                    //Token hợp lệ về format nhưng không map được
                    snprintf(log_output, sizeof(log_output), "result=failed, reason=unknown_morse_code, token=%s", token);
                    write_log(LOG_ERROR, "decode", "decode_file", log_input, log_output);
                    fprintf(stderr, "Error: Unknown Morse code: %s\n",token);
                    fclose(fin);
                    return 0;
                }
                if (output_pos >= MAX_DECODE_OUTPUT){
                    //Tránh ghi vượt mảng output
                    snprintf(log_output, sizeof(log_output), "result=failed, reason=output_too_long, output_pos=%d, max=%d", output_pos, MAX_DECODE_OUTPUT);
                    write_log(LOG_ERROR, "decode", "decode_file", log_input, log_output);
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
        /* =================================================
        TRƯỜNG HỢP 3: KÝ TỰ KHÔNG HỢP LỆ
        ================================================= */

        }
        else{
            //Ví dụ input có chữ cái hoặc ký tự lạ
            snprintf(log_output, sizeof(log_output), "result=failed, reason=invalid_character, char=%c, ascii=%d", c, (unsigned char)c);
            write_log(LOG_ERROR, "decode", "decode_file", log_input, log_output);
            fprintf(stderr, "Error: Invalid character in Morse input: '%c'\n",c);
            fclose(fin);
            return 0;
        }
    }
    /*
        Kiểm tra lỗi đọc file.
    */

    if (ferror(fin)){
        //Bắt lỗi đọc file
        write_log(LOG_ERROR, "decode", "decode_file", log_input, "result=failed, reason=fgetc_or_read_error");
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
            snprintf(log_output, sizeof(log_output), "result=failed, reason=invalid_final_token_format, token=%s", token);
            write_log(LOG_ERROR, "decode", "decode_file", log_input, log_output);
            fprintf(stderr, "Error: Invalid Morse symbol format: %s\n",token);
            fclose(fin);
            return 0;
        }

        char decoded = morse_to_char(token);

        if (decoded == '\0')
        {
            snprintf(log_output, sizeof(log_output), "result=failed, reason=unknown_final_morse_code, token=%s", token);
            write_log(LOG_ERROR, "decode", "decode_file", log_input, log_output);
            fprintf(stderr, "Error: Unknown Morse code: %s\n", token);
            fclose(fin);
            return 0;
        }

        if (output_pos >= MAX_DECODE_OUTPUT)
        {
            snprintf(log_output, sizeof(log_output), "result=failed, reason=output_too_long, output_pos=%d, max=%d", output_pos, MAX_DECODE_OUTPUT);
            write_log(LOG_ERROR, "decode", "decode_file", log_input, log_output);
            fprintf(stderr, "Error: Decode output is too long\n");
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
    //Ghi output length sau decode
    snprintf(log_output, sizeof(log_output), "result=success, input_count=%d, output_len=%d", input_count, output_pos);
    write_log(LOG_INFORMATION, "decode", "decode_file", log_input, log_output);

    return 1;
}

void print_usage(void) {
    write_log(LOG_VERBOSE, "cli", "print_usage", "none", "print_usage_to_stdout");

    printf("Usage:\n");
    printf("  my_morse -e <input_file>\n");
    printf("  my_morse -d <input_file>\n");
}

int main(int argc, char *argv[])
{
    char log_input[256];
    char log_output[256];
    //Ghi argc
    snprintf(log_input, sizeof(log_input), "argc=%d", argc);
    write_log(LOG_INFORMATION, "program", "main", log_input, "program_started");

    if (argc != 3)
    {   
        //Người dùng nhập sai command
        snprintf(log_output, sizeof(log_output), "result=failed, reason=invalid_argc, expected=3, actual=%d", argc);
        write_log(LOG_WARNING, "cli", "main", log_input, log_output);
        print_usage();
        return 1;
    }

    const char *mode = argv[1];
    const char *input_file = argv[2];
    //Confirm tham số dòng lệnh
    snprintf(log_input, sizeof(log_input), "argc=%d, mode=%s, input_file=%s", argc, mode, input_file);
    write_log(LOG_DEBUG, "program", "main", log_input, "arguments_parsed");
    /* =================================================
    ENCODE
    ================================================= */

    if (strcmp(mode, "-e") == 0)
    {   
        //Biết chương trình đi vào encode
        write_log(LOG_INFORMATION, "encode", "main", log_input, "encode_mode_selected");

        remove("encoded.txt");
        //Ghi nhận encoded.txt đã được remove nếu tồn tại
        write_log(LOG_DEBUG, "encode", "main", "filename=encoded.txt", "old_output_removed_if_exists");

        long input_len = 0;
        char *input = read_file(input_file, &input_len, MAX_ENCODE_INPUT);

        if (input == NULL)
        {   
            //Encode không đọc được input
            write_log(LOG_ERROR, "encode", "main", log_input, "result=failed, reason=read_file_failed");
            return 1;
        }
        //Ghi input length
        snprintf(log_output, sizeof(log_output), "read_file_success, input_len=%ld", input_len);
        write_log(LOG_INFORMATION, "encode", "main", log_input, log_output);

        char *output = encode_text(input);
        /*
            input được tạo bởi malloc()
            trong read_file().
        */
        //Confirm giải phóng bộ nhớ input
        free(input);
        write_log(LOG_DEBUG, "encode", "main", "resource=input", "freed");

        if (output == NULL)
        {   
            //Encode lỗi
            write_log(LOG_ERROR, "encode", "main", log_input, "result=failed, reason=encode_text_failed");
            return 1;
        }
        //Ghi file đã lưu
        snprintf(log_output, sizeof(log_output), "encode_success, output_len=%zu", strlen(output));
        write_log(LOG_INFORMATION, "encode", "main", log_input, log_output);
        /*
            File rỗng là hợp lệ.
        */

        if (output[0] != '\0')
        {
            printf("Output: ");
            print_screen_output(output);
        }
        else
        {
            //File rỗng hợp lệ, không in Output
            write_log(LOG_INFORMATION, "encode", "main", log_input, "output_empty, screen_output_skipped");
        }

        if (!write_file("encoded.txt", output))
        {
            //Không lưu được output
            write_log(LOG_ERROR, "encode", "main", log_input, "result=failed, reason=write_file_failed");
            free(output);
            remove("encoded.txt");
            //Confirm giải phóng bộ nhớ output
            write_log(LOG_DEBUG, "encode", "main", "resource=output, filename=encoded.txt", "output_freed_and_failed_file_removed");
            return 1;
        }

        printf("Saved to file: encoded.txt\n");
        /*
            output được tạo bởi malloc()
            trong encode_text().
        */
        
        free(output);
        write_log(LOG_DEBUG, "encode", "main", "resource=output", "freed");
        //Ghi file đã lưu
        write_log(LOG_INFORMATION, "encode", "main", log_input, "result=success, saved_file=encoded.txt");
        return 0;
    }
    /* =================================================
       DECODE
       ================================================= */

    if (strcmp(mode, "-d") == 0)
    {
        //Biết chương trình đi vào decode
        write_log(LOG_INFORMATION, "decode", "main", log_input, "decode_mode_selected");

        
        remove("decoded.txt");
        /*
            Decode tối đa 100 ký tự nên dùng mảng
            trên stack, không cần malloc().
        */
        //Ghi nhận decoded.txt đã được remove nếu tồn tại
        write_log(LOG_DEBUG, "decode", "main", "filename=decoded.txt", "old_output_removed_if_exists");

        char output[MAX_DECODE_OUTPUT + 1];

        if (!decode_file(input_file, output))
        {
            write_log(LOG_ERROR, "decode", "main", log_input, "result=failed, reason=decode_file_failed");
            remove("decoded.txt");
            write_log(LOG_DEBUG, "decode", "main", "filename=decoded.txt", "failed_output_removed_if_exists");
            return 1;
        }

        //Ghi file đã lưu
        snprintf(log_output, sizeof(log_output), "decode_success, output_len=%zu", strlen(output));
        write_log(LOG_INFORMATION, "decode", "main", log_input, log_output);
        /*
            File rỗng:
            không in dòng Output.
        */

        if (output[0] != '\0')
        {
            printf("Output: ");
            print_screen_output(output);
        }
        else
        {
            write_log(LOG_INFORMATION, "decode", "main", log_input, "output_empty, screen_output_skipped");
        }

        if (!write_file("decoded.txt", output))
        {   
            //Không lưu được output
            write_log(LOG_ERROR, "decode", "main", log_input, "result=failed, reason=write_file_failed");
            //Confirm giải phóng bộ nhớ output
            remove("decoded.txt");
            write_log(LOG_DEBUG, "decode", "main", "filename=decoded.txt", "failed_output_removed_if_exists");
            return 1;
        }

        printf("Saved to file: decoded.txt\n");

        write_log(LOG_INFORMATION, "decode", "main", log_input, "result=success, saved_file=decoded.txt");
        return 0;
    }

    snprintf(log_output, sizeof(log_output), "result=failed, reason=invalid_mode, mode=%s", mode);
    write_log(LOG_ERROR, "cli", "main", log_input, log_output);

    fprintf(stderr, "Error: Invalid mode: %s\n", mode);
    print_usage();
    return 1;
}