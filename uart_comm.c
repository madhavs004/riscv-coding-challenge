#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <errno.h>
#include <poll.h>

// helper function to map integer baud rate to termios constant
speed_t get_baud_rate(int baud) {
    switch(baud) {
        case 9600: return B9600;
        case 19200: return B19200;
        case 38400: return B38400;
        case 57600: return B57600;
        case 115200: return B115200;
        default: 
            printf("Error: Unsupported baud rate %d.\n", baud);
            exit(1);
    }
}

int main(int argc, char *argv[]) {
    // Default params
    const char *device = "/dev/ttyUSB0";
    int baud = 115200;
    
    // Basic cli parsing
    if (argc > 1) {
        device = argv[1];
    }
    if (argc > 2) {
        baud = atoi(argv[2]);
    }

    printf("Starting UART test on %s at %d baud...\n", device, baud);

    // 1. Open UART device
   
    int fd = open(device, O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (fd < 0) {
        perror("Error opening UART device");
        printf("Hint: Check if the device exists and you have permissions (sudo usermod -aG dialout $USER).\n");
        return 1;
    }

    // 2. Configure UART port parameters using termios
    struct termios tty;
    
    // Get current settings
    if (tcgetattr(fd, &tty) != 0) {
        perror("Error getting termios attributes");
        close(fd);
        return 1;
    }

    // Set baud rate
    speed_t speed = get_baud_rate(baud);
    cfsetospeed(&tty, speed);
    cfsetispeed(&tty, speed);

    // 8N1: 8 data bits, No parity, 1 stop bit
    tty.c_cflag = (tty.c_cflag & ~CSIZE) | CS8; 
    tty.c_cflag &= ~PARENB;                     
    tty.c_cflag &= ~CSTOPB;                     
    
    // Ignore modem controls and enable reading
    tty.c_cflag |= (CLOCAL | CREAD);            

    // Disable hardware flow control (RTS/CTS)
    tty.c_cflag &= ~CRTSCTS;

    // Configure for raw mode (no input processing, no echo)
    tty.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG); 
    
    // Disable software flow control (XON/XOFF)
    tty.c_iflag &= ~(IXON | IXOFF | IXANY);         
    
    // Disable special byte handling
    tty.c_iflag &= ~(IGNBRK | BRKINT | PARMRK | ISTRIP | INLCR | IGNCR | ICRNL);
    
    // Raw output
    tty.c_oflag &= ~OPOST;                          

    // We will use poll() for timeouts, so we set pure non-blocking read here
    tty.c_cc[VMIN]  = 0;  
    tty.c_cc[VTIME] = 0; 

    // Apply the configuration
    if (tcsetattr(fd, TCSANOW, &tty) != 0) {
        perror("Error setting termios attributes");
        close(fd);
        return 1;
    }

    printf("UART port configured successfully.\n\n");

    // 3. Transmitting test message
    const char *test_msg = "Hello RISC-V Hardware!\r\n";
    printf("Transmitting: %s", test_msg);
    
    int bytes_written = write(fd, test_msg, strlen(test_msg));
    if (bytes_written < 0) {
        perror("Error writing to UART");
        close(fd);
        return 1;
    }
    
    // Wait until all output is transmitted
    tcdrain(fd);
    printf("Successfully sent %d bytes.\n\n", bytes_written);

    // 4. Receive incoming data
    printf("Listening for incoming data (Timeout set to 2 seconds)...\n");
    
    char read_buf[256];
    int loops = 0;
    
    // Looping for device to respond
    while (loops < 5) {
        // Setup poll structure
        struct pollfd fds[1];
        fds[0].fd = fd;
        fds[0].events = POLLIN; // Request notification when data is ready to be read
        
        // Wait up to 2000 milliseconds
        int poll_result = poll(fds, 1, 2000);

        if (poll_result < 0) {
            perror("Error from poll()");
            break;
        } else if (poll_result == 0) {
            printf("[%d/5] Read timeout... no data received.\n", loops + 1);
        } else {
            // poll() reported data is ready, so read it
            if (fds[0].revents & POLLIN) {
                int bytes_read = read(fd, read_buf, sizeof(read_buf) - 1);
                if (bytes_read < 0) {
                    perror("Error reading from UART");
                    break;
                }
                
                read_buf[bytes_read] = '\0';
                
                printf("[%d/5] Received %d bytes: %s\n", loops + 1, bytes_read, read_buf);
            }
        }
        
        loops++;
    }

    // 5. Clean up
    close(fd);
    printf("\nDone. Port closed.\n");
    
    return 0;
}
