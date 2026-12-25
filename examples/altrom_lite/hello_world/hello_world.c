#include "../../../sdk/sdk.h"

void main(void){
	watchdog_feed();
	uart_print("Hello World\r\n");
	usb_poll();
	jump(0x70000000);
}
