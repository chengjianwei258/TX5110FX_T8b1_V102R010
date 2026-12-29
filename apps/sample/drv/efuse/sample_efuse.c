
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include "ts_type.h"

#define PATH_OCOTP "/sys/bus/nvmem/devices/ts-ocotp0/nvmem"

#define OCOTP_MAX_WORD_SIZE  16
#define BYTE_OFFSET_OF_PID   13

#define READ_BYTES  (OCOTP_MAX_WORD_SIZE * 4)

void usage(const char *prog)
{
    printf("Usage: %s <read | write <word_index> <hex_value>>\n", prog);
    printf("\n");
    printf("Read eFuse:\n");
    printf("  %s read\n", prog);
    printf("\n");
    printf("Write eFuse (32-bit word write only!):\n");
    printf("  %s write <word_index> <hex_value>\n", prog);
    printf("    word_index - 0 ~ %d\n", OCOTP_MAX_WORD_SIZE - 1);
    printf("    hex_value  - 32-bit value (e.g. 0x12345678)\n");
    printf("\n");
    printf("Example:\n");
    printf("  %s write 13 0x12\n", prog);
    printf("\n");
    printf("Note: Writing to eFuse is irreversible. Double-check before executing!\n");
}

TS_S32 efuse_read(void) 
{
    TS_S32 efuse_fd;
    TS_CHAR ocotp_buff[READ_BYTES];

    efuse_fd = open(PATH_OCOTP, O_RDONLY);
    if (efuse_fd < 0) {
        perror("Failed to open OTPC sysfs file");
        return -1;
    }

    memset(ocotp_buff, 0, sizeof(ocotp_buff));

    if (read(efuse_fd, ocotp_buff, sizeof(ocotp_buff)) < 0) {
        perror("Failed to read OTPC data");
        close(efuse_fd);
        return -1;
    }

    printf("OTPC data (hex):\n");
    for (int i = 0; i < READ_BYTES; i += 16) {
        printf("0x%08x  ", i);
        for (int j = 0; j < 16; j++) {
            if (i + j < READ_BYTES) {
                printf("%02x ", (unsigned char)ocotp_buff[i + j]);
            } else {
                printf("   ");
            }
        }
        printf("\n");
    }

    close(efuse_fd);
    return 0;
}

//Caution with efuse_write operations!!!
TS_S32 efuse_write(TS_S32 word_index, TS_U32 value)
{
    TS_S32 offset = word_index * 4;

    if (word_index < 0 || word_index >= OCOTP_MAX_WORD_SIZE) {
        fprintf(stderr, "Error: Invalid word index. Must be 0 ~ %d\n", OCOTP_MAX_WORD_SIZE - 1);
        return -1;
    }

    int fd = open(PATH_OCOTP, O_WRONLY);
    if (fd < 0) {
        perror("Failed to open efuse for writing");
        return -1;
    }

    if (lseek(fd, offset, SEEK_SET) < 0) {
        perror("lseek failed");
        close(fd);
        return -1;
    }

    if (write(fd, &value, sizeof(value)) != sizeof(value)) {
        perror("Failed to write efuse");
        close(fd);
        return -1;
    }

    printf("Write succeeded: [word_index = %d, offset = 0x%02x] value = 0x%08x\n",
           word_index, offset, value);

    close(fd);
    return 0;
}

TS_S32 main(TS_S32 argc, TS_CHAR *argv[])
{
    if (argc < 2 || strcmp(argv[1], "--help") == 0) {
        usage(argv[0]);
        return 0;
    }

    if (strcmp(argv[1], "read") == 0) {
        return efuse_read();
    }

    if (strcmp(argv[1], "write") == 0) {
        if (argc != 4) {
            fprintf(stderr, "Error: write requires <word_index> and <hex_value>\n");
            usage(argv[0]);
            return -1;
        }

        TS_S32 word_index = atoi(argv[2]);
        TS_U32 value = (TS_U32)strtoul(argv[3], NULL, 0);

        printf("[WARNING] You are about to write to eFuse. This is irreversible!\n");
        printf("Proceeding to write 0x%08x to word %d...\n", value, word_index);

        return efuse_write(word_index, value);
    }

    fprintf(stderr, "Unknown command: %s\n", argv[1]);
    usage(argv[0]);
    return -1;
}

