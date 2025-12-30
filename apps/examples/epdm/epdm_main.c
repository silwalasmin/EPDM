#include <nuttx/config.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <math.h>
#include <termios.h>

#define MAG_DEVICE    "/dev/mag0"
#define UART_DEVICE   "/dev/ttyS1"
#define BAUD_RATE     B115200
#define UPDATE_MS     100

int main(int argc, char *argv[])
{
  int mag_fd;
  int uart_fd;
  float data[4];
  char buf[128];
  struct termios tio;

  mag_fd = open(MAG_DEVICE, O_RDONLY);
  if (mag_fd < 0)
    {
      printf("Failed to open %s: %d\n", MAG_DEVICE, errno);
      return -1;
    }

  uart_fd = open(UART_DEVICE, O_WRONLY);
  if (uart_fd < 0)
    {
      printf("Failed to open %s: %d\n", UART_DEVICE, errno);
      close(mag_fd);
      return -1;
    }

  tcgetattr(uart_fd, &tio);
  cfsetspeed(&tio, BAUD_RATE);
  tio.c_cflag = CS8 | CLOCAL;
  tcsetattr(uart_fd, TCSANOW, &tio);

  printf("EPDM started. Reading from %s, output to %s\n", MAG_DEVICE, UART_DEVICE);

  while (1)
    {
      ssize_t ret = read(mag_fd, data, sizeof(data));
      if (ret == sizeof(data))
        {
          int len = snprintf(buf, sizeof(buf),
                             "Mag: X=%.2f Y=%.2f Z=%.2f |B|=%.2f mG\r\n",
                             data[0], data[1], data[2], data[3]);
          write(uart_fd, buf, len);
          printf("Mag: X=%.2f Y=%.2f Z=%.2f |B|=%.2f mG\n",
                 data[0], data[1], data[2], data[3]);
        }
      usleep(UPDATE_MS * 1000);
    }

  close(mag_fd);
  close(uart_fd);
  return 0;
}