#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include "rs232.h"

// Wait until some bytes are received
int receive_bytes(int port, unsigned char *buf, int size)
{
    while (1)
    {
        int n = RS232_PollComport(port, buf, size);

        if (n > 0)
            return n;

        if (n < 0 && errno != EAGAIN &&
            errno != EWOULDBLOCK && errno != EINTR)
            return -1;

        // usleep(10000);
    }
}

// Receive one metadata field until newline
int receive_line(int port, char *str, int size)
{
    int i = 0;
    unsigned char ch;

    while (1)
    {
        if (receive_bytes(port, &ch, 1) < 0)
            return 1;

        if (ch == '\n')
        {
            str[i] = '\0';
            return 0;
        }

        // Prevent buffer overflow
        if (i >= size - 1)
            return 1;

        str[i++] = ch;
    }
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
    char *end;

    FILE *fp;
    int n;

    // Open serial port
    if (RS232_OpenComport(cport_nr, bdrate, mode))
    {
        printf("Cannot open comport\n");
        return 1;
    }

    printf("Waiting for incoming file...\n");

    // Receive metadata fields
    if (receive_line(cport_nr, filename, sizeof(filename)) ||
        receive_line(cport_nr, author, sizeof(author)) ||
        receive_line(cport_nr, size_str, sizeof(size_str)))
    {
        printf("Error receiving metadata\n");
        RS232_CloseComport(cport_nr);
        return 1;
    }

    // Convert file size from string to long integer
    errno = 0;
    filesize = strtol(size_str, &end, 10);

    if (errno != 0 || end == size_str ||
        *end != '\0' || filesize < 0)
    {
        printf("Invalid file size\n");
        RS232_CloseComport(cport_nr);
        return 1;
    }

    // Accept simple filenames, not directory paths
    if (filename[0] == '\0' ||
        strchr(filename, '/') || strchr(filename, '\\'))
    {
        printf("Invalid filename\n");
        RS232_CloseComport(cport_nr);
        return 1;
    }

    printf("\n----- File Metadata -----\n");
    printf("Filename : %s\n", filename);
    printf("Author   : %s\n", author);
    printf("File size: %ld bytes\n", filesize);

    // Create destination filename
    snprintf(output_filename, sizeof(output_filename),
             "received_%s", filename);

    // Open destination file
    fp = fopen(output_filename, "wb");

    if (fp == NULL)
    {
        printf("Cannot create file\n");
        RS232_CloseComport(cport_nr);
        return 1;
    }

    printf("\nReceiving file...\n");

    // Receive exactly the specified number of bytes
    while (received < filesize)
    {
        long remaining = filesize - received;

        int read_size = remaining < (long)sizeof(buf)
                        ? (int)remaining
                        : sizeof(buf);

        n = receive_bytes(cport_nr, buf, read_size);

        if (n < 0 || fwrite(buf, 1, n, fp) != (size_t)n)
        {
            printf("Error receiving file\n");
            fclose(fp);
            RS232_CloseComport(cport_nr);
            return 1;
        }

        received += n;
    }

    if (fclose(fp) == EOF)
    {
        printf("Error saving file\n");
        RS232_CloseComport(cport_nr);
        return 1;
    }

    RS232_CloseComport(cport_nr);

    printf("\nTransfer completed successfully!\n");
    printf("File saved as : %s\n", output_filename);
    printf("Received from : %s\n", author);
    printf("Bytes received: %ld\n", received);

    return 0;
}