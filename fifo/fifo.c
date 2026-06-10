////////////////////////////////////////
//  fifo.c                            //
//  Created on: 2024-06-01            //
//  Author:    Gerjan Dekker          //
//  Author:    Robin Pronk            //
//  Author:    Thijs Rombout          //
////////////////////////////////////////

//#include <board.h>
#include <MCXA153.h>
#include "fifo.h"

void f_init(fifo_t *f, void *buffer, const uint32_t items, const uint32_t item_size)
{
    #ifdef DEBUG

    // Check if the FIFO size is a power of 2
    if((items & (items - 1)) != 0)
    {
        // Error: FIFO size is not a power of 2
        while(1)
        {}
    }

    #endif

    // Initialize FIFO
    f->data = buffer;
    f->head = 0;
    f->tail = 0;
    f->cnt = 0;
    f->items = items;
    f->item_size = item_size;
    f->mask = items - 1;
}

bool f_push(fifo_t *f, void *data)
{
    // FIFO not full?
    if(f->cnt < f->items)
    {
        // Critical section start
        uint32_t m = __get_PRIMASK();
        __disable_irq();

        // Calculate new head
        f->head = (f->head + 1) & f->mask;

        // Store data
        memcpy(&(((uint8_t *)(f->data))[f->head * f->item_size]), data, f->item_size);

        // Increment count
        (f->cnt)++;

        // Critical section end
        __set_PRIMASK(m);

        return true;
    }
    else
    {
        return false;
    }
}

bool f_pop(fifo_t *f, void *data)
{
    // FIFO not empty?
    if(f->cnt > 0)
    {
        // Critical section start
        uint32_t m = __get_PRIMASK();
        __disable_irq();

        // Calculate new tail
        f->tail = (f->tail + 1) & f->mask;

        // Read data
        memcpy(data, &(((uint8_t *)(f->data))[f->tail * f->item_size]), f->item_size);

        // Decrement count
        (f->cnt)--;

        // Critical section end
        __set_PRIMASK(m);

        return true;
    }
    else
    {
        return false;
    }
}

inline uint32_t f_cnt(fifo_t *f)
{
    return f->cnt;
}
