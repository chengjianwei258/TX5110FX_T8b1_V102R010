
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include "ts_type.h"

#define TEMP_FILE_2 "/sys/bus/iio/devices/iio:device0/in_temp2_input"

void usage(char* prog)
{
    printf("Usage: %s \n", prog);
	printf("\n");
	printf("Example:\n");
	printf("%s \n", prog);
    printf("%s --help\n", prog);

    return;
}

TS_S32 read_temperature(const TS_CHAR *file_path, TS_DOUBLE *temp_in_celsius) {
    TS_S32 t_sensor_fd;
    TS_CHAR buffer[64];
    TS_S32 temperature;

    t_sensor_fd = open(file_path, O_RDONLY);
    if (t_sensor_fd < 0) {
        perror("Failed to open t_sensor file");
        return -1;
    }

    if (read(t_sensor_fd, buffer, sizeof(buffer)) < 0) {
        perror("Failed to read t_sensor value");
        close(t_sensor_fd);
        return -1;
    }

    temperature = atoi(buffer);
    *temp_in_celsius = temperature / 1000.0;

    close(t_sensor_fd);
    return 0;
}

TS_S32 main(int argc, char *argv[]) {
    if (argc >= 2 && strcmp(argv[1], "--help") == 0) {
        usage(argv[0]);
        return 0;
    }

    TS_DOUBLE temp2_in_celsius;

    if (read_temperature(TEMP_FILE_2, &temp2_in_celsius) == 0) {
        printf("Current temperature (in_temp2): %.2f °C\n", temp2_in_celsius);
    }
    return 0;
}

