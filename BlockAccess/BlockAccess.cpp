#include "BlockAccess.h"
#include <cstring>
#include <iostream>
#include <stdio.h>
#include <stdlib.h>
RecId BlockAccess::linearSearch(int relId,
                               char attrName[ATTR_SIZE],
                               union Attribute attrVal,
                               int op) {

    RecId prevRecId;
    RelCacheTable::getSearchIndex(relId, &prevRecId);

    int block, slot;

    if (prevRecId.block == -1 && prevRecId.slot == -1) {
        RelCatEntry relCatEntry;
        RelCacheTable::getRelCatEntry(relId, &relCatEntry);
        block = relCatEntry.firstBlk;
        slot = 0;
    } else {
        block = prevRecId.block;
        slot  = prevRecId.slot + 1;
    }

    RelCatEntry relCatBuf;
    RelCacheTable::getRelCatEntry(relId, &relCatBuf);

    while (block != -1) {
        RecBuffer buffer(block);

        HeadInfo header;
        buffer.getHeader(&header);

        unsigned char *slotMap =(unsigned char *)malloc(sizeof(unsigned char) * header.numSlots);
        buffer.getSlotMap(slotMap);

        if (slot >= header.numSlots) {
            block = header.rblock;
            slot = 0;
            continue;
        }

        if (slotMap[slot] == SLOT_UNOCCUPIED) {
            slot++;
            continue;
        }

        AttrCatEntry attrCatEntry;
        AttrCacheTable::getAttrCatEntry(relId, attrName, &attrCatEntry);

        Attribute *record =
            (Attribute *)malloc(sizeof(Attribute) * header.numAttrs);
        buffer.getRecord(record, slot);

        int cmpVal = compareAttrs(
            record[attrCatEntry.offset],
            attrVal,
            attrCatEntry.attrType
        );

        if ((op == NE && cmpVal != 0) ||
            (op == LT && cmpVal < 0)  ||
            (op == LE && cmpVal <= 0) ||
            (op == EQ && cmpVal == 0) ||
            (op == GT && cmpVal > 0)  ||
            (op == GE && cmpVal >= 0)) {

            RecId newIndex{block, slot};
            RelCacheTable::setSearchIndex(relId, &newIndex);
            return newIndex;
        }

        slot++;
    }

    return RecId{-1, -1};
}
int BlockAccess::renameRelation(char oldName[ATTR_SIZE],
                                char newName[ATTR_SIZE]) {

    RelCacheTable::resetSearchIndex(RELCAT_RELID);

    Attribute newRelName;
    strcpy(newRelName.sVal, newName);

    RecId recId = linearSearch(
        RELCAT_RELID, RELCAT_ATTR_RELNAME, newRelName, EQ);

    if (recId.block != -1 && recId.slot != -1)
        return E_RELEXIST;

    RelCacheTable::resetSearchIndex(RELCAT_RELID);

    Attribute oldRelName;
    strcpy(oldRelName.sVal, oldName);

    recId = linearSearch(
        RELCAT_RELID, RELCAT_ATTR_RELNAME, oldRelName, EQ);

    if (recId.block == -1 && recId.slot == -1)
        return E_RELNOTEXIST;

    RecBuffer relCatBuf(recId.block);
    Attribute relRecord[RELCAT_NO_ATTRS];
    relCatBuf.getRecord(relRecord, recId.slot);

    strcpy(relRecord[RELCAT_REL_NAME_INDEX].sVal, newName);
    relCatBuf.setRecord(relRecord, recId.slot);

    RelCacheTable::resetSearchIndex(ATTRCAT_RELID);

    int numAttrs = relRecord[RELCAT_NO_ATTRIBUTES_INDEX].nVal;

    for (int i = 0; i < numAttrs; i++) {
        RecId attrRecId = linearSearch(
            ATTRCAT_RELID, ATTRCAT_ATTR_RELNAME, oldRelName, EQ);

        RecBuffer attrBuf(attrRecId.block);
        Attribute attrRec[ATTRCAT_NO_ATTRS];
        attrBuf.getRecord(attrRec, attrRecId.slot);

        strcpy(attrRec[ATTRCAT_REL_NAME_INDEX].sVal, newName);
        attrBuf.setRecord(attrRec, attrRecId.slot);
    }

    return SUCCESS;
}
int BlockAccess::renameAttribute(char relName[ATTR_SIZE],
                                 char oldName[ATTR_SIZE],
                                 char newName[ATTR_SIZE]) {

    RelCacheTable::resetSearchIndex(RELCAT_RELID);

    Attribute relNameAttr;
    strcpy(relNameAttr.sVal, relName);

    RecId relRecId = linearSearch(
        RELCAT_RELID, RELCAT_ATTR_RELNAME, relNameAttr, EQ);

    if (relRecId.block == -1 && relRecId.slot == -1)
        return E_RELNOTEXIST;

    RelCacheTable::resetSearchIndex(ATTRCAT_RELID);

    RecId attrToRename{-1, -1};
    Attribute attrRec[ATTRCAT_NO_ATTRS];

    while (true) {
        RecId recId = linearSearch(
            ATTRCAT_RELID, ATTRCAT_ATTR_RELNAME, relNameAttr, EQ);

        if (recId.block == -1 && recId.slot == -1)
            break;

        RecBuffer buf(recId.block);
        buf.getRecord(attrRec, recId.slot);

        if (strcmp(attrRec[ATTRCAT_ATTR_NAME_INDEX].sVal, newName) == 0)
            return E_ATTREXIST;

        if (strcmp(attrRec[ATTRCAT_ATTR_NAME_INDEX].sVal, oldName) == 0) {
            attrToRename = recId;
            break;
        }
    }

    if (attrToRename.block == -1 && attrToRename.slot == -1)
        return E_ATTRNOTEXIST;

    RecBuffer attrBuf(attrToRename.block);
    attrBuf.getRecord(attrRec, attrToRename.slot);

    strcpy(attrRec[ATTRCAT_ATTR_NAME_INDEX].sVal, newName);
    attrBuf.setRecord(attrRec, attrToRename.slot);

    return SUCCESS;
}

