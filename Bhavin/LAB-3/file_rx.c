#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include "rs232.h"

// Read one metadata field until newline
int receive_line(int port, char *str, int size)
{
    unsigned char ch;
    int i = 0;

    while (i < size - 1)
    {
        if (RS232_PollComport(port, &ch, 1) > 0)
        {
            if (ch == '\n')
            {
                str[i] = '\0';
                return 0;
            }

            str[i++] = ch;
        }
        else
        {
            usleep(10000);
        }
    }

    str[i] = '\0';
    return 1;
}

int main()
{
    int cport_nr = 0;
    int bdrate = 9600;
    char mode[] = {'8', 'N', '1', 0};

    unsigned char buf[4096];

    char filename[256];
    char author[128];
    char size_str[32];
    char output_filename[300];

    long filesize;
    long received = 0;

    int n;
    int idle_counter = 0;
    FILE *fp;

    // Open serial port
    if (RS232_OpenComport(cport_nr, bdrate, mode))
    {
        printf("Cannot open comport\n");
        return 1;
    }

    printf("Waiting for incoming file...\n");

    // Receive metadata
    if (receive_line(cport_nr, filename, sizeof(filename)) ||
        receive_line(cport_nr, author, sizeof(author)) ||
        receive_line(cport_nr, size_str, sizeof(size_str)))
    {
        printf("Invalid metadata\n");
        RS232_CloseComport(cport_nr);
        return 1;
    }

    filesize = atol(size_str);

    printf("\n----- File Metadata -----\n");
    printf("Filename : %s\n", filename);
    printf("Author   : %s\n", author);
    printf("File size: %ld bytes\n", filesize);

    // Create destination file
    snprintf(output_filename, sizeof(output_filename),
             "received_%s", filename);

    fp = fopen(output_filename, "wb");

    if (fp == NULL)
    {
        printf("Cannot create file\n");
        RS232_CloseComport(cport_nr);
        return 1;
    }

    printf("\nReceiving file...\n");

    while (received < filesize)
    {
        long remaining = filesize - received;

        int read_size = remaining < 4096 ? remaining : 4096;

        n = RS232_PollComport(cport_nr, buf, read_size);

        if (n > 0)
        {
            int written = fwrite(buf, 1, n, fp);

            received += written;
            idle_counter = 0;

            if (written != n)
            {
                printf("File writing error\n");
                break;
            }
        }
        else
        {
            idle_counter++;

            // Stop after approximately 2 seconds of silence
            if (idle_counter >= 200)
            {
                printf("Transfer timeout!\n");
                break;
            }
        }

        usleep(10000);
    }

    fclose(fp);
    RS232_CloseComport(cport_nr);

    printf("\n----- Reception Report -----\n");
    printf("Expected bytes : %ld\n", filesize);
    printf("Received bytes : %ld\n", received);
    printf("Missing bytes  : %ld\n", filesize - received);

    if (filesize > 0)
    {
        printf("Reception      : %.2f%%\n",
               (received * 100.0) / filesize);
    }

    if (received == filesize)
        printf("Expected byte count received!\n");
    else
        printf("Incomplete file transfer!\n");

    return 0;
}