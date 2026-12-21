#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include "rs232.h"

int main()
{
    int cport_nr = 0;
    int bdrate = 9600;
    char mode[] = {'8', 'N', '1', 0};

    char filename[256];
    char author[128];
    char metadata[512];

    FILE *fp;
    int ch;
    long filesize;
    long sent = 0;

    // Get filename and author
    printf("Enter filename: ");
    fgets(filename, sizeof(filename), stdin);
    filename[strcspn(filename, "\n")] = '\0';

    printf("Enter author: ");
    fgets(author, sizeof(author), stdin);
    author[strcspn(author, "\n")] = '\0';

    // Open file
    fp = fopen(filename, "rb");

    if (fp == NULL)
    {
        printf("Cannot open file\n");
        return 1;
    }

    // Calculate file size
    fseek(fp, 0, SEEK_END);
    filesize = ftell(fp);
    rewind(fp);

    // Open serial port
    if (RS232_OpenComport(cport_nr, bdrate, mode))
    {
        printf("Cannot open comport\n");
        fclose(fp);
        return 1;
    }

    // Prepare metadata
    snprintf(metadata, sizeof(metadata),
             "%s\n%s\n%ld\n", filename, author, filesize);

    // Send metadata directly without retries
    int metadata_size = strlen(metadata);

    if (RS232_SendBuf(cport_nr, (unsigned char *)metadata,
                      metadata_size) != metadata_size)
    {
        printf("Metadata transmission failed\n");
        fclose(fp);
        RS232_CloseComport(cport_nr);
        return 1;
    }

    printf("Sending file...\n");

    // Normal byte-by-byte transmission
    while ((ch = fgetc(fp)) != EOF)
    {
        if (RS232_SendByte(cport_nr, (unsigned char)ch) == 0)
        {
            sent++;
            usleep(1000);
        }
        else
        {
            printf("Transmission failed at byte %ld\n", sent + 1);
            break;
        }
    }

    fclose(fp);
    RS232_CloseComport(cport_nr);

    printf("\n----- Transmission Report -----\n");
    printf("Original file size : %ld bytes\n", filesize);
    printf("Bytes accepted     : %ld bytes\n", sent);
    printf("Bytes remaining    : %ld bytes\n", filesize - sent);

    if (filesize > 0)
    {
        printf("Progress           : %.2f%%\n",
               (sent * 100.0) / filesize);
    }

    return 0;
}