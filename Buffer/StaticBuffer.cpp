#include "StaticBuffer.h"

//stage-3 commented part is q1

unsigned char StaticBuffer::blocks[BUFFER_CAPACITY][BLOCK_SIZE];
struct BufferMetaInfo StaticBuffer::metainfo[BUFFER_CAPACITY];

StaticBuffer::StaticBuffer() {
  // initialize all buffer meta info entries to free
  for (int i = 0; i < BUFFER_CAPACITY-1; i++) {
    metainfo[i].free = true;
    // metainfo[i].dirty = false;
    // metainfo[i].blockNum = -1;
    // metainfo[i].timeStamp = 0;
  }
}

StaticBuffer::~StaticBuffer() {}

int StaticBuffer::getFreeBuffer(int blockNum){
    if(blockNum<0 || blockNum>=DISK_BLOCKS){
        return E_OUTOFBOUND;
    }
    int allocatedBuffer = -1;
    for(int i=0;i<BUFFER_CAPACITY;i++){
        if(metainfo[i].free){
            allocatedBuffer=i;
            break;
        }
    }
    if(allocatedBuffer == -1) return E_CACHEFULL;

    metainfo[allocatedBuffer].free=false;
    metainfo[allocatedBuffer].blockNum=blockNum;
    return allocatedBuffer;

}

int StaticBuffer::getBufferNum(int blockNum){
    if(blockNum<0 || blockNum>=DISK_BLOCKS){
        return E_OUTOFBOUND;
    }
    for(int i=0;i<BUFFER_CAPACITY;i++){
        if(metainfo[i].blockNum==blockNum && metainfo[i].free==false){
            return i;
        }
    }
    return E_BLOCKNOTINBUFFER;
}