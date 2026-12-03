#include <stdint.h>
#include <stddef.h>

#include <avr/io.h>

#include <util/delay.h>
#include <util/twi.h>

#include "hedera.h"

#define LIDAR_ADDR ( 0x29 )

uint16_t LIDAR_get(void){
  if (!TWI_available()) { return -1; }

  uint8_t buf[2] = {0};
  
  if (!TWI_start(LIDAR_ADDR, TW_WRITE)){
    TWI_write(0x00); TWI_write(0x62);
    TWI_readinto(LIDAR_ADDR, buf, sizeof(buf), TWI_START, TWI_STOP);
    while( !TWI_available() ){}
  }

  return (uint16_t)( ((buf[0]<<8)|(buf[1]))>>7 ); // Format 9.7, erase the fractional part for result in mm
}

void __attribute__((constructor)) LIDAR_init(void){
  static const __flash uint8_t cmd[][3] = { // VL6180X
    {0x00, 0x1B, 16, }, // SYSRANGE_INTERMEASUREMENT_PERIOD (0-254) -> [10(n+1)] ms
    {0x00, 0x1C, 63, }, // SYSRANGE_MAX_CONVERGENCE_TIME (0-63) -> ms
    {0x00, 0x31, 128, }, // SYSRANGE_VHV_REPEAT_RATE
    {0x01, 0x0A, 48, }, // READOUT_AVERAGING_SAMPLE_PERIOD
    {0x00, 0x18, 0x03, }, // SYSRANGE_START -> STOP
  };

  static const __flash uint8_t rst[][3] = { // ST AN4545
		{0x02, 0x07, 0x01,},
		{0x02, 0x08, 0x01,},
		{0x00, 0x96, 0x00,},
		{0x00, 0x97, 0xfd,},
		{0x00, 0xe3, 0x01,},
		{0x00, 0xe4, 0x03,},
		{0x00, 0xe5, 0x02,},
		{0x00, 0xe6, 0x01,},
		{0x00, 0xe7, 0x03,},
		{0x00, 0xf5, 0x02,},
		{0x00, 0xd9, 0x05,},
		{0x00, 0xdb, 0xce,},
		{0x00, 0xdc, 0x03,},
		{0x00, 0xdd, 0xf8,},
		{0x00, 0x9f, 0x00,},
		{0x00, 0xa3, 0x3c,},
		{0x00, 0xb7, 0x00,},
		{0x00, 0xbb, 0x3c,},
		{0x00, 0xb2, 0x09,},
		{0x00, 0xca, 0x09,},
		{0x01, 0x98, 0x01,},
		{0x01, 0xb0, 0x17,},
		{0x01, 0xad, 0x00,},
		{0x00, 0xff, 0x05,},
		{0x01, 0x00, 0x05,},
		{0x01, 0x99, 0x05,},
		{0x01, 0xa6, 0x1b,},
		{0x01, 0xac, 0x3e,},
		{0x01, 0xa7, 0x1f,},
		{0x00, 0x30, 0x00,},
  };
  
  DDRB |= (1<<PB4); // Connected to GPIO

  PORTB &= ~(1<<PB4);
  _delay_ms(5);
  PORTB |= (1<<PB4);
  _delay_ms(5);
  
  if (!TWI_start(LIDAR_ADDR, TW_WRITE)){
    uint8_t hold = 0x00;

    TWI_write(0x00); TWI_write(0x16); // FRESH_OUT_OF_RESET
    TWI_start(LIDAR_ADDR, TW_READ);
    TWI_read_nack(&hold);
    
    if (hold == 0x01){
      for (int8_t i=0; i<sizeof(rst)/sizeof(rst[0]); i++) {
        TWI_start(LIDAR_ADDR, TW_WRITE);
        for (int8_t j=0; j<sizeof(rst[0]); j++) {
          TWI_write(rst[i][j]);
        }
      }
      TWI_start(LIDAR_ADDR, TW_WRITE);
      TWI_write(0x00); TWI_write(0x16); TWI_write(0x00);
    }

    for (int8_t i=0; i<sizeof(cmd)/sizeof(cmd[0]); i++) {
      TWI_start(LIDAR_ADDR, TW_WRITE);
      for (int8_t j=0; j<sizeof(cmd[0]); j++) {
        TWI_write(cmd[i][j]);
      }
    }
  }

  TWI_stop();

  return;
}
