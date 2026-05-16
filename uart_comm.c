
/*
 * UART Communication Program using termios API
 *
 * Features:
 * - Configure UART parameters
 * - Send a test message
 * - Receive data using select() timeout
 * - Handle errors gracefully
 *
 * Example Device:
 *   /dev/ttyUSB0
 *   /dev/ttyS0
 *
 * Build:
 *   gcc uart_comm.c -o uart_comm
 *
 * Run:
 *   ./uart_comm /dev/ttyUSB0
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <termios.h>
#include <sys/select.h>

#define BUFFER_SIZE 256

/*
 * Function to configure UART settings
 */
int configure_uart(int fd)
{
    struct termios tty;

    /* Get current UART settings */
    if (tcgetattr(fd, &tty) != 0)
    {
        perror("Error getting terminal attributes");
        return -1;
    }

    /*
     * Configure baud rate
     * Here we use 9600 baud
     */
    cfsetispeed(&tty, B9600);
    cfsetospeed(&tty, B9600);

    /*
     * Configure:
     * 8 data bits
     * No parity
     * 1 stop bit
     */
    tty.c_cflag &= ~PARENB;   // No parity
    tty.c_cflag &= ~CSTOPB;   // 1 stop bit
    tty.c_cflag &= ~CSIZE;
    tty.c_cflag |= CS8;       // 8 bits

    /*
     * Enable receiver and local mode
     */
    tty.c_cflag |= (CLOCAL | CREAD);

    /*
     * Disable hardware flow control
     */
    tty.c_cflag &= ~CRTSCTS;

    /*
     * Raw input mode
     */
    tty.c_lflag = 0;
    tty.c_oflag = 0;
    tty.c_iflag = 0;

    /*
     * Apply settings immediately
     */
    if (tcsetattr(fd, TCSANOW, &tty) != 0)
    {
        perror("Error setting terminal attributes");
        return -1;
    }

    return 0;
}

int main(int argc, char *argv[])
{
    int fd;
    char *device;
    const char *message = "Hello from UART!\n";
    char buffer[BUFFER_SIZE];

    /*
     * Check command line arguments
     */
    if (argc != 2)
    {
        printf("Usage: %s <UART_DEVICE>\n", argv[0]);
        printf("Example: %s /dev/ttyUSB0\n", argv[0]);
        return EXIT_FAILURE;
    }

    device = argv[1];

    /*
     * Open UART device
     */
    fd = open(device, O_RDWR | O_NOCTTY);

    if (fd < 0)
    {
        perror("Failed to open UART device");
        return EXIT_FAILURE;
    }

    printf("UART device opened successfully: %s\n", device);

    /*
     * Configure UART
     */
    if (configure_uart(fd) != 0)
    {
        close(fd);
        return EXIT_FAILURE;
    }

    printf("UART configured successfully\n");

    /*
     * Send test message
     */
    int bytes_written = write(fd, message, strlen(message));

    if (bytes_written < 0)
    {
        perror("UART write failed");
        close(fd);
        return EXIT_FAILURE;
    }

    printf("Sent message: %s\n", message);

    /*
     * Wait for incoming data using select()
     */
    fd_set readfds;
    struct timeval timeout;

    FD_ZERO(&readfds);
    FD_SET(fd, &readfds);

    /*
     * Timeout = 5 seconds
     */
    timeout.tv_sec = 5;
    timeout.tv_usec = 0;

    printf("Waiting for incoming data...\n");

    int activity = select(fd + 1, &readfds, NULL, NULL, &timeout);

    if (activity < 0)
    {
        perror("select() failed");
        close(fd);
        return EXIT_FAILURE;
    }
    else if (activity == 0)
    {
        printf("Timeout: No data received within 5 seconds\n");
    }
    else
    {
        /*
         * Read received data
         */
        int bytes_read = read(fd, buffer, BUFFER_SIZE - 1);

        if (bytes_read < 0)
        {
            perror("UART read failed");
            close(fd);
            return EXIT_FAILURE;
        }

        buffer[bytes_read] = '\0';

        printf("Received Data:\n%s\n", buffer);
    }

    /*
     * Close UART device
     */
    close(fd);

    printf("UART device closed successfully\n");

    return EXIT_SUCCESS;
}
