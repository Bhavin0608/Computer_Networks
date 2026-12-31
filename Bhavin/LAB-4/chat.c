#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include "rs232.h"
#include <pthread.h>
int cport_nr=0, bdrate=9600;

void* transmit() {
    while(1) { 
        char ch;
        ch = getchar();
        if(RS232_SendByte(cport_nr, (unsigned char) ch) == 0) {
            if(ch == '\n') {
                printf("Bhavin Sent:");
            }
        } 
        else {
            printf("Error Sending Byte");
        }
    }
}

void* receive() {
    int n;
    while(1){
        unsigned char buf[4096];
        n = RS232_PollComport(cport_nr, buf, 4095);
        if(n > 0){
            printf("Manav: %s\n", buf);
        }
        fflush(stdout);
        usleep(100000);
    }
}

int main() {
    char mode[]={'8','N','1',0};

    if(RS232_OpenComport(cport_nr, bdrate, mode)){
        printf("Can not open comport\n");
        return(0);
    }

    pthread_t t1, t2;
    pthread_create(&t1, NULL, transmit, NULL);
    pthread_create(&t2, NULL, receive, NULL);
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    RS232_CloseComport(cport_nr);
    return 0;
}