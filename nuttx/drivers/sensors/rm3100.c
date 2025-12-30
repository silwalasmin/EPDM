#include <nuttx/config.h>

#ifdef CONFIG_SENSORS_RM3100

#include <nuttx/sensors/rm3100.h>
#include <nuttx/fs/fs.h>
#include <nuttx/kmalloc.h>
#include <nuttx/signal.h>

#include <errno.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <stdint.h>
#include <debug.h>

struct rm3100_dev_s
{
  FAR struct spi_dev_s *spi;
  uint16_t cycle_count_x;
  uint16_t cycle_count_y;
  uint16_t cycle_count_z;
  float gain_x;
  float gain_y;
  float gain_z;
  float x_axis;
  float y_axis;
  float z_axis;
  float mag;
  int8_t init_count;
};

static int     rm3100_open(FAR struct file *filep);
static int     rm3100_close(FAR struct file *filep);
static ssize_t rm3100_read(FAR struct file *filep, FAR char *buffer,
                           size_t buflen);

static void    rm3100_configspi(FAR struct spi_dev_s *spi);
static void    rm3100_set_cycle_count(FAR struct spi_dev_s *spi);
static void    rm3100_set_cmm(FAR struct spi_dev_s *spi);
static void    rm3100_set_tmrc(FAR struct spi_dev_s *spi);
static uint8_t rm3100_read_reg(FAR struct spi_dev_s *spi, uint8_t reg);
static void    rm3100_read_cycle_count(FAR struct rm3100_dev_s *priv);
static int     rm3100_read_raw(FAR struct rm3100_dev_s *priv);

static const struct file_operations g_rm3100_fops =
{
  .open  = rm3100_open,
  .close = rm3100_close,
  .read  = rm3100_read,
};

static void rm3100_configspi(FAR struct spi_dev_s *spi)
{
  SPI_SETMODE(spi, SPIDEV_MODE0);
  SPI_SETBITS(spi, 8);
  SPI_HWFEATURES(spi, 0);
  SPI_SETFREQUENCY(spi, RM3100_SPI_MAXFREQUENCY);
}

static void rm3100_set_cycle_count(FAR struct spi_dev_s *spi)
{
  SPI_SELECT(spi, SPIDEV_USER(0), false);
  SPI_LOCK(spi, true);
  rm3100_configspi(spi);

  SPI_SELECT(spi, SPIDEV_USER(0), true);
  up_mdelay(2);

  SPI_SEND(spi, RM3100_CCX1_W);
  SPI_SEND(spi, RM3100_CC_DEFAULT_MSB);
  SPI_SEND(spi, RM3100_CC_DEFAULT_LSB);
  SPI_SEND(spi, RM3100_CC_DEFAULT_MSB);
  SPI_SEND(spi, RM3100_CC_DEFAULT_LSB);
  SPI_SEND(spi, RM3100_CC_DEFAULT_MSB);
  SPI_SEND(spi, RM3100_CC_DEFAULT_LSB);

  SPI_SELECT(spi, SPIDEV_USER(0), false);
  SPI_LOCK(spi, false);
  up_mdelay(10);
}

static void rm3100_set_cmm(FAR struct spi_dev_s *spi)
{
  SPI_LOCK(spi, true);
  rm3100_configspi(spi);

  SPI_SELECT(spi, SPIDEV_USER(0), true);
  SPI_SEND(spi, RM3100_CMM);
  SPI_SEND(spi, RM3100_CMM_VAL);
  SPI_SELECT(spi, SPIDEV_USER(0), false);

  SPI_LOCK(spi, false);
}

static void rm3100_set_tmrc(FAR struct spi_dev_s *spi)
{
  SPI_LOCK(spi, true);
  rm3100_configspi(spi);

  SPI_SELECT(spi, SPIDEV_USER(0), true);
  SPI_SEND(spi, RM3100_TMRC);
  SPI_SEND(spi, RM3100_TMRC_VAL);
  SPI_SELECT(spi, SPIDEV_USER(0), false);

  SPI_LOCK(spi, false);
}

static uint8_t rm3100_read_reg(FAR struct spi_dev_s *spi, uint8_t reg)
{
  uint8_t value = 0;

  SPI_SELECT(spi, SPIDEV_USER(0), false);
  SPI_LOCK(spi, true);
  rm3100_configspi(spi);

  SPI_SELECT(spi, SPIDEV_USER(0), true);
  up_mdelay(50);

  SPI_SEND(spi, reg);
  SPI_RECVBLOCK(spi, &value, sizeof(value));

  SPI_SELECT(spi, SPIDEV_USER(0), false);
  SPI_LOCK(spi, false);

  return value;
}

