#include "BlockBuffer.h"
#include <cstdlib>
#include <cstring>
#include <iostream>

/* ---------------- BlockBuffer ---------------- */

BlockBuffer::BlockBuffer(int blockNum) {
    this->blockNum = blockNum;
}
BlockBuffer::BlockBuffer(char blocktype){
    int blockType = (blocktype == 'R') ? REC : UNUSED_BLK;
    // allocate a block on the disk and a buffer in memory to hold the new block of
    // given type using getFreeBlock function and get the return error codes if any.
    int blockNum=getFreeBlock(blockType);
    // set the blockNum field of the object to that of the allocated block
    // number if the method returned a valid block number,
    // otherwise set the error code returned as the block number.
    if(blockNum<0||blockNum>=DISK_BLOCKS){
        std::cout << "Error: Block not available\n";
        this->blockNum=blockNum;
        return ;
    }
    this->blockNum=blockNum;
    // (The caller must check if the constructor allocatted block successfully
    // by checking the value of block number field.)
}


/* ---------------- RecBuffer ---------------- */

RecBuffer::RecBuffer(int blockNum): BlockBuffer::BlockBuffer(blockNum) {}
RecBuffer::RecBuffer() : BlockBuffer('R'){}
/*
Used to get the header of the block into the location pointed to by `head`
NOTE: caller allocates memory for `head`
*/
int BlockBuffer::getHeader(HeadInfo *head) {
    unsigned char *bufferPtr;
    int ret = loadBlockAndGetBufferPtr(&bufferPtr);
    if (ret != SUCCESS)
        return ret;

    /* Header layout (bytes):
       0  - 3  : blockType (ignored here)
       4  - 7  : pblock
       8  - 11 : lblock
       12 - 15 : rblock
       16 - 19 : numEntries
       20 - 23 : numAttrs
       24 - 27 : numSlots
    */

    memcpy(&head->pblock,     bufferPtr + 4,  4);
    memcpy(&head->lblock,     bufferPtr + 8,  4);
    memcpy(&head->rblock,     bufferPtr + 12, 4);
    memcpy(&head->numEntries, bufferPtr + 16, 4);
    memcpy(&head->numAttrs,   bufferPtr + 20, 4);
    memcpy(&head->numSlots,   bufferPtr + 24, 4);

    return SUCCESS;
}

/*
Used to get the record at slot `slotNum` into `record`
NOTE: caller allocates memory for `record`
*/
int RecBuffer::getRecord(union Attribute *record, int slotNum) {
    unsigned char *bufferPtr;
    int ret = loadBlockAndGetBufferPtr(&bufferPtr);
    if (ret != SUCCESS)
        return ret;

    HeadInfo head;
    BlockBuffer::getHeader(&head);

    int attrCount = head.numAttrs;
    int slotCount = head.numSlots;

    if (slotNum < 0 || slotNum >= slotCount)
        return E_OUTOFBOUND;

    int recordSize = attrCount * ATTR_SIZE;

    /* Layout:
       HEADER_SIZE (32 bytes)
       + slotMap (slotCount bytes)
       + records
    */
    unsigned char *recordPtr =
        bufferPtr + 32 + slotCount + (recordSize * slotNum);

    memcpy(record, recordPtr, recordSize);
    return SUCCESS;
}

/*
Used to load a block into buffer and get pointer to it
*/
int BlockBuffer::loadBlockAndGetBufferPtr(unsigned char **buffPtr) {
    int bufferNum = StaticBuffer::getBufferNum(this->blockNum);
    if (bufferNum != E_BLOCKNOTINBUFFER) {
        /* Update LRU timestamps */
        for (int i = 0; i < BUFFER_CAPACITY; i++) {
            StaticBuffer::metainfo[i].timeStamp++;
        }
        StaticBuffer::metainfo[bufferNum].timeStamp = 0;
    } else {
        bufferNum = StaticBuffer::getFreeBuffer(this->blockNum);
        if (bufferNum == E_OUTOFBOUND)
            return E_OUTOFBOUND;

        Disk::readBlock(StaticBuffer::blocks[bufferNum], this->blockNum);
    }

    *buffPtr = StaticBuffer::blocks[bufferNum];
    return SUCCESS;
}

