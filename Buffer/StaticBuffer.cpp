#include "StaticBuffer.h"

unsigned char StaticBuffer::blocks[BUFFER_CAPACITY][BLOCK_SIZE];
struct BufferMetaInfo StaticBuffer::metainfo[BUFFER_CAPACITY];

StaticBuffer::StaticBuffer() {
    // initialise all blocks as free
    for (int i = 0; i < BUFFER_CAPACITY; i++) {
        metainfo[i].free = true;
        metainfo[i].dirty = false;
        metainfo[i].blockNum = -1;
        metainfo[i].timeStamp = -1;
    }
}

StaticBuffer::~StaticBuffer() {
    for (int i = 0; i < BUFFER_CAPACITY; i++) {
        if (metainfo[i].free == false && metainfo[i].dirty == true) {
            Disk::writeBlock(blocks[i], metainfo[i].blockNum);
        }
    }
}

int StaticBuffer::getFreeBuffer(int blockNum) {
    // check bounds
    if (blockNum < 0 || blockNum > DISK_BLOCKS) {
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
    if (blockNum < 0 || blockNum > DISK_BLOCKS) {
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















//stage-3
// #include "StaticBuffer.h"

// //stage-3 commented part is q1

// unsigned char StaticBuffer::blocks[BUFFER_CAPACITY][BLOCK_SIZE];
// struct BufferMetaInfo StaticBuffer::metainfo[BUFFER_CAPACITY];

// StaticBuffer::StaticBuffer() {
//   // initialize all buffer meta info entries to free
//   for (int i = 0; i < BUFFER_CAPACITY-1; i++) {
//     metainfo[i].free = true;
//     // metainfo[i].dirty = false;
//     // metainfo[i].blockNum = -1;
//     // metainfo[i].timeStamp = 0;
//   }
// }

// StaticBuffer::~StaticBuffer() {}

// int StaticBuffer::getFreeBuffer(int blockNum){
//     if(blockNum<0 || blockNum>=DISK_BLOCKS){
//         return E_OUTOFBOUND;
//     }
//     int allocatedBuffer = -1;
//     for(int i=0;i<BUFFER_CAPACITY;i++){
//         if(metainfo[i].free){
//             allocatedBuffer=i;
//             break;
//         }
//     }
//     if(allocatedBuffer == -1) return E_CACHEFULL;

//     metainfo[allocatedBuffer].free=false;
//     metainfo[allocatedBuffer].blockNum=blockNum;
//     return allocatedBuffer;

// }

// int StaticBuffer::getBufferNum(int blockNum){
//     if(blockNum<0 || blockNum>=DISK_BLOCKS){
//         return E_OUTOFBOUND;
//     }
//     for(int i=0;i<BUFFER_CAPACITY;i++){
//         if(metainfo[i].blockNum==blockNum && metainfo[i].free==false){
//             return i;
//         }
//     }
//     return E_BLOCKNOTINBUFFER;
// }

