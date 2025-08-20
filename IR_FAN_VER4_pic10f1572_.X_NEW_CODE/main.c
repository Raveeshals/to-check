
/**
  Generated Main Source File

  Company:
    Microchip Technology Inc.

  File Name:
    main.c

  Summary:
    This is the main file generated using PIC10 / PIC12 / PIC16 / PIC18 MCUs

  Description:
    This header file provides implementations for driver APIs for all modules selected in the GUI.
    Generation Information :
        Product Revision  :  PIC10 / PIC12 / PIC16 / PIC18 MCUs - 1.81.4
        Device            :  PIC16F18313
        Driver Version    :  2.00
*/

/*
    (c) 2018 Microchip Technology Inc. and its subsidiaries. 
    
    Subject to your compliance with these terms, you may use Microchip software and any 
    derivatives exclusively with Microchip products. It is your responsibility to comply with third party 
    license terms applicable to your use of third party software (including open source software) that 
    may accompany Microchip software.
    
    THIS SOFTWARE IS SUPPLIED BY MICROCHIP "AS IS". NO WARRANTIES, WHETHER 
    EXPRESS, IMPLIED OR STATUTORY, APPLY TO THIS SOFTWARE, INCLUDING ANY 
    IMPLIED WARRANTIES OF NON-INFRINGEMENT, MERCHANTABILITY, AND FITNESS 
    FOR A PARTICULAR PURPOSE.
    
    IN NO EVENT WILL MICROCHIP BE LIABLE FOR ANY INDIRECT, SPECIAL, PUNITIVE, 
    INCIDENTAL OR CONSEQUENTIAL LOSS, DAMAGE, COST OR EXPENSE OF ANY KIND 
    WHATSOEVER RELATED TO THE SOFTWARE, HOWEVER CAUSED, EVEN IF MICROCHIP 
    HAS BEEN ADVISED OF THE POSSIBILITY OR THE DAMAGES ARE FORESEEABLE. TO 
    THE FULLEST EXTENT ALLOWED BY LAW, MICROCHIP'S TOTAL LIABILITY ON ALL 
    CLAIMS IN ANY WAY RELATED TO THIS SOFTWARE WILL NOT EXCEED THE AMOUNT 
    OF FEES, IF ANY, THAT YOU HAVE PAID DIRECTLY TO MICROCHIP FOR THIS 
    SOFTWARE.
*/

#include "mcc_generated_files/mcc.h"
#include "PIC10_PIC12_HEFlash.h"

#define FAN1 LATAbits.LATA0          //Fan speed level-1(red ra0)
#define FAN2 LATAbits.LATA1          //Fan speed level-2(green ra1)
#define FAN3 LATAbits.LATA2          //Fan speed level-3(red+green=ra0,ra1)
#define FAN4 LATAbits.LATA4          //Fan speed level-4 (blue=ra4)

#define Switch PORTAbits.RA3            //Manual switch

#define ON 1
#define OFF 0

#define Passed 1
#define Failed 0
#define Pressed 1
#define Not_Pressed 0


extern bool Flag_FreCounter; 
uint32_t V_FreequencyCounter_u32 = 0;
static uint32_t V_Freequency_u32 = 0;

static uint32_t time_Scanning_Period = 0;
uint16_t time_Scanning_Period_count = 250; 

static uint32_t time_EEPROM_WRITE_Period = 0;
uint16_t time_EEPROM_WRITE_count = 10; 

#define MIN_RX_FREEQUENCY    15             // Minimum frequency
#define FAN_ADDR 0x0780                     //Non-volatile memory address

bool get_DelayStatus(uint32_t *v_TimerStartingValue_u32r, uint16_t v_TimeDelay_u8r);

void Sensing_Receiver(void);
char Sensing_Validation(void);
unsigned char Old_Fan_status(void);
void FAN_Trigger_CODE(unsigned char fan_status);


/*
                         Main application
 * 
 * 
 */

