#ifndef _VARIANT_DAISY_SEED_H_
#define _VARIANT_DAISY_SEED_H_

#ifdef __cplusplus
extern "C" {
#endif

/* Pins */
#define NUM_DIGITAL_PINS        30
#define NUM_ANALOG_INPUTS       8

/* SPI */
#define PIN_SPI_SS              PA_4
#define PIN_SPI_MOSI            PB_5
#define PIN_SPI_MISO            PB_4
#define PIN_SPI_SCK             PG_11

/* I2C */
#define PIN_WIRE_SDA            PB_9
#define PIN_WIRE_SCL            PB_8

/* UART */
#define PIN_SERIAL_RX           PB_7
#define PIN_SERIAL_TX           PB_6

#ifdef __cplusplus
}
#endif

#endif /* _VARIANT_DAISY_SEED_H_ */

