#include "hal/spi.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

const char* dev = "/dev/spidev0.0";
uint8_t mode = 0; // SPI mode 0
uint8_t bits = 8;
uint32_t speed = 250000;
int fd = 0;

// Allow module to ensure it has been initialized (once!)
static bool is_initialized = false;

void spi_init(void) 
{
    printf("spi - Initializing\n");
    assert(!is_initialized);
    is_initialized = true;

    fd = open(dev, O_RDWR);

    if (fd < 0) { 
        perror("open"); 
        return; 
    }
        
    if (ioctl(fd, SPI_IOC_WR_MODE, &mode) == -1) { 
        perror("mode");
        return;
    }

    if (ioctl(fd, SPI_IOC_WR_BITS_PER_WORD, &bits) == -1) {
        perror("bpw");
        return; 
    }

    if (ioctl(fd, SPI_IOC_WR_MAX_SPEED_HZ, &speed) == -1){ 
        perror("speed"); 
        return; 
    }

    srand(time(0));
}

int read_ch(int ch) {

    uint8_t tx[3] = { (uint8_t)(0x06 | ((ch & 0x04) >> 2)),(uint8_t)((ch & 0x03) << 6),0x00 };
    uint8_t rx[3] = { 0 };

    struct spi_ioc_transfer tr = {
        .tx_buf = (unsigned long)tx,
        .rx_buf = (unsigned long)rx,
        .len = 3,
        .speed_hz = speed,
        .bits_per_word = 8,
        .cs_change = 0
    };

    if (ioctl(fd, SPI_IOC_MESSAGE(1), &tr) < 1) return -1;

    return ((rx[1] & 0x0F) << 8) | rx[2]; // 12-bit result
}

void spi_cleanup(void)
{
    // Free any memory, close files, ...
    printf("spi - Cleanup\n");
    assert(is_initialized);
    is_initialized = false;

    if (fd >= 0)close(fd);
    fd = 0;
}