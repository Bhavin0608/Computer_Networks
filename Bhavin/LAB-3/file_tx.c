#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include "rs232.h"

int main()
{
    int cport_nr = 0;
    int bdrate = 9600;
    char mode[] = {'8', 'N', '1', 0};

    int ch;
    FILE *fp;

    // Open the file in binary read mode
    fp = fopen("to_bhavin.txt", "rb");

    if (fp == NULL)
    {
        printf("Cannot open file\n");
        return 1;
    }

    // Open the serial port
    if (RS232_OpenComport(cport_nr, bdrate, mode))
    {
        printf("Cannot open comport\n");
        fclose(fp);
        return 1;
    }

    printf("Sending file...\n");

    // Read and transmit one byte at a time until EOF
    while ((ch = fgetc(fp)) != EOF)
    {
        if (RS232_SendByte(cport_nr, (unsigned char)ch) != 0)
        {
            printf("Error sending byte\n");
            fclose(fp);
            RS232_CloseComport(cport_nr);
            return 1;
        }
    }

    // Check whether the loop ended due to a file reading error
    if (ferror(fp))
    {
        printf("Error reading file\n");
        fclose(fp);
        RS232_CloseComport(cport_nr);
        return 1;
    }

    // Close the file and serial port
    fclose(fp);
    RS232_CloseComport(cport_nr);

    printf("File transmission completed\n");

    return 0;
}