int BlockAccess::insert(int relId, Attribute *record) {
    // get the relation catalog entry from relation cache
    // ( use RelCacheTable::getRelCatEntry() of Cache Layer)
    RelCatEntry relCatEntry;
    RelCacheTable::getRelCatEntry(relId, &relCatEntry);

    // set the blocknum to the first block of the relation
    int blockNum = relCatEntry.firstBlk;


    // rec_id will be used to store where the new record will be inserted
    RecId rec_id = {-1, -1};

    int numOfSlots = relCatEntry.numSlotsPerBlk;
    int numOfAttributes = relCatEntry.numAttrs;

    int prevBlockNum = -1;

    
    /*
        Traversing the linked list of existing record blocks of the relation
        until a free slot is found OR
        until the end of the list is reached
    */
    while (blockNum != -1) {
         // create a RecBuffer object for blockNum (using appropriate constructor!)
        RecBuffer recBuffer(blockNum);
         // get header of block(blockNum) using RecBuffer::getHeader() function
        HeadInfo header;
        recBuffer.getHeader(&header);

        // get header of block(blockNum) using RecBuffer::getHeader() function
        unsigned char *slotMap = (unsigned char *)malloc(sizeof(unsigned char) * header.numSlots);
        recBuffer.getSlotMap(slotMap);

        // search for free slot in the block 'blockNum' and store it's rec-id in rec_id
        // (Free slot can be found by iterating over the slot map of the block)
            for (int slot = 0; slot < header.numSlots; slot++) {
            if (slotMap[slot] == SLOT_UNOCCUPIED) {
                rec_id.block = blockNum;
                rec_id.slot = slot;
                break;
            }
            }
             /* if a free slot is found, set rec_id and discontinue the traversal
           of the linked list of record blocks (break from the loop) */
        /* slot map stores SLOT_UNOCCUPIED if slot is free and
           SLOT_OCCUPIED if slot is occupied) */

            if (rec_id.slot != -1 and rec_id.block != -1) {
            break;
            }
             /* otherwise, continue to check the next block by updating the
           block numbers as follows:
              update prevBlockNum = blockNum
              update blockNum = header.rblock (next element in the linked
                                               list of record blocks)
        */
            prevBlockNum = blockNum;
            blockNum = header.rblock;

    }
    
    //  if no free slot is found in existing record blocks (rec_id = {-1, -1}) 
    if (rec_id.block == -1 and rec_id.slot == -1) {
        // if relation is RELCAT, do not allocate any more blocks
        //     return E_MAXRELATIONS;
        if (relId == RELCAT_RELID) {
            return E_MAXRELATIONS;
        }

        // Otherwise,
        // get a new record block (using the appropriate RecBuffer constructor!)
        // get the block number of the newly allocated block
        RecBuffer blockBuffer;
        blockNum = blockBuffer.getBlockNum();
         // (use BlockBuffer::getBlockNum() function)
        // let ret be the return value of getBlockNum() function call
        if (blockNum == E_DISKFULL) {
        return E_DISKFULL;
        }
         // Assign rec_id.block = new block number(i.e. ret) and rec_id.slot = 0
        rec_id.block = blockNum;
        rec_id .slot = 0;

         /*
            set the header of the new record block such that it links with
            existing record blocks of the relation
            set the block's header as follows:
            blockType: REC, pblock: -1
            lblock
                  = -1 (if linked list of existing record blocks was empty
                         i.e this is the first insertion into the relation)
                  = prevBlockNum (otherwise),
            rblock: -1, numEntries: 0,
            numSlots: numOfSlots, numAttrs: numOfAttributes
            (use BlockBuffer::setHeader() function)
        */   
        HeadInfo blockheader;
        blockheader.pblock = blockheader.rblock = -1;
        blockheader.blockType = REC;
        blockheader.lblock = -1;
        blockheader.lblock=-1;
        blockheader.numAttrs = relCatEntry.numAttrs;
        blockheader.numEntries = 0;
        blockheader.numSlots = relCatEntry.numSlotsPerBlk;
        blockBuffer.setHeader(&blockheader);

         /*
            set block's slot map with all slots marked as free
            (i.e. store SLOT_UNOCCUPIED for all the entries)
            (use RecBuffer::setSlotMap() function)
        */
        unsigned char *slotMap = (unsigned char *)malloc(sizeof(unsigned char) * relCatEntry.numSlotsPerBlk);
        for (int slot = 0; slot < relCatEntry.numSlotsPerBlk; slot++) {
        slotMap[slot] = SLOT_UNOCCUPIED;
        }
        blockBuffer.setSlotMap(slotMap);

        // update the linked list of blocks of the relation
        if (prevBlockNum != -1){
             // create a RecBuffer object for prevBlockNum
            // get the header of the block prevBlockNum and
            // update the rblock field of the header to the new block
            // number i.e. rec_id.block
            // (use BlockBuffer::setHeader() function)
            RecBuffer prevBuffer(prevBlockNum);
            HeadInfo prevHeader;
            prevBuffer.getHeader(&prevHeader);
            prevHeader.rblock = blockNum;
            prevBuffer.setHeader(&prevHeader);
        }else{
             // update first block field in the relation catalog entry to the
            // new block (using RelCacheTable::setRelCatEntry() function)
            relCatEntry.firstBlk = rec_id.block;
            RelCacheTable::setRelCatEntry(relId, &relCatEntry);
        }
        relCatEntry.lastBlk = rec_id.block;
        RelCacheTable::setRelCatEntry(relId, &relCatEntry);
    }

         // create a RecBuffer object for rec_id.block
    // insert the record into rec_id'th slot using RecBuffer.setRecord()) 
        RecBuffer blockBuffer(rec_id.block);
        int ret= blockBuffer.setRecord(record,rec_id.slot);
        if(ret!=SUCCESS){
        printf("Record not saved successfully.\n");
                exit(1);
        }
       
        /* update the slot map of the block by marking entry of the slot to
       which record was inserted as occupied) */
    // (ie store SLOT_OCCUPIED in free_slot'th entry of slot map)
    // (use RecBuffer::getSlotMap() and RecBuffer::setSlotMap() functions)
        unsigned char *slotMap=(unsigned char *)malloc(sizeof(unsigned char )*relCatEntry.numSlotsPerBlk);
        blockBuffer.getSlotMap(slotMap);
        slotMap[rec_id.slot]=SLOT_OCCUPIED;
        blockBuffer.setSlotMap(slotMap);
            
         // increment the numEntries field in the header of the block to
    // which record was inserted
    // (use BlockBuffer::getHeader() and BlockBuffer::setHeader() functions)
        HeadInfo header;
        blockBuffer.getHeader(&header);
        header.numEntries=header.numEntries+1;
        blockBuffer.setHeader(&header);

        // Increment the number of records field in the relation cache entry for
    // the relation. (use RelCacheTable::setRelCatEntry function)
        relCatEntry.numRecs++;
        RelCacheTable::setRelCatEntry(relId,&relCatEntry);

        return SUCCESS;
        }