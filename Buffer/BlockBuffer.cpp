#include "BlockBuffer.h"
#include <cstdlib>
#include <cstring>
#include <iostream>

/* ---------------- BlockBuffer ---------------- */

BlockBuffer::BlockBuffer(int blockNum) {
    this->blockNum = blockNum;
}

/* ---------------- RecBuffer ---------------- */

RecBuffer::RecBuffer(int blockNum)
    : BlockBuffer::BlockBuffer(blockNum) {}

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

    if (slotNum < 0 || slotNum >= slotCount)
        return E_OUTOFBOUND;

    int recordSize = attrCount * ATTR_SIZE;

    unsigned char *recordPtr =
        bufferPtr + 32 + slotCount + (recordSize * slotNum);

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


// #include "BlockBuffer.h"
// #include <cstdlib>
// #include <cstring>
// //stage-4

// BlockBuffer::BlockBuffer(int blockNum){
//     this->blockNum=blockNum;
// }

// RecBuffer::RecBuffer(int blockNum)
//     : BlockBuffer::BlockBuffer(blockNum) {
// }

// int BlockBuffer::getHeader(struct HeadInfo *head){
//     unsigned char *bufferPtr;
//     int ret=loadBlockAndGetBufferPtr(&bufferPtr);
//     if (ret!=SUCCESS){
//         return ret;
//     }
//     memcpy(&head->blockType, bufferPtr + 0, 4);
//     memcpy(&head->pblock,   bufferPtr + 4, 4);
//     memcpy(&head->lblock,   bufferPtr + 8, 4);
//     memcpy(&head->rblock,   bufferPtr + 12,4);
//     memcpy(&head->numEntries, bufferPtr + 16,4);
//     memcpy(&head->numAttrs,   bufferPtr + 20,4);
//     memcpy(&head->numSlots,   bufferPtr + 24,4);
//     return SUCCESS;
// }

// int RecBuffer::getRecord(union Attribute *rec,int slotNum){
//     struct HeadInfo head;

//   // get the header using this.getHeader() function
//   int ret=this->getHeader(&head);
//   if( ret!=SUCCESS){
//       return ret;
//   }
//   int attrCount = head.numAttrs;
//   int slotCount = head.numSlots;
//   if(slotNum<0 || slotNum>=slotCount){
//       return E_OUTOFBOUND;
//   }
//   // unsigned char buffer[BLOCK_SIZE];
//   unsigned char *bufferPtr;
//   ret=loadBlockAndGetBufferPtr(&bufferPtr);
//   if (ret!=SUCCESS){
//       return ret;
//   }
//   int recordSize = attrCount * ATTR_SIZE;
//   unsigned char *recordPointer = bufferPtr + HEADER_SIZE + (recordSize * slotNum);

//   // load the record into the rec data structure
//   memcpy(rec, recordPointer, recordSize);

//   return SUCCESS;
// }

// int RecBuffer::getSlotMap(unsigned char *slotMap){
//     unsigned char *bufferPtr;
//     int ret=loadBlockAndGetBufferPtr(&bufferPtr);
//     if(ret!=SUCCESS){
//         return ret;
//     }
//     struct HeadInfo head;
//     this->getHeader(&head);
//     int slotCount=head.numSlots;
//     unsigned char *slotMapInBuffer=bufferPtr+HEADER_SIZE;
//     // memcpy(slotMapInBuffer,slotMapInBuffer,slotCount);
//     memcpy(slotMap, slotMapInBuffer, slotCount);
//     return SUCCESS;
// }


// int compareAttrs(union Attribute attr1,union Attribute attr2,int attrType){
//     double diff;
//     if (attrType==STRING){
//         diff=strcmp(attr1.sVal,attr2.sVal);
//     }else{
//         diff=attr1.nVal-attr2.nVal;
//     }
//     if(diff>0){
//         return 1;
//     }else if(diff<0){
//         return -1;
//     }else{
//         return 0;
//     }
// }



// //stage-3

// // #include "BlockBuffer.h"
// // #include "StaticBuffer.h"
// // #include "../Disk_Class/Disk.h"
// // #include <cstdlib>
// // #include <cstring>







// int BlockBuffer::loadBlockAndGetBufferPtr(unsigned char **buffPtr) {
//   // check whether the block is already present in the buffer using StaticBuffer.getBufferNum()
//   int bufferNum = StaticBuffer::getBufferNum(this->blockNum);

//   if(bufferNum!=E_BLOCKNOTINBUFFER){
//     for(int i=0;i<BUFFER_CAPACITY;i++){
//         StaticBuffer::metainfo[i].timeStamp++;    
//     }
//     StaticBuffer::metainfo[bufferNum].timeStamp=0;
//   }else{
//       bufferNum=StaticBuffer::getFreeBuffer(this->blockNum);
//     if(bufferNum==E_OUTOFBOUND){
//         return E_OUTOFBOUND;
//     }
//     Disk::readBlock(StaticBuffer::blocks[bufferNum],this->blockNum);
//     }
//     *buffPtr=StaticBuffer::blocks[bufferNum];
//     return SUCCESS;
// }

