////////////////////////////////////////
//  menu.c                            //
//  Created on: 2026-06-01            //
//  Author:    Gerjan Dekker          //
//  Author:    Robin Pronk            //
//  Author:    Thijs Rombout          //
////////////////////////////////////////

#include "stdio.h"
#include "Menu.h"
#include "encoder_KY040.h"
#include "oled_ssd1309.h"
#include "distance.h"
#include "temp_p3t1755.h"
#include "unixDecode.h"

// -----------------------------------------------------------------------------
// Menu state variables
// -----------------------------------------------------------------------------

menu_t current_menu = menu_start;// Currently selected menu
state_menu_t current_state_menu = state_menu_start;// Current state within the selected menu
uint32_t last_menu = 0;// Timestamp of the last menu update
volatile uint8_t inside_menu = 0;// Indicates whether the user is currently inside a menu

// -----------------------------------------------------------------------------
// variables
// -----------------------------------------------------------------------------

// Stores the previous distance sensor state
uint8_t last_state_distance = 0;

// Stores the previous button press count of the rotary encoder
uint8_t last_button_count = 0;

float last_temp = 0;// Last measured temperature value
uint8_t Reference_temperature = 26;// Reference temperature for temperature warning [°C]
uint8_t update_counter = 0;// Counter used to limit display update frequency
uint8_t last_second = 0;// Stores the last displayed second to prevent unnecessary updates

// -----------------------------------------------------------------------------
// Display text buffers
// -----------------------------------------------------------------------------

char temp_char_buffer[20];// Buffer used for displaying temperature values
char distance_char_buffer[20];// Buffer for displaying measured distance
char oled_our[20];// Buffer for displaying author names
char oled_date[20];// Buffer for displaying date information
char oled_data[20];// Buffer for displaying Unix data


void menu_handler (void){
    enco_to_menu();

    // Handle menu state transitions and display updates
    if(current_state_menu == state_menu){   
        switch (current_menu) {
            case menu_start:// lets the user see that they are in the start menu and then waits for the button to be released to enter the start menu.
                if (current_menu != last_menu){
                menu_start_display();
                oled_update();
                last_menu = current_menu;
                printf("you are in menu start\n");
                }
                
                // Check if the button is pressed to enter the start menu
                if((button_count) != 0){
                    current_state_menu = state_menu_start;
                    inside_menu = 1;
                    update_counter = 1;
                }
                break;
            case menu_temp:// lets the user see that they are in the temperature menu and then waits for the button to be released to enter the temperature menu.
                if (current_menu != last_menu){
                menu_temp_display();   
                oled_update();
                last_menu = current_menu;             
                printf("you are in menu temp\n");
                }
                
                // Check if the button is pressed to enter the temperature menu
                if((button_count) != 0){
                    current_state_menu = state_menu_temp;
                    inside_menu = 1;
                    update_counter = 1;
                }
                break;
            case menu_names:// lets the user see that they are in the names menu and then waits for the button to be released to enter the names menu.
                if (current_menu != last_menu){
                menu_names_display();
                oled_update();
                last_menu = current_menu;
                printf("you are in menu names\n");
                }

                // Check if the button is pressed to enter the ultrasonic menu
                if((button_count) != 0){
                    current_state_menu = state_menu_names;
                    inside_menu = 1;
                    update_counter = 1;
                }
                break;
            case menu_time:// lets the user see that they are in the time menu and then waits for the button to be released to enter the time menu.
                if (current_menu != last_menu){
                menu_time_display();
                oled_update();
                last_menu = current_menu;
                printf("you are in menu time\n");
                }

                // Check if the button is pressed to enter the time menu
                if((button_count) != 0){
                    current_state_menu = state_menu_time;
                    inside_menu = 1;
                    update_counter = 1;
                }
                break;
                    default:
                break;
        }
    }    

    if(current_state_menu != state_menu){
        switch(current_state_menu){
            case state_menu_start:// This is the start menu where displayed some picture.

                //First time entering the menu, display the start layout.
                if(update_counter == 1){
                    printf("inside start");
                    oled_drawbitmap(A_sign);
                    oled_update();
                    update_counter = 0;
                }
            
                if(button_count == 0){
                    current_state_menu = state_menu;
                    last_menu = menu_start;
                    inside_menu = 0;
                }
                break;
            case state_menu_temp:// handle the temperature measurement
                //meet en display de temperatuur elke 30s 
                if((ms % 5000) == 0){
                    display_temperature();
                }

                // Update the temperature display every time the temperature changes
                if(last_temp != temperature){
                    oled_update();
                    last_temp = temperature;
                }

                //First time entering the menu, display the temperature layout.
                if(update_counter == 1){
                    printf("inside temp");
                    oled_drawbitmap(temperature_display);
                    oled_putstring(1,5,"Temperatuur.");
                    display_temperature();
                    oled_update();
                    update_counter = 0;
                }

                // Check if the button is released to go back to the main menu
                if(button_count == 0){
                    current_state_menu = state_menu;
                    last_menu = menu_start;
                    inside_menu = 0;
                }
                break;
            case state_menu_names:// handle the distance measurement and display the corresponding name
                handle_distance();
                
                // Update the display based on the distance value
                if(last_state_distance != state_distance){
                    display_names();
                }
                
                // Update the distance display every time the distance changes
                if (last_state_distance != state_distance){
                    oled_update();
                    last_state_distance = state_distance;
                }

                 //First time entering the menu, display the ultrasonic layout.
                if(update_counter == 1){
                    printf("inside names");
                    oled_drawbitmap(ultrasoon_UI);
                    oled_putstring(1,1,"Ultrasonic Names");
                    oled_update();
                    update_counter = 0;
                }                
                
                // Check if the button is released to go back to the main menu
                if(button_count == 0){
                    current_state_menu = state_menu;
                    last_menu = menu_start;
                    inside_menu = 0;
                }
                break;
            case state_menu_time:
                display_time();

                // Update the time display every time the time changes
                if(local.second != last_second){
                    oled_update();
                    last_second = local.second;
                }

                //First time entering the menu, display the clock layout.
                if(update_counter == 1){
                    printf("inside time");
                    oled_clearscreen();
                    oled_drawbitmap(Klok_Layout);
                    oled_update();
                    update_counter = 0;
                }
                
                // Check if the button is released to go back to the main menu
                if(button_count == 0){
                    current_state_menu = state_menu;
                    last_menu = menu_start;
                    inside_menu = 0;
                }
                break;
            default:
                break;
        }
    }
}   