/*
Used to write record at slot `slotNum`
*/
int RecBuffer::setRecord(union Attribute *rec, int slotNum) {
    unsigned char *bufferPtr;
    int ret = BlockBuffer::loadBlockAndGetBufferPtr(&bufferPtr);
    if (ret != SUCCESS)
        return ret;

    HeadInfo head;
    BlockBuffer::getHeader(&head);

    int attrCount = head.numAttrs;
    int slotCount = head.numSlots;

    if (slotNum < 0 || slotNum > slotCount)
        return E_OUTOFBOUND;

    int recordSize = attrCount * ATTR_SIZE;

    unsigned char *recordPtr =bufferPtr + 32 + slotCount + (recordSize * slotNum);

    memcpy(recordPtr, rec, recordSize);

    ret = StaticBuffer::setDirtyBit(this->blockNum);
    if (ret != SUCCESS)
        return ret;

    return SUCCESS;
}

/*
Used to get the slot map of a block
NOTE: caller allocates memory for slotMap
*/
int RecBuffer::getSlotMap(unsigned char *slotMap) {
    unsigned char *bufferPtr;
    int ret = loadBlockAndGetBufferPtr(&bufferPtr);
    if (ret != SUCCESS)
        return ret;

    HeadInfo head;
    BlockBuffer::getHeader(&head);

    int slotCount = head.numSlots;

    unsigned char *slotMapInBuffer = bufferPtr + HEADER_SIZE;
    memcpy(slotMap, slotMapInBuffer, slotCount);

    return SUCCESS;
}

/* ---------------- Attribute Comparison ---------------- */

int compareAttrs(union Attribute attr1, union Attribute attr2, int attrType) {
    if (attrType == NUMBER) {
        if (attr1.nVal < attr2.nVal) return -1;
        if (attr1.nVal > attr2.nVal) return 1;
        return 0;
    } else {
        return strcmp(attr1.sVal, attr2.sVal);
    }
}

int BlockBuffer::setHeader(struct HeadInfo *head){
    unsigned char *bufferPtr;
    int ret=loadBlockAndGetBufferPtr(&bufferPtr);
    if(ret!=SUCCESS) {
        return ret;
    }
    struct HeadInfo *bufferHeader=(struct HeadInfo*)bufferPtr;
    bufferHeader->blockType=head->blockType;
    bufferHeader->pblock=head->pblock;
    bufferHeader->lblock=head->lblock;
    bufferHeader->rblock=head->rblock;
    bufferHeader->numEntries=head->numEntries;
    bufferHeader->numAttrs=head->numAttrs;
    bufferHeader->numSlots=head->numSlots;
    int setDirty=StaticBuffer::setDirtyBit(this->blockNum);
    return setDirty;
}

int BlockBuffer::setBlockType(int blockType){
    /* get the starting address of the buffer containing the block
     using loadBlockAndGetBufferPtr(&bufferPtr). */

    // if loadBlockAndGetBufferPtr(&bufferPtr) != SUCCESS
    // return the value returned by the call.
   
    unsigned char *bufferPtr;
    int ret=loadBlockAndGetBufferPtr(&bufferPtr);
    if(ret!=SUCCESS){
        return ret;
    }
    // store the input block type in the first 4 bytes of the buffer.
    // (hint: cast bufferPtr to int32_t* and then assign it)
    *((int32_t *)bufferPtr)=blockType;
    // update the StaticBuffer::blockAllocMap entry corresponding to the
    // object's block number to `blockType`.
    StaticBuffer::blockAllocMap[this->blockNum]=blockType;
      // update dirty bit by calling StaticBuffer::setDirtyBit()
    return StaticBuffer::setDirtyBit(this->blockNum);;
}