// int RecBuffer::setRecord(union Attribute *rec, int slotNum) {
//     unsigned char *bufferPtr;
//     /* get the starting address of the buffer containing the block
//        using loadBlockAndGetBufferPtr(&bufferPtr). */
//     int ret=BlockBuffer::loadBlockAndGetBufferPtr(&bufferPtr);
//     // if loadBlockAndGetBufferPtr(&bufferPtr) != SUCCESS
//         // return the value returned by the call.

//     if(ret!=SUCCESS){
//         return ret;
//     }
    
//     /* get the header of the block using the getHeader() function */
//     HeadInfo head;
//     BlockBuffer::getHeader(&head);
//     // get number of attributes in the block.
//     int attrCount=head.numAttrs;
//     // get the number of slots in the block.
//     int slotCount=head.numSlots;
//     // if input slotNum is not in the permitted range return E_OUTOFBOUND.
//     if(slotNum<0 or slotNum>=slotCount){
//         return E_OUTOFBOUND;
//     }

//     /* offset bufferPtr to point to the beginning of the record at required
//        slot. the block contains the header, the slotmap, followed by all
//        the records. so, for example,
//        record at slot x will be at bufferPtr + HEADER_SIZE + (x*recordSize)
//        copy the record from `rec` to buffer using memcpy
//        (hint: a record will be of size ATTR_SIZE * numAttrs)
//     */
//     int recordSize=attrCount*ATTR_SIZE;
//     unsigned char *recordPointer=bufferPtr+HEADER_SIZE+slotCount+(recordSize*slotNum);
//     memcpy(recordPointer,rec,recordSize);
//     // update dirty bit using setDirtyBit()
//     ret=StaticBuffer::setDirtyBit(this->blockNum);
//     if(ret!=SUCCESS){
//         return ret;
//     }
//     /* (the above function call should not fail since the block is already
//        in buffer and the blockNum is valid. If the call does fail, there
//        exists some other issue in the code) */

//     return SUCCESS;
// }

//stage-2 q2

// #include "BlockBuffer.h"

// #include <cstdlib>
// #include <cstring>

// // the declarations for these functions can be found in "BlockBuffer.h"

// BlockBuffer::BlockBuffer(int blockNum) {
//   // initialise this.blockNum with the argument
//   this->blockNum=blockNum;
// }

// // calls the parent class constructor
// RecBuffer::RecBuffer(int blockNum) : BlockBuffer::BlockBuffer(blockNum) {}

// // load the block header into the argument pointer
// int BlockBuffer::getHeader(struct HeadInfo *head) {
//   unsigned char buffer[BLOCK_SIZE];

//   // read the block at this.blockNum into the buffer
//     Disk::readBlock(buffer, this->blockNum);
//   // populate the numEntries, numAttrs and numSlots fields in *head
// //   memcpy(&head->numSlots, buffer + 24, 4);
// //   memcpy(&head->numEntries, buffer + 20, 4);
// //   memcpy(&head->numAttrs, buffer+16, 4);
// //   memcpy(&head->rblock, buffer+12, 4);
// //   memcpy(&head->lblock, buffer+8, 4);
// memcpy(&head->lblock,     buffer + 8,  4);
//     memcpy(&head->rblock,     buffer + 12, 4);
//     memcpy(&head->numEntries, buffer + 16, 4);
//     memcpy(&head->numAttrs,   buffer + 20, 4);
//     memcpy(&head->numSlots,   buffer + 24, 4);

//   return SUCCESS;
// }

// // load the record at slotNum into the argument pointer
// int RecBuffer::getRecord(union Attribute *rec, int slotNum) {
//   struct HeadInfo head;

//   // get the header using this.getHeader() function
//   this->getHeader(&head);
//   int attrCount = head.numAttrs;
//   int slotCount = head.numSlots;

//   // read the block at this.blockNum into a buffer
//   unsigned char buffer[BLOCK_SIZE];
//   Disk::readBlock(buffer, this->blockNum);
//   /* record at slotNum will be at offset HEADER_SIZE + slotMapSize + (recordSize * slotNum)
//      - each record will have size attrCount * ATTR_SIZE
//      - slotMap will be of size slotCount
//   */
//   int recordSize = attrCount * ATTR_SIZE;
//   unsigned char *slotPointer = buffer + HEADER_SIZE + slotCount + (recordSize * slotNum);

//   // load the record into the rec data structure
//   memcpy(rec, slotPointer, recordSize);

//   return SUCCESS;
// }

// int RecBuffer::setRecord(union Attribute *rec, int slotNum) {
//     HeadInfo head;
//     this->getHeader(&head);

//     unsigned char buffer[BLOCK_SIZE];
//     Disk::readBlock(buffer, this->blockNum);

//     int recordSize = head.numAttrs * ATTR_SIZE;
//     int slotMapSize = head.numSlots;

//     unsigned char *ptr =
//         buffer + HEADER_SIZE + slotMapSize + (slotNum * recordSize);

//     memcpy(ptr, rec, recordSize);

//     Disk::writeBlock(buffer, this->blockNum);
//     return SUCCESS;
// }

