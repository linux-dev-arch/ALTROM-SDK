#include "../../sdk/sdk.h"

void main(void){
	fb_clear(COL_BLACK);
	fb_flush();
	usb_init();
	int old1=millis();
	int old2=millis();
	int time=millis();
	while(KP_LEFT){
		if((time-old1) >= 500){
                        old1=time;
                        uart_print("500ms\r\n");
                }
		if((time-old2) >= 100){
                        old2=time;
                        uart_print("100ms\r\n");
                }
		time=millis();
		usb_poll();
		watchdog_feed();
	}
	jump(ALTROM_RETURN);
}
