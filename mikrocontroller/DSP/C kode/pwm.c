#include <avr/io.h>

void initpwm() {
    // fast pwm mode 8bit non inverting ps 1
    TCCR1A|=(1<<WGM10)|(1<<COM1A1);
    TCCR1B|=(1<<WGM12)|(1<<CS10);
    DDRB|=(1<<DDB5); // pwm signal as output
}

void setOCR(char ocr) {
    OCR1AL=ocr;
}
