#include "../../sdk/sdk.h"
#define MENU_COUNT 7

#define UI_BG       0x10A2
#define UI_TEXT     0xEF1E
#define UI_ACCENT   0xB5BC

static const char *menu_items[MENU_COUNT] = {
    "File Manager",
    "Calculator",
    "Image Viewer",
    "Settings",
    "About ALTROM",
    "Execute App",
    "Reboot"
};
static void draw_menu_item(int sel,int selected){
	//draw_bmp(menu_icons[sel],10,(40*sel)+10,16,16);
	draw_string12(20,(40*sel)+23,menu_items[sel],UI_TEXT,UI_BG,0,0);
	if(selected){
		fb_round_rect_outline(5,(40*sel)+10,230,40,8,UI_ACCENT);
	}
}

static void draw_menu(int sel){
	fb_clear(UI_BG);
	for(int i=0;i<MENU_COUNT;i++){
		if(sel==i){
			draw_menu_item(i,1);
		}
		else{
			draw_menu_item(i,0);
		}
	}
}

void main(void){
	sd_init();
	fat_mount();
	fb_clear(UI_BG);
	int i=0;
	int selected=0;
	for(;;){
		watchdog_feed();
		draw_menu(selected);
		if(!KP_CENTER_UP&&selected>0){
			selected--;
		}
		if(!KP_CENTER_DOWN&&selected<(MENU_COUNT-1)){
			selected++;
		}
		fb_flush();
		if(!KP_LEFT){
			break;
		}
	}
	jump(ALTROM_RETURN);
}
