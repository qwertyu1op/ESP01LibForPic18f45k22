/*=============================================================================
	File Name:	Rx_PIC18F_ESP01.c  
	Author:		Nihal
	Date:		02/03/2025
	Modified:	None
	© Fanshawe College, 2025

	Description:  ESP01 is TCP client, phone is server
				Pic sends AT command over the UART and ESP response
				read char by char
=============================================================================*/

/* Preprocessor ===============================================================
   Hardware Configuration Bits ==============================================*/
#pragma config FOSC		= INTIO67
#pragma config PLLCFG	= OFF
#pragma config PRICLKEN = ON
#pragma config FCMEN	= OFF
#pragma config IESO		= OFF
#pragma config PWRTEN	= OFF 
#pragma config BOREN	= ON
#pragma config BORV		= 285 
#pragma config WDTEN	= OFF
#pragma config PBADEN	= OFF
#pragma config LVP		= OFF
#pragma config MCLRE	= EXTMCLR

// Libraries ==================================================================
#include <p18f45k22.h>
#include <stdio.h>
#include <stdlib.h>
#include <usart.h>
#include <string.h>

// Constants  =================================================================
#define TRUE	1	
#define FALSE	0	
#define RC1READ RCREG1
#define RC1FLAG PIR1bits.RC1IF

#define ROW1 LATAbits.LATA0 // Row1 pin
#define ROW2 LATAbits.LATA1 // Row 2
#define ROW3 LATAbits.LATA2 // Row 3
#define ROW4 LATAbits.LATA3 // Row 4

#define COL1 PORTAbits.RA4 // Col 1
#define COL2 PORTAbits.RA5 // Col 2
#define COL3 PORTAbits.RA6 // Col 3
#define COL4 PORTAbits.RA7 // Col 4

// Global Variables  ==========================================================
char rcByte,check;
char value[3];

void isr(void);

typedef struct
{
	char txArr[10];//hold last ten TXREG1 vals
	char rxArr[10];//hold last ten RCREG1 vals
	char index;
}check_t;

check_t rxVals;
char at[]="AT\r\n";
char atrst[]="AT+RST\r\n";
char atmode[]="AT+CWMODE=1\r\n";
char atCWJAP[]="AT+CWJAP=\"Galaxy S23 E764\",\"12345678\"\r\n";
char atCIPSTART[]="AT+CIPSTART=\"TCP\",\"12.168.255.70\",8080\r\n";
char atCIPSEND2[]="AT+CIPSEND=4\r\n";
char atCIPCLOSE[]="AT+CIPCLOSE\r\n";
// Functions  =================================================================
void UART_EnableInterrupts(void);
void sendTCP(void);

/*>>> setOscTo4Mhz::: ===========================================================
Author:        Nihal
Date:        24/05/2024
Modified:    None
Desc:        Sets the Osc to 4Mhz and provides us with the stable 16Mhz o/p
Input:         None 
Returns:    None
 ============================================================================*/
void setOscTo4Mhz(void)
{
    OSCCON=0x52; //4MHZ
    while(!OSCCONbits.HFIOFS);
} // eo setOscTo4Mhz::

/*>>> uart1Config: ===========================================================
Author:      Nihal Brarath
Date:        14/06/2024
Modified:    None
Desc:        Initialize the UART 8-bit, no parity and 9600 baud rate
Input:       None 
Returns:     None 
 ============================================================================*/
void uart1Config(void)
{
    SPBRG1=25;
    BAUDCON1=0x40;
    RCSTA1=0x90;
    TXSTA1=0x26;
    
} // eo uart1Config::

/*>>> systemInit: ===========================================================
Author:        Nihal
Date:        07/06/2024
Modified:    None
Desc:        Called once and initializes the PIC
Input:         None
Returns:    None
 ============================================================================*/
void systemInit(void)
{
    setOscTo4Mhz();
    uart1Config();
	UART_EnableInterrupts();
    //intConfig();
} // eo systemInit::

/* >>> readUART: ===========================================================
Author:		NihalB
Date:		09/03/2025
Modified:	None
Desc:		reads value from UART and then tells me if it was OK or error
Input: 		None
Returns:	Just save it in rxVals Struct 	
 ============================================================================*/
char readUART()
{
    //Delay10KTCYx(2000);
	//rc1f goes 1 when there is data to read so wait while
	if(RCSTA1bits.OERR)
	{
		RCSTA1bits.CREN=0;
		RCSTA1bits.CREN=1;
	}
	
	while(!PIR1bits.RC1IF);

	return RCREG1;
}//eo readUART::

void sendData(char* data)
{
    //sprintf(data,"%s",data);
	while (*data) 
	{
    	while (!PIR1bits.TX1IF);  // Wait for the transmit buffer to be empty
    	TXREG1=*data;         // Send the byte
		
	}
	//TXREG1='\0';
}