void main(void)
{
    // initialize the device
    SYSTEM_Initialize();

    // When using interrupts, you need to set the Global and Peripheral Interrupt Enable bits
    // Use the following macros to:

    // Enable the Global Interrupts
    INTERRUPT_GlobalInterruptEnable();

    // Enable the Peripheral Interrupts
    INTERRUPT_PeripheralInterruptEnable();

    // Disable the Global Interrupts
    //INTERRUPT_GlobalInterruptDisable();

    // Disable the Peripheral Interrupts
    //INTERRUPT_PeripheralInterruptDisable();
    
 
    bool V_First_Time_Active = false;   
    unsigned char V_Fan_Status;
    V_Fan_Status = Old_Fan_status();
    
    
    while(1)
    {
         Sensing_Receiver();                                                  // frequency counter 
        if((Sensing_Validation() == Passed)||(Switch==Pressed))   //Check if validation passed 
          {
            if(V_First_Time_Active == true)
            {
             if(V_Fan_Status < 4){                               //Check for previous Fan speed status
                 V_Fan_Status = V_Fan_Status + 1;                //Set Fan Speed status
             }
             else{
                 V_Fan_Status = 0;                             //Set Fan OFF status
             }
             
            V_First_Time_Active = false;                      //unset First_time_Active
            FAN_Trigger_CODE(V_Fan_Status);                   //Trigger Fan at different speeds
          }
        }
         
        else if((Sensing_Validation() == Failed) ||(Switch==Not_Pressed)){          //Check for sensing validation
            V_First_Time_Active=true;                         //Set First_Time_Active 
        }   
         
      if((get_DelayStatus(&time_EEPROM_WRITE_Period,time_EEPROM_WRITE_count)==true)) // delay of 10ms for writing data  
      {
         ReadWrite_HEFlash(1,V_Fan_Status,FAN_ADDR);            // store Fan status in EEPROM                                 
      }
    }
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
 void Sensing_Receiver(void)                                  //Frequency counter
{
    if(Flag_FreCounter == true)
        {
        if(V_FreequencyCounter_u32 == 0)                    
        {
            time_Scanning_Period = 0;
        }
            V_FreequencyCounter_u32++;
            Flag_FreCounter = false;              //intrupt flag=0
        }
    
     if((get_DelayStatus(&time_Scanning_Period,time_Scanning_Period_count)==true))  //Get frequency value every 150ms
        {
            V_Freequency_u32 = V_FreequencyCounter_u32;
            V_FreequencyCounter_u32 = 0;
        }
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
char Sensing_Validation(void)                                                   //validate Frequency count
{            
    if((V_Freequency_u32 >= MIN_RX_FREEQUENCY))
    {
        return Passed;
    }
    else
    {
         return Failed;
    }
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void FAN_Trigger_CODE(unsigned char fan_status)
{                     //RA0       RA1       RA2       RA4
    switch(fan_status){
        case 0x01: {FAN1 = 1; FAN2 = 0; FAN3 = 0; FAN4 = 0;} break; // FAN speed 1 redled=ra0(fan1=1)
            case 0x02: {FAN1 = 1; FAN2 = 1;__delay_us(100);FAN1 = 0; FAN3 = 0; FAN4 = 0;} break; // FAN speed 2 greenled=ra1(fan2=1)
            case 0x03: {FAN2 = 1;FAN1 = 1;  FAN3 = 0; FAN4 = 0;} break; // FAN speed 3 redled+greenled=ra0,ra1(fan1=1,fan2=1)
            case 0x04: {FAN1 = 1;FAN2 = 0;__delay_us(100); FAN4 = 1; __delay_us(100);FAN1 = 0; FAN3 = 0;} break; // FAN speed 4 blueled=ra4(fan4=1)
        default: { FAN4 = 1; FAN1  = 1;__delay_us(100);FAN4 = 0;__delay_us(100);FAN1 = 0;FAN2 = 0;FAN3 = 0;} break; // FAN speed 0
    }
    
    
    
}  
 
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
unsigned char Old_Fan_status(void)
{
    unsigned char V_Fan_status_on = ReadWrite_HEFlash(0,0x00,FAN_ADDR);   // EEPROM read status store in Fan status on
    FAN_Trigger_CODE(V_Fan_status_on);                             
    return V_Fan_status_on;         
}

// End of File
