#ifndef __INCLUDE_NUTTX_SENSORS_RM3100_H
#define __INCLUDE_NUTTX_SENSORS_RM3100_H

#include <nuttx/config.h>
#include <nuttx/spi/spi.h>

#ifdef __cplusplus
extern "C"
{
#endif

#define RM3100_CCX1_W        0x04
#define RM3100_CCX0_W        0x05
#define RM3100_CCY1_W        0x06
#define RM3100_CCY0_W        0x07
#define RM3100_CCZ1_W        0x08
#define RM3100_CCZ0_W        0x09

#define RM3100_CCX1_R        0x84
#define RM3100_CCX0_R        0x85
#define RM3100_CCY1_R        0x86
#define RM3100_CCY0_R        0x87
#define RM3100_CCZ1_R        0x88
#define RM3100_CCZ0_R        0x89

#define RM3100_CC_DEFAULT_MSB  0x00
#define RM3100_CC_DEFAULT_LSB  0x64

#define RM3100_POLL          0x00
#define RM3100_CMM           0x01
#define RM3100_CMM_VAL       0x79
#define RM3100_TMRC          0x0B
#define RM3100_TMRC_VAL      0x92

#define RM3100_MX2           0xA4
#define RM3100_MX1           0xA5
#define RM3100_MX0           0xA6
#define RM3100_MY2           0xA7
#define RM3100_MY1           0xA8
#define RM3100_MY0           0xA9
#define RM3100_MZ2           0xAA
#define RM3100_MZ1           0xAB
#define RM3100_MZ0           0xAC

#define RM3100_MX2_W         0x24

#define RM3100_SPI_MAXFREQUENCY  320000

struct rm3100_data_s
{
  float x;
  float y;
  float z;
  float mag;
};

int rm3100_register(FAR const char *devpath, FAR struct spi_dev_s *spi);

#ifdef __cplusplus
}
#endif

#endif