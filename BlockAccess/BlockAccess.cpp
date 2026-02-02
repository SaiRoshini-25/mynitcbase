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
    // get the relation catalog entry using relId
    RelCatEntry relCatEntry;
    RelCacheTable::getRelCatEntry(relId, &relCatEntry);

    // set the blocknum to the first block of the relation
    int blockNum = relCatEntry.firstBlk;


    // reset the rec_id 
    RecId rec_id = {-1, -1};

    int numOfSlots = relCatEntry.numSlotsPerBlk;
    int numOfAttributes = relCatEntry.numAttrs;

    int prevBlockNum = -1;

    
    //  Traversing the linked list until a free slot is found OR
    //  until the end of the list is reached
    while (blockNum != -1) {
        RecBuffer recBuffer(blockNum);
        HeadInfo header;
        recBuffer.getHeader(&header);

        // get header of block(blockNum) using RecBuffer::getHeader() function
        unsigned char *slotMap = (unsigned char *)malloc(sizeof(unsigned char) * header.numSlots);
        recBuffer.getSlotMap(slotMap);

        // get a free slot using the slot map of the block  
            for (int slot = 0; slot < header.numSlots; slot++) {
            if (slotMap[slot] == SLOT_UNOCCUPIED) {
                rec_id.block = blockNum;
                rec_id.slot = slot;
                break;
            }
            }
            if (rec_id.slot != -1 and rec_id.block != -1) {
            break;
            }

            prevBlockNum = blockNum;
            blockNum = header.rblock;

    }
    
    // if no free slot found 
    if (rec_id.block == -1 and rec_id.slot == -1) {
        if (relId == RELCAT_RELID) {
            return E_MAXRELATIONS;
        }

        // get a new block for the relation 
        RecBuffer blockBuffer;
        blockNum = blockBuffer.getBlockNum();
        if (blockNum == E_DISKFULL) {
        return E_DISKFULL;
        }

        rec_id.block = blockNum;
        rec_id .slot = 0;

        // initialize the block's header    
        HeadInfo blockheader;
        blockheader.pblock = blockheader.rblock = -1;
        blockheader.blockType = REC;
        blockheader.lblock = -1;
        blockheader.lblock=-1;
        blockheader.numAttrs = relCatEntry.numAttrs;
        blockheader.numEntries = 0;
        blockheader.numSlots = relCatEntry.numSlotsPerBlk;
        blockBuffer.setHeader(&blockheader);

        // initialize the block's slot map
        unsigned char *slotMap = (unsigned char *)malloc(sizeof(unsigned char) * relCatEntry.numSlotsPerBlk);
        for (int slot = 0; slot < relCatEntry.numSlotsPerBlk; slot++) {
        slotMap[slot] = SLOT_UNOCCUPIED;
        }
        blockBuffer.setSlotMap(slotMap);

        // update the linked list of blocks of the relation
        if (prevBlockNum != -1){
            RecBuffer prevBuffer(prevBlockNum);
            HeadInfo prevHeader;
            prevBuffer.getHeader(&prevHeader);
            prevHeader.rblock = blockNum;
            prevBuffer.setHeader(&prevHeader);
        }else{
            relCatEntry.firstBlk = rec_id.block;
            RelCacheTable::setRelCatEntry(relId, &relCatEntry);
        }
        relCatEntry.lastBlk = rec_id.block;
        RelCacheTable::setRelCatEntry(relId, &relCatEntry);
    }

        // setting the record as dirty 
        RecBuffer blockBuffer(rec_id.block);
        int ret= blockBuffer.setRecord(record,rec_id.slot);
        if(ret!=SUCCESS){
        printf("Record not saved successfully.\n");
                exit(1);
        }
       
        // update the slot map of the block to mark the slot as occupied
        unsigned char *slotMap=(unsigned char *)malloc(sizeof(unsigned char )*relCatEntry.numSlotsPerBlk);
        blockBuffer.getSlotMap(slotMap);
        slotMap[rec_id.slot]=SLOT_OCCUPIED;
        blockBuffer.setSlotMap(slotMap);
            
        // increment the numEntries field in the header
        HeadInfo header;
        blockBuffer.getHeader(&header);
        header.numEntries=header.numEntries+1;
        blockBuffer.setHeader(&header);

        // Increment the number of records field in the relation cache entry
        relCatEntry.numRecs++;
        RelCacheTable::setRelCatEntry(relId,&relCatEntry);

        return SUCCESS;
        }