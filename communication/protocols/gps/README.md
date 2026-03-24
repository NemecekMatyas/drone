GPS - Jedná se o modul gps-NEO-7M. Je nastaven na satelity GPS, tedy global positioning system. 


PINOUT - používám STM32F407G-DISCOVERY board1 - uart6

pinout je tedy:
    GND -> GND
    VCC -> 3V
    RX -> PC6
    TX -> PC7

Co se týče nastavení CubeMX
    USART6 - BR - 115200, vše ostatní default, NVIC interrut enabled

main.c soubor



