#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include "rs232.h"

// Send all requested bytes, handling partial writes
int send_all(int port, unsigned char *buf, int size)
{
    int sent = 0;

    while (sent < size)
    {
        int n = RS232_SendBuf(port, buf + sent, size - sent);

        if (n > 0)
        {
            sent += n;
        }
        else if (n == 0 || errno == EAGAIN ||
                 errno == EWOULDBLOCK || errno == EINTR)
        {
            usleep(10000);
        }
        else
        {
            return 1;
        }
    }

    return 0;
}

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

    // Get filename from user
    printf("Enter filename with extension: ");
    if (fgets(filename, sizeof(filename), stdin) == NULL)
        return 1;

    filename[strcspn(filename, "\n")] = '\0';

    // Get author name from user
    printf("Enter author name: ");
    if (fgets(author, sizeof(author), stdin) == NULL)
        return 1;

    author[strcspn(author, "\n")] = '\0';

    // Open file in binary read mode
    fp = fopen(filename, "rb");

    if (fp == NULL)
    {
        printf("Cannot open file\n");
        return 1;
    }

    // Calculate file size
    if (fseek(fp, 0, SEEK_END) != 0 ||
        (filesize = ftell(fp)) < 0)
    {
        printf("Cannot determine file size\n");
        fclose(fp);
        return 1;
    }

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

    // Send metadata first
    if (send_all(cport_nr, (unsigned char *)metadata,
                 strlen(metadata)) != 0)
    {
        printf("Error sending metadata\n");
        fclose(fp);
        RS232_CloseComport(cport_nr);
        return 1;
    }

    printf("\nMetadata sent successfully\n");
    printf("Filename : %s\n", filename);
    printf("Author   : %s\n", author);
    printf("File size: %ld bytes\n", filesize);

    printf("\nSending file...\n");

    // Send actual file content byte by byte
    while (sent < filesize && (ch = fgetc(fp)) != EOF)
    {
        unsigned char byte = (unsigned char)ch;

        if (send_all(cport_nr, &byte, 1) != 0)
        {
            printf("Error sending file\n");
            fclose(fp);
            RS232_CloseComport(cport_nr);
            return 1;
        }

        sent++;
    }

    fclose(fp);
    RS232_CloseComport(cport_nr);

    if (sent != filesize)
    {
        printf("Incomplete file transmission\n");
        return 1;
    }

    printf("File transmission completed!\n");

    return 0;
}