static void rm3100_read_cycle_count(FAR struct rm3100_dev_s *priv)
{
  FAR struct spi_dev_s *spi = priv->spi;

  priv->cycle_count_x = (rm3100_read_reg(spi, RM3100_CCX1_R) << 8) |
                         rm3100_read_reg(spi, RM3100_CCX0_R);
  priv->cycle_count_y = (rm3100_read_reg(spi, RM3100_CCY1_R) << 8) |
                         rm3100_read_reg(spi, RM3100_CCY0_R);
  priv->cycle_count_z = (rm3100_read_reg(spi, RM3100_CCZ1_R) << 8) |
                         rm3100_read_reg(spi, RM3100_CCZ0_R);

  priv->gain_x = 0.3671f * (float)priv->cycle_count_x + 1.5f;
  priv->gain_y = 0.3671f * (float)priv->cycle_count_y + 1.5f;
  priv->gain_z = 0.3671f * (float)priv->cycle_count_z + 1.5f;

  if (priv->init_count < 2)
    {
      printf("Cycle Counts: X=%u, Y=%u, Z=%u\n",
             priv->cycle_count_x, priv->cycle_count_y, priv->cycle_count_z);
      printf("Gains: X=%.4f, Y=%.4f, Z=%.4f\n",
             priv->gain_x, priv->gain_y, priv->gain_z);
      priv->init_count++;
    }
}

static int rm3100_read_raw(FAR struct rm3100_dev_s *priv)
{
  FAR struct spi_dev_s *spi = priv->spi;
  uint8_t data[9];
  uint32_t raw_x;
  uint32_t raw_y;
  uint32_t raw_z;
  int32_t signed_x;
  int32_t signed_y;
  int32_t signed_z;

  SPI_LOCK(spi, true);
  rm3100_configspi(spi);

  SPI_SELECT(spi, SPIDEV_USER(0), true);
  SPI_SEND(spi, RM3100_MX2_W);
  SPI_RECVBLOCK(spi, data, 9);
  SPI_SELECT(spi, SPIDEV_USER(0), false);

  SPI_LOCK(spi, false);

  raw_x = ((uint32_t)data[0] << 16) | ((uint32_t)data[1] << 8) | data[2];
  raw_y = ((uint32_t)data[3] << 16) | ((uint32_t)data[4] << 8) | data[5];
  raw_z = ((uint32_t)data[6] << 16) | ((uint32_t)data[7] << 8) | data[8];

  signed_x = (raw_x & 0x800000) ? (raw_x | 0xff000000) : raw_x;
  signed_y = (raw_y & 0x800000) ? (raw_y | 0xff000000) : raw_y;
  signed_z = (raw_z & 0x800000) ? (raw_z | 0xff000000) : raw_z;

  rm3100_read_cycle_count(priv);

  priv->x_axis = ((float)signed_x / priv->gain_x) * 1000.0f;
  priv->y_axis = ((float)signed_y / priv->gain_y) * 1000.0f;
  priv->z_axis = ((float)signed_z / priv->gain_z) * 1000.0f;
  priv->mag = sqrtf(priv->x_axis * priv->x_axis +
                    priv->y_axis * priv->y_axis +
                    priv->z_axis * priv->z_axis);

  return OK;
}

static int rm3100_open(FAR struct file *filep)
{
  return OK;
}

static int rm3100_close(FAR struct file *filep)
{
  return OK;
}

static ssize_t rm3100_read(FAR struct file *filep, FAR char *buffer,
                           size_t buflen)
{
  FAR struct inode *inode = filep->f_inode;
  FAR struct rm3100_dev_s *priv = inode->i_private;
  FAR float *fbuf;
  int ret;

  if (buflen < sizeof(float) * 4)
    {
      return -EINVAL;
    }

  ret = rm3100_read_raw(priv);
  if (ret < 0)
    {
      return -EIO;
    }

  fbuf = (FAR float *)buffer;
  fbuf[0] = priv->x_axis;
  fbuf[1] = priv->y_axis;
  fbuf[2] = priv->z_axis;
  fbuf[3] = priv->mag;

  return sizeof(float) * 4;
}

int rm3100_register(FAR const char *devpath, FAR struct spi_dev_s *spi)
{
  FAR struct rm3100_dev_s *priv;
  int ret;

  priv = (FAR struct rm3100_dev_s *)kmm_zalloc(sizeof(struct rm3100_dev_s));
  if (priv == NULL)
    {
      return -ENOMEM;
    }

  priv->spi = spi;
  priv->init_count = 0;

  rm3100_set_cycle_count(spi);
  rm3100_set_cmm(spi);
  rm3100_set_tmrc(spi);
  rm3100_read_cycle_count(priv);

  ret = register_driver(devpath, &g_rm3100_fops, 0666, priv);
  if (ret < 0)
    {
      kmm_free(priv);
      return ret;
    }

  return OK;
}

#endif