void UART_EnableInterrupts()
{
    INTCONbits.GIE = 1;     // Enable Global Interrupts
    INTCONbits.PEIE = 1;    // Enable Peripheral Interrupts
    PIE1bits.RC1IE = 1;     // Enable UART Receive Interrupt
    PIR1bits.RC1IF = 0;     // Clear UART Receive Interrupt Flag

	ANSELCbits.ANSC6=0;
	ANSELCbits.ANSC7=0;
	TRISCbits.TRISC7 = 1;  // RX as input
    TRISCbits.TRISC6 = 1;  // TX as output

	/*FOR KEYPAD*/
	ANSELA =0x00;
    LATA   =0x0F;
    TRISA  =0xF0;
}

/*>>> scanKeypad: ===========================================================
Author:      BITO BABU
Date:        4/02/2025
Modified:    NihalB
Desc:        This fucntion scan the keypad.
Input:       None 
Returns:     Key Pressed
 ============================================================================*/
char scanKeypad()
{
	
    ROW1=0;ROW2=ROW3=ROW4=1;
    if(!COL4)
    {
        Delay10KTCYx(1000);
		return 0;
    }
    
	ROW2=0;ROW1=ROW3=ROW4=1;
    if(!COL1)
    {
       sendData(atrst);
    }
    if(!COL2)
    {
        value[2]='1';
    }
    if(!COL3)
    {
        value[2]='2';
    }
    if(!COL4)
    {
        value[2]='\n';
		Delay10KTCYx(1000);
		sendData(atCIPCLOSE);
    }
    
	ROW3=0;ROW1=ROW2=ROW4=1;
    if(!COL2)
    {
        value[0]='2';
    }
    if(!COL3)
    {
        
        value[0]='3';
    }
    if(!COL4)
    {
        value[0]='4';
    }
    
	ROW4=0;ROW2=ROW3=ROW1=1;
    if(!COL1)
    {
        value[1]='9';
    }
    if(!COL2)
    {
        value[1]='8';
    }
    if(!COL3)
    {
        value[1]='7';
    }
    if(!COL4)
    {
        value[1]='5';
    }
	return 1;
}//eo  scanKeypad::

void sendTCP()
{
	sendData(atCIPSTART);
	Delay10KTCYx(2000);
	if((strcmp(rxVals.rxArr,"ERROR"))==0)
	{
		sendData(atrst);
		Delay10KTCYx(2000);
		sendTCP();
	}
	sendData(atCIPSEND2);
	Delay10KTCYx(2000);
	sendData(value);
	sendData(atCIPCLOSE);
	Delay10KTCYx(2000);
}

/*=== MAIN: FUNCTION ==========================================================
 ============================================================================*/
void main( void )
{
	char okay[]="OK";
	char ready[]="ready";//try with \r \n
	char error[]="ERROR";
	char index=0;
	char* find;
	rcByte=TRUE;
	for(index=0;index<10;index++)
	{
		rxVals.rxArr[index]=0;
		rxVals.txArr[index]=0;
	}
	
	systemInit();
	index=1;
	
	sendData(atrst);
	Delay10KTCYx(4000);
	
	sendData(atmode);
	Delay10KTCYx(1000);

	sendData(atCWJAP);
	Delay10KTCYx(5000);

	while(index)
	{
		index=scanKeypad();	
	}
	if(!index)
	{
		sendTCP();
		index=1;
	}
	
	for(index=0;index<10;index++)
	{
		rxVals.rxArr[index]=readUART();
	}
	
	find=strstr(rxVals.rxArr,okay);
	if(find)
	{
		find=0;
		Delay10KTCYx(1000);
	}//CHECK OKAY
		
	find=strstr(rxVals.rxArr,ready);
	if(find)
	{
		find=0;
		Delay10KTCYx(1000);
	}//CHECK READY

	find=strstr(rxVals.rxArr,error);
	if(find)
	{
		find=0;
		Delay10KTCYx(1000);
	}//CHECK ERROR

/* this works for ok only but can be used since most things
respond ok
	while(rcByte)
	{
		while(index)
		{
			index=scanKeypad();	
		}
		if(!index)
		{
			sendTCP();
			index=1;
		}
		
		for(rxVals.index=0;rxVals.index<10;rxVals.index++)
		{
			rxVals.rxArr[rxVals.index]=readUART();
			if(rxVals.rxArr[rxVals.index]=='O'||rxVals.rxArr[rxVals.index]=='I')
			{
				rcByte=2;
			}
			
			if(rcByte==2)
			{	
				if(rxVals.rxArr[rxVals.index]=='K'||rxVals.rxArr[rxVals.index]=='P')
				{
					sendTCP();
					rcByte=4;
					//maybe light an led or on lcd prompt ready to use
				}
			}
			
			
		}
		*/
		
		
	
	
	


	
} // eo main::


