#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include "rs232.h"

int main()
{
  int n,
      cport_nr = 0,        /* /dev/ttyS0 (must match your receiver's port) */
      bdrate = 9600;       /* 9600 baud */
  unsigned char buf[4096];
  char mode[] = {'8', 'N', '1', 0};
  
  FILE *fp;
  int receiving = 0;       /* Flag to track if transfer has started */
  int idle_counter = 0;    /* Counts 10ms intervals of silence */

  /* 1. Open Comport */
  if(RS232_OpenComport(cport_nr, bdrate, mode)) {
    printf("Can not open comport\n");
    return(1);
  }

  /* 2. Open File in binary write mode ("wb" handles both text and binary files safely) */
  fp = fopen("from_manav.txt", "ab");
  if(fp == NULL) {
    printf("Can not open file for writing\n");
    RS232_CloseComport(cport_nr);
    return(1);
  }

  printf("Waiting for incoming file...\n");

  /* 3. Receive bytes and write to file */
  while(1) {
    n = RS232_PollComport(cport_nr, buf, 4095);

    if(n > 0) {
      if(!receiving) {
        printf("Transfer started...\n");
        receiving = 1;
      }
      
      /* Write received chunk of bytes directly to the file */
      fwrite(buf, 1, n, fp);
      idle_counter = 0; /* Reset timeout counter whenever data arrives */
    } 
    else if(receiving) {
      /* Increment idle counter if transfer started but no bytes arrived */
      idle_counter++;
      
      /* 200 * 10ms = 2 seconds of silence -> assume transfer is complete */
      if(idle_counter > 200) {
        printf("Transfer complete.\n");
        break;
      }
    }

    usleep(10000);  /* Sleep for 10ms */
  }

  /* 4. Close the file */
  fclose(fp);
  printf("File saved and closed.\n");

  /* 5. Close the comport */
  RS232_CloseComport(cport_nr);
  printf("Comport closed.\n");

  return(0);
}