// This function handles the encoder input and updates the current menu accordingly.
void enco_to_menu (void){
    {
    if(count < 0)
    {
        count = menu_count - 1;
    }

    if(count >= menu_count)
    {
        count = 0;
    }

    current_menu = (menu_t)count;
}
}

void menu_start_display(void){
    oled_clearscreen();
    oled_drawbitmap(Menu_128x64);
    oled_putstring(1, 4, "Time");
    oled_settextinverse(1);
    oled_putstring(3, 26, "Start");
    oled_settextinverse(0);
    oled_putstring(1,48,"Temperature");
}
void menu_temp_display(void){
    oled_clearscreen();
    oled_drawbitmap(Menu_128x64);
    oled_putstring(1, 4, "Start");
    oled_settextinverse(1);
    oled_putstring(3, 26, "Temperature");
    oled_settextinverse(0);
    oled_putstring(1,48,"Author Names");
}

void menu_names_display(void){
    oled_clearscreen();
    oled_drawbitmap(Menu_128x64);
    oled_putstring(1, 4, "Temperature");
    oled_settextinverse(1);
    oled_putstring(3, 26, "Author Names");
    oled_settextinverse(0);
    oled_putstring(1,48,"Time");
}

void menu_time_display(void){
    oled_clearscreen();
    oled_drawbitmap(Menu_128x64);
    oled_putstring(1, 4, "Author Names");
    oled_settextinverse(1);
    oled_putstring(3, 26, "Time");
    oled_settextinverse(0);
    oled_putstring(1,48,"Start");
}

void display_temperature (void){
    p3t1755_get_temperature();

    sprintf(temp_char_buffer,"%.2f",temperature);
    oled_clearscreen();

    // Display a warning bitmap if the temperature exceeds the reference temperature, otherwise display the normal temperature bitmap
    if (temperature > Reference_temperature){
        oled_drawbitmap(temperature_display_warning);
        oled_putstring(1,5,"Temperature.");
        oled_putstring(1,20,"to hot!");
    } else {
        oled_drawbitmap(temperature_display);
        oled_putstring(1,5,"Temperature.");
    }

    // Display the temperature value in a larger font
    oled_setfont(Monospaced_bold_24);
    oled_putstring(1,30,temp_char_buffer);// Display the temperature value
    oled_setfont(Monospaced_plain_10);
}

void display_time(void){
    // Display the current date and time on the OLED display
    sprintf(oled_date,"%02d-%02d-%04d", local.day, local.month, local.year);
    oled_putstring(34,2,oled_date); // Date

    // Display the time in a larger font
    oled_setfont(Dialog_plain_12);//change font for time display
    sprintf(oled_our,"%02d:%02d:%02d", local.hour, local.minute, local.second);
    oled_putstring(35,18, oled_our);// Time 
    
    oled_setfont(Monospaced_plain_10);//change back to the normal font for the rest of the display
}

void display_names(void){
    switch(state_distance){
        case 1:// Gerjan Dekker distance less than 10 cm
            oled_clearscreen();
            oled_drawbitmap(ultrasoon_UI);
            oled_putstring(1,1,"Ultrasonic Names");
            oled_putstring(6,45,"Gerjan Dekker");
            sprintf(distance_char_buffer,"%lu cm",distance);
            oled_putstring(44,20,distance_char_buffer);
            break;
        case 2:// Mathijs Rombout distance between 10 and 20 cm
            oled_clearscreen();
            oled_drawbitmap(ultrasoon_UI);
            oled_putstring(1,1,"Ultrasonic Names");
            oled_putstring(6,45,"Mathijs Rombout");
            sprintf(distance_char_buffer,"%lu cm",distance);
            oled_putstring(44,20,distance_char_buffer);
            break;
        case 3:// Robin Pronk distance between 20 and 30 cm
            oled_clearscreen();
            oled_drawbitmap(ultrasoon_UI);
            oled_putstring(1,1,"Ultrasonic Names");
            oled_putstring(6,45,"Robin Pronk");
            sprintf(distance_char_buffer,"%lu cm",distance);
            oled_putstring(44,20,distance_char_buffer);
            break;
        default:
            break;
    }
}
