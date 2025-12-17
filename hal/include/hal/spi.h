#ifndef _SPI_H_
#define _SPI_H_

#include <stdio.h>
#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdbool.h>
#include <sys/ioctl.h>
#include <linux/spi/spidev.h>

void spi_init(void);

int read_ch(int ch);

void spi_cleanup(void);

#endif