#include <xc.h>

// CONFIG
#pragma config FOSC = HS     // Oscillator Selection bits (HS oscillator)
#pragma config WDTE = OFF    // Watchdog Timer Enable bit
#pragma config PWRTE = ON    // Power-up Timer Enable bit
#pragma config BOREN = ON    // Brown-out Reset Enable bit
#pragma config LVP = OFF     // Low-Voltage Programming Disabled
#pragma config CPD = OFF     // Data EEPROM Memory Code Protection
#pragma config WRT = OFF     // Flash Program Memory Write Enable
#pragma config CP = OFF      // Flash Program Memory Code Protection

#define _XTAL_FREQ 20000000

#define CE     RC0
#define CSN    RC1

// Function Prototypes
void initSPI(void);
void nrfWriteRegister(unsigned char reg, unsigned char value);
void nrfWritePayload(unsigned char *data, unsigned char length);
void nrfInit(void);
void nrfSendData(unsigned char *data, unsigned char length);

// Main Function
void main(void) {
    TRISC0 = 0; // CE pin output
    TRISC1 = 0; // CSN pin output
    TRISC3 = 0; // SCK output
    TRISC4 = 1; // SDI input
    TRISC5 = 0; // SDO output

    initSPI();
    nrfInit();

    unsigned char message[5] = {'H', 'E', 'L', 'L', 'O'};

    while (1) {
        nrfSendData(message, 5);
        __delay_ms(1000); // Wait for 1 second
    }
}

// ------------------------ SPI Init ------------------------
void initSPI(void) {
    SSPSTAT = 0x40; // SMP=1, CKE=0
    SSPCON = 0x20;  // SSPEN=1, SPI Master mode, Fosc/4
}

// ------------------------ SPI Write ------------------------
void spiWrite(unsigned char data) {
    SSPBUF = data;
    while (!SSPIF);
    SSPIF = 0;
}

// ------------------------ NRF Write Register ------------------------
void nrfWriteRegister(unsigned char reg, unsigned char value) {
    CSN = 0;
    spiWrite(0x20 | (reg & 0x1F)); // Write command
    spiWrite(value);
    CSN = 1;
}

// ------------------------ Write TX Payload ------------------------
void nrfWritePayload(unsigned char *data, unsigned char length) {
    CSN = 0;
    spiWrite(0xA0); // Write payload command
    for (unsigned char i = 0; i < length; i++) {
        spiWrite(data[i]);
    }
    CSN = 1;
}

// ------------------------ NRF Initialization ------------------------
void nrfInit(void) {
    CE = 0;
    __delay_ms(100);

    nrfWriteRegister(0x00, 0x0A); // CONFIG register: PWR_UP=1, PRIM_RX=0 (TX mode)
    nrfWriteRegister(0x01, 0x00); // Disable auto-ack
    nrfWriteRegister(0x02, 0x01); // Enable data pipe 0
    nrfWriteRegister(0x03, 0x03); // Address width = 5 bytes
    nrfWriteRegister(0x04, 0x04); // Retransmit disabled
    nrfWriteRegister(0x05, 0x02); // RF channel = 2
    nrfWriteRegister(0x06, 0x0F); // Data rate = 1Mbps, 0dBm

    // Set TX address
    CSN = 0;
    spiWrite(0x20 | 0x10); // Write TX_ADDR
    for (int i = 0; i < 5; i++) {
        spiWrite(0xE7); // Sample address: E7E7E7E7E7
    }
    CSN = 1;

    // Set RX_ADDR_P0 (needed for auto ACK even if ACK is disabled)
    CSN = 0;
    spiWrite(0x20 | 0x0A); // Write RX_ADDR_P0
    for (int i = 0; i < 5; i++) {
        spiWrite(0xE7);
    }
    CSN = 1;

    nrfWriteRegister(0x11, 0x05); // Payload size = 5 bytes

    CE = 1;
    __delay_ms(2);
}

// ------------------------ Send Data ------------------------
void nrfSendData(unsigned char *data, unsigned char length) {
    CE = 0;
    nrfWritePayload(data, length);
    CE = 1;
    __delay_us(15); // Minimum 10µs pulse
    CE = 0;
}