int BlockBuffer::getFreeBlock(int blockType){
    
    // iterate through the StaticBuffer::blockAllocMap and find the block number
    // of a free block in the disk.
    int blockNum;
    for(blockNum=0;blockNum<DISK_BLOCKS;blockNum++){
        if(StaticBuffer::blockAllocMap[blockNum]==UNUSED_BLK){
            break;
        }
    }
    // if no block is free, return E_DISKFULL.
    if(blockNum==DISK_BLOCKS){
        return E_DISKFULL;
    }
    

    // set the object's blockNum to the block number of the free block.
    this->blockNum=blockNum;
    // find a free buffer using StaticBuffer::getFreeBuffer() .
    int bufferNum=StaticBuffer::getFreeBuffer(blockNum);
    if(bufferNum<0 or bufferNum>=BUFFER_CAPACITY){
        printf("Error:buffer is full\n ");
        return bufferNum;
    }

    // initialize the header of the block passing a struct HeadInfo with values
    // pblock: -1, lblock: -1, rblock: -1, numEntries: 0, numAttrs: 0, numSlots: 0
    // to the setHeader() function.
    struct HeadInfo header;
    header.pblock=-1;
    header.lblock=-1;
    header.rblock=-1;
    header.numEntries=0;
    header.numAttrs=0;
    header.numSlots=0;
    setHeader(&header);
    // update the block type of the block to the input block type using setBlockType().
    setBlockType(blockType);
    return blockNum;
    // return block number of the free block.
    }



int RecBuffer::setSlotMap(unsigned char *slotMap){
    unsigned char *bufferPtr;
    /* get the starting address of the buffer containing the block using
       loadBlockAndGetBufferPtr(&bufferPtr). */
    int ret=loadBlockAndGetBufferPtr(&bufferPtr);
    if(ret!=SUCCESS){
        return ret;
    }
    // if loadBlockAndGetBufferPtr(&bufferPtr) != SUCCESS
        // return the value returned by the call.
    struct HeadInfo head;
    ret=getHeader(&head);
    if(ret!=SUCCESS){
        return ret;
    }
    // get the header of the block using the getHeader() function

    int numSlots = head.numSlots;

    // the slotmap starts at bufferPtr + HEADER_SIZE. Copy the contents of the
    // argument `slotMap` to the buffer replacing the existing slotmap.
    // Note that size of slotmap is `numSlots`
    memcpy(bufferPtr+HEADER_SIZE,slotMap,numSlots);
    // update dirty bit using StaticBuffer::setDirtyBit
    // if setDirtyBit failed, return the value returned by the call
    ret=StaticBuffer::setDirtyBit(this->blockNum);
    if(ret!=SUCCESS){
        return ret;
    }
    return SUCCESS;
}
int BlockBuffer::getBlockNum(){
    return this->blockNum;
    //return corresponding block number.
}
void BlockBuffer::releaseBlock() {

    // if blockNum is INVALID_BLOCKNUM (-1), or it is invalidated already, do nothing
    if (blockNum == INVALID_BLOCKNUM) {
        return;
    }

    // else
    /* get the buffer number of the buffer assigned to the block
       using StaticBuffer::getBufferNum().
       (this function return E_BLOCKNOTINBUFFER if the block is not
       currently loaded in the buffer)
    */

    int bufferNum = StaticBuffer::getBufferNum(this->blockNum);

    // if the block is present in the buffer, free the buffer
    // by setting the free flag of its StaticBuffer::tableMetaInfo entry
    // to true.
    if (bufferNum >= 0 && bufferNum < BUFFER_CAPACITY) {
        StaticBuffer::metainfo[bufferNum].free = true;
    }

    // free the block in disk by setting the data type of the entry
    // corresponding to the block number in StaticBuffer::blockAllocMap
    // to UNUSED_BLK.
    StaticBuffer::blockAllocMap[this->blockNum] = UNUSED_BLK;

    // set the object's blockNum to INVALID_BLOCK (-1)
    this->blockNum = INVALID_BLOCKNUM;
}
