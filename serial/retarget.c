////////////////////////////////////////
//  retarget.c                        //
//  Created on: 2024-06-01            //
//  Author:    Gerjan Dekker          //
//  Author:    Robin Pronk            //
//  Author:    Thijs Rombout          //
////////////////////////////////////////

#include <stdio.h>
#include "serial.h"

// -----------------------------------------------------------------------------
// Local type definitions
// -----------------------------------------------------------------------------

// -----------------------------------------------------------------------------
// Local function prototypes
// -----------------------------------------------------------------------------

// -----------------------------------------------------------------------------
// Local variables
// -----------------------------------------------------------------------------

// -----------------------------------------------------------------------------
// Local function implementation
// -----------------------------------------------------------------------------

#ifdef MDKARM

// Functions for redirecting standard output to LPUART for
// the ARM C libraries (used for example in MDK-ARM)

int stdout_putchar(int ch)
{
    serial_putchar(ch);
    return ch;
}

int stdin_getchar(void)
{
    return serial_getchar();
}

#endif

#ifdef __NEWLIB__

// Functions for redirecting standard output to LPUART for
// the Newlib C standard library

int _write(int fd, const void *buf, size_t count)
{
    (void)fd;

    for(size_t i=0; i<count; i++)
    {
        serial_putchar(((char *)buf)[i]);
    }

    return count;
}

int _read(int fd, const void *buf, size_t count)
{
    (void)fd;

    for(size_t i=0; i<count; i++)
    {
        ((char *)buf)[i] = serial_getchar();
    }

    return count;
}

#endif

#ifdef __REDLIB__

// Functions for redirecting standard output to LPUART for
// the Redlib C standard library

int __sys_write(int handle, char *buffer, int size)
{
    if (NULL == buffer)
    {
        // return -1 if error
        return -1;
    }

    // This function only writes to "standard out" and "standard err" for
    // all other file handles it returns failure
    if ((handle != 1) && (handle != 2))
    {
        return -1;
    }

    // Send data
    for(size_t i=0; i<size; i++)
    {
        serial_putchar(((char *)buffer)[i]);
    }

    return size;
}

int __sys_readc(void)
{
    return serial_getchar();
}

#endif
