#include "StaticBuffer.h"

unsigned char StaticBuffer::blocks[BUFFER_CAPACITY][BLOCK_SIZE];
struct BufferMetaInfo StaticBuffer::metainfo[BUFFER_CAPACITY];
unsigned char StaticBuffer::blockAllocMap[DISK_BLOCKS];

StaticBuffer::StaticBuffer() {
    // copy blockAllocMap blocks from disk to buffer (using readblock() of disk)
    // blocks 0 to 3
    for(int i=0,blockMapSlot=0;i<4;i++){
        unsigned char buffer[BLOCK_SIZE];
        Disk::readBlock(buffer,i);
        for(int slot=0;slot<BLOCK_SIZE;slot++,blockMapSlot++){
            StaticBuffer::blockAllocMap[blockMapSlot]=buffer[slot];
        }
    }
    // initialise all blocks as free
    for (int i = 0; i < BUFFER_CAPACITY; i++) {
        metainfo[i].free = true;
        metainfo[i].dirty = false;
        metainfo[i].blockNum = -1;
        metainfo[i].timeStamp = -1;
    }
}

StaticBuffer::~StaticBuffer() {
    // copy blockAllocMap blocks from buffer to disk(using writeblock() of disk)
    for(int i=0,blockMapSlot=0;i<4;i++){
        unsigned char buffer[BLOCK_SIZE];
        for(int slot=0;slot<BLOCK_SIZE;slot++,blockMapSlot++){
            buffer[slot]=blockAllocMap[blockMapSlot];
        }
        Disk::writeBlock(buffer,i);
    }
    /* iterate through all the buffer blocks,
    write back blocks with metainfo as free:false,dirty:true */
    for (int i = 0; i < BUFFER_CAPACITY; i++) {
        if (metainfo[i].free == false && metainfo[i].dirty == true) {
            Disk::writeBlock(blocks[i], metainfo[i].blockNum);
        }
    }
}

int StaticBuffer::getFreeBuffer(int blockNum) {
    // check bounds
    if (blockNum < 0 || blockNum >=DISK_BLOCKS) {
        return E_OUTOFBOUND;
    }

    int allocatedBuffer = -1;
    int maxTimeStamp = 0;
    int lruIndex = 0;

    // find free buffer OR track LRU buffer
    for (int i = 0; i < BUFFER_CAPACITY; i++) {

        if (metainfo[i].timeStamp > maxTimeStamp) {
            maxTimeStamp = metainfo[i].timeStamp;
            lruIndex = i;
        }

        if (metainfo[i].free) {
            allocatedBuffer = i;
            break;
        }
    }

    // if no free buffer, replace LRU
    if (allocatedBuffer == -1) {
        if (metainfo[lruIndex].dirty == true) {
            Disk::writeBlock(blocks[lruIndex], metainfo[lruIndex].blockNum);
        }
        allocatedBuffer = lruIndex;
    }

    // assign buffer
    metainfo[allocatedBuffer].free = false;
    metainfo[allocatedBuffer].blockNum = blockNum;
    metainfo[allocatedBuffer].dirty = false;
    metainfo[allocatedBuffer].timeStamp = 0;

    return allocatedBuffer;
}

int StaticBuffer::getBufferNum(int blockNum) {
    if (blockNum < 0 || blockNum >=DISK_BLOCKS) {
        return E_OUTOFBOUND;
    }

    for (int i = 0; i < BUFFER_CAPACITY; i++) {
        if (metainfo[i].blockNum == blockNum) {
            return i;
        }
    }

    return E_BLOCKNOTINBUFFER;
}

int StaticBuffer::setDirtyBit(int blockNum) {
    int bufferNum = getBufferNum(blockNum);

    if (bufferNum == E_BLOCKNOTINBUFFER) {
        return E_BLOCKNOTINBUFFER;
    }

    if (bufferNum == E_OUTOFBOUND) {
        return E_OUTOFBOUND;
    }

    metainfo[bufferNum].dirty = true;
    return SUCCESS;
}