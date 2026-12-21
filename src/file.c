typedef struct read_entire_file_result {
    String content;
    Platform_File_Read_Status status;
    int error_number;
    bool error;
} Read_Entire_File_Result;

Read_Entire_File_Result read_file_with_options(String filename, Allocator allocator, bool reject_binary) {
    char *cstring                    = to_cstring_with_allocator(filename, temporary_allocator);
    String content                   = { 0 };
    int error_number                 = 0;
    Platform_File_Read_Status status = platform_read_text_file(cstring, allocator, reject_binary, &content, &error_number);

    return (Read_Entire_File_Result) {
        .content      = content,
        .status       = status,
        .error_number = error_number,
        .error        = (status != PLATFORM_FILE_READ_OK),
    };
}

Read_Entire_File_Result read_entire_file_with_allocator(String filename, Allocator allocator) {
    return read_file_with_options(filename, allocator, false);
}

Read_Entire_File_Result read_entire_file(String filename) {
    return read_entire_file_with_allocator(filename, default_allocator);
}

Read_Entire_File_Result read_text_file_with_allocator(String filename, Allocator allocator) {
    return read_file_with_options(filename, allocator, true);
}

Read_Entire_File_Result read_text_file(String filename) {
    return read_text_file_with_allocator(filename, default_allocator);
}

const char *get_file_read_error_reason(Platform_File_Read_Status status, int error_number) {
    switch (status) {
        case PLATFORM_FILE_READ_BINARY:
            return "Binary files cannot be opened";

        case PLATFORM_FILE_READ_TOO_LARGE:
            return "File exceeds the 2 GiB maximum size";

        case PLATFORM_FILE_READ_IS_DIRECTORY:
            return "Path is a directory";

        case PLATFORM_FILE_READ_NOT_REGULAR_FILE:
            return "Path is not a regular file";

        case PLATFORM_FILE_READ_NOT_FOUND:
            return "File does not exist";

        case PLATFORM_FILE_READ_PERMISSION_DENIED:
            return "Permission denied";

        case PLATFORM_FILE_READ_OK:
        case PLATFORM_FILE_READ_ERROR:
        default: {
            if (error_number != 0) {
                const char *reason = strerror(error_number);

                if (reason != NULL && reason[0] != '\0') {
                    return reason;
                }
            }

            return "Could not read file";
        }
    }
}
