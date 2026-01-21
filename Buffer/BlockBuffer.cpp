#include "BlockBuffer.h"
#include "StaticBuffer.h"
#include "../Disk_Class/Disk.h"
#include <cstdlib>
#include <cstring>
//stage-4
int RecBuffer::getSlotMap(unsigned char *slotMap){
    unsigned char *bufferPtr;
    int ret=loadBlockAndGetBufferPtr(&bufferPtr);
    if(ret!=SUCCESS){
        return ret;
    }
    struct HeadInfo head;
    this->getHeader(&head);
    int slotCount=head.numSlots;
    unsigned char *slotMapInBuffer=bufferPtr+HEADER_SIZE;
    // memcpy(slotMapInBuffer,slotMapInBuffer,slotCount);
    memcpy(slotMap, slotMapInBuffer, slotCount);
    return SUCCESS;
}


int compareAttrs(union Attribute attr1,union Attribute attr2,int attrType){
    double diff;
    if (attrType==STRING){
        diff=strcmp(attr1.sVal,attr2.sVal);
    }else{
        diff=attr1.nVal-attr2.nVal;
    }
    if(diff>0){
        return 1;
    }else if(diff<0){
        return -1;
    }else{
        return 0;
    }
}



//stage-3

// #include "BlockBuffer.h"
// #include "StaticBuffer.h"
// #include "../Disk_Class/Disk.h"
// #include <cstdlib>
// #include <cstring>


BlockBuffer::BlockBuffer(int blockNum){
    this->blockNum=blockNum;
}

RecBuffer::RecBuffer(int blockNum)
    : BlockBuffer::BlockBuffer(blockNum) {
      
    }

int BlockBuffer::getHeader(struct HeadInfo *head){
    unsigned char *bufferPtr;
    int ret=loadBlockAndGetBufferPtr(&bufferPtr);
    if (ret!=SUCCESS){
        return ret;
    }
    memcpy(&head->blockType, bufferPtr + 0, 4);
    memcpy(&head->pblock,   bufferPtr + 4, 4);
    memcpy(&head->lblock,   bufferPtr + 8, 4);
    memcpy(&head->rblock,   bufferPtr + 12,4);
    memcpy(&head->numEntries, bufferPtr + 16,4);
    memcpy(&head->numAttrs,   bufferPtr + 20,4);
    memcpy(&head->numSlots,   bufferPtr + 24,4);
    return SUCCESS;
}

int RecBuffer::getRecord(union Attribute *rec,int slotNum){
    struct HeadInfo head;

  // get the header using this.getHeader() function
  int ret=this->getHeader(&head);
  if( ret!=SUCCESS){
      return ret;
  }
  int attrCount = head.numAttrs;
  int slotCount = head.numSlots;
  if(slotNum<0 || slotNum>=slotCount){
      return E_OUTOFBOUND;
  }
  // unsigned char buffer[BLOCK_SIZE];
  unsigned char *bufferPtr;
  ret=loadBlockAndGetBufferPtr(&bufferPtr);
  if (ret!=SUCCESS){
      return ret;
  }
  int recordSize = attrCount * ATTR_SIZE;
  unsigned char *recordPointer = bufferPtr + HEADER_SIZE + slotCount + (recordSize * slotNum);

  // load the record into the rec data structure
  memcpy(rec, recordPointer, recordSize);

  return SUCCESS;
}


int BlockBuffer::loadBlockAndGetBufferPtr(unsigned char **buffPtr) {
  // check whether the block is already present in the buffer using StaticBuffer.getBufferNum()
  int bufferNum = StaticBuffer::getBufferNum(this->blockNum);

  if (bufferNum == E_BLOCKNOTINBUFFER) {
    bufferNum = StaticBuffer::getFreeBuffer(this->blockNum);

    if (bufferNum < 0) {
      return bufferNum;
    }

    Disk::readBlock(StaticBuffer::blocks[bufferNum], this->blockNum);
  }

  // store the pointer to this buffer (blocks[bufferNum]) in *buffPtr
  *buffPtr = StaticBuffer::blocks[bufferNum];

  return SUCCESS;
}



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
