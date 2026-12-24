#pragma once

#include <stdint.h>

#ifndef SLOT_SIZE
#define SLOT_SIZE 8
#endif

#define PORT 8081

// response from the server
struct block_msg
{
    // a unique id each block has.
    int block_id;
    // 0 if the sender does not have the block
    int found;
    unsigned char data[SLOT_SIZE];
};