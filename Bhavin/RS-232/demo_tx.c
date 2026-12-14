#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include "rs232.h"

int main()
{
  int cport_nr = 0,        /* /dev/ttyS0 (adjust index if using ttyUSB0, etc.) */
      bdrate = 9600;       /* 9600 baud */
  char mode[] = {'8', 'N', '1', 0};
  int ch;

  if(RS232_OpenComport(cport_nr, bdrate, mode)) {
    printf("Can not open comport\n");
    return(0);
  }

  printf("Type characters and press Enter to send (Ctrl+C to exit):\n");

  while(1) {
    ch = getchar();  /* Waits for user input from keyboard */
    
    if (ch == EOF) {
      break;
    }

    /* Send the single character over serial */
    if(RS232_SendByte(cport_nr, (unsigned char)ch) == 0) {
      if(ch != '\n') {
        printf("Sent: '%c'\n", ch);
      }
    } else {
      printf("Error sending byte\n");
    }
  }

  RS232_CloseComport(cport_nr);
  return(0);
}
