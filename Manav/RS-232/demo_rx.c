#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include "rs232.h"

int main()
{
  int i, n,
      cport_nr = 0,        /* /dev/ttyS0 (must match your receiver's port) */
      bdrate = 9600;       /* 9600 baud */
  unsigned char buf[4096];
  char mode[] = {'8', 'N', '1', 0};

  if(RS232_OpenComport(cport_nr, bdrate, mode)) {
    printf("Can not open comport\n");
    return(0);
  }

  printf("Listening for incoming characters...\n");

  while(1) {
    n = RS232_PollComport(cport_nr, buf, 4095);

    if(n > 0) {
      for(i = 0; i < n; i++) {
        if(buf[i] == '\n') {
          printf("Received: [Enter/Newline]\n");
        } else {
          printf("Received: '%c'\n", buf[i]);
        }
      }
      fflush(stdout); /* Ensure immediate printing to terminal */
    }

    usleep(10000);  /* Sleep for 10ms for faster response */
  }

  RS232_CloseComport(cport_nr);
  return(0);
}
