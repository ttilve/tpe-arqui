#include <rtc.h>
#include <lib.h>

#define RTC_ADDRESS_PORT 0x70
#define RTC_DATA_PORT    0x71

#define RTC_SECONDS  0x00
#define RTC_MINUTES  0x02
#define RTC_HOURS    0x04
#define RTC_DAY      0x07
#define RTC_MONTH    0x08
#define RTC_YEAR     0x09
#define RTC_STATUS_A 0x0A
#define RTC_STATUS_B 0x0B

#define UPDATE_IN_PROGRESS 0x80   // bit 7 del registro A
#define HOURS_24_MODE      0x02   // bit 1 del registro B (si esta en 0, la hora va de 1 a 12)
#define BINARY_MODE        0x04   // bit 2 del registro B (si esta en 0, los valores vienen en BCD)
#define PM_FLAG            0x80   // bit 7 de la hora en modo 12 horas: 1 = PM

static uint8_t readRegister(uint8_t reg) {
	outb(RTC_ADDRESS_PORT, reg);    // elijo el registro
	return inb(RTC_DATA_PORT);      // leo su valor
}

static uint8_t bcdToBinary(uint8_t bcd) {
	return (bcd >> 4) * 10 + (bcd & 0x0F);   // decena * 10 + unidad
}

void rtc_getTime(rtc_time_t * t) {
	while (readRegister(RTC_STATUS_A) & UPDATE_IN_PROGRESS)
		;                            // espero a que no este actualizando

	uint8_t seconds = readRegister(RTC_SECONDS);
	uint8_t minutes = readRegister(RTC_MINUTES);
	uint8_t hours   = readRegister(RTC_HOURS);
	uint8_t day     = readRegister(RTC_DAY);
	uint8_t month   = readRegister(RTC_MONTH);
	uint8_t year    = readRegister(RTC_YEAR);

	uint8_t statusB = readRegister(RTC_STATUS_B);
	uint8_t pm = hours & PM_FLAG;    // en modo 12 horas el bit 7 dice si es PM
	hours &= ~PM_FLAG;               // lo saco antes de convertir

	if (!(statusB & BINARY_MODE)) {
		seconds = bcdToBinary(seconds);
		minutes = bcdToBinary(minutes);
		hours   = bcdToBinary(hours);
		day     = bcdToBinary(day);
		month   = bcdToBinary(month);
		year    = bcdToBinary(year);
	}

	if (!(statusB & HOURS_24_MODE)) {    // modo 12 horas: lo paso a 0-23
		if (hours == 12)
			hours = 0;                   // 12 AM es la hora 0
		if (pm)
			hours += 12;
	}

	t->seconds = seconds;
	t->minutes = minutes;
	t->hours   = hours;
	t->day     = day;
	t->month   = month;
	t->year    = 2000 + year;
}