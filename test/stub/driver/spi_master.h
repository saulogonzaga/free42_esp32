#pragma once
#include <stdint.h>
#define DMA_ATTR
#define ESP_ERROR_CHECK(expr) assert((expr) == 0)
enum {SPI3_HOST=3, SPI_DMA_CH_AUTO=3, SPI_DEVICE_HALFDUPLEX=1, SPI_DEVICE_NO_DUMMY=2, SPI_TRANS_USE_TXDATA=4};
using spi_device_handle_t = int;
struct spi_transaction_t {
    size_t length;
    int flags;
    uint8_t tx_data[4];
    const void *tx_buffer;
};
struct spi_bus_config_t {
    int sclk_io_num,mosi_io_num,miso_io_num,quadwp_io_num,quadhd_io_num;
    int data4_io_num,data5_io_num,data6_io_num,data7_io_num,max_transfer_sz;
};
struct spi_device_interface_config_t {
    int mode,clock_speed_hz,spics_io_num,queue_size,flags;
};
int spi_bus_initialize(int,spi_bus_config_t*,int);
int spi_bus_add_device(int,spi_device_interface_config_t*,spi_device_handle_t*);
int spi_device_polling_transmit(spi_device_handle_t, spi_transaction_t*);
