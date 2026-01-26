//block access

// RecId BlockAccess::linearSearch(int relId,char attrName[ATTR_SIZE],union Attribute value,int op){
//     RecId prevRecId;
//     if(RelCacheTable::getSearchIndex(relId,&prevRecId)!=SUCCESS){
//         return RecId{-1,-1};
//     }
//     int block,slot;
//     if(prevRecId.block==-1&& prevRecId.slot==-1){
//         RelCatEntry relCatEntry;
//         RelCacheTable::getRelCatEntry(relId,&relCatEntry);
//         block=relCatEntry.firstBlk;
//         slot=0;
//     }else{
//         block=prevRecId.block;
//         slot=prevRecId.slot+1;
//     }

//     AttrCatEntry attrCatEntry;
//     if(AttrCacheTable::getAttrCatEntry(relId,attrName,&attrCatEntry) != SUCCESS){
//         return {-1, -1};
//     }

//     while(block!=-1){
//         RecBuffer recBuffer(block);
//         HeadInfo head;
//         recBuffer.getHeader(&head);
        
//         unsigned char slotMap[head.numSlots];
//         recBuffer.getSlotMap(slotMap);
//         if(slot>=head.numSlots){
//             block=head.rblock;
//             slot=0;
//             continue;
//         }
//         if(slotMap[slot]==SLOT_UNOCCUPIED){
//             slot++;
//             continue;
//         }
//         Attribute record[head.numAttrs];
//         recBuffer.getRecord(record,slot);

//         int offset=attrCatEntry.offset;
        
//         int cmpVal=compareAttrs(record[offset],value,attrCatEntry.attrType);
//         if(
//             (op==NE&&cmpVal!=0)||
//             (op==EQ&&cmpVal==0)||
//             (op==GT&&cmpVal>0)||
//             (op==GE&&cmpVal>=0)||
//             (op==LT&&cmpVal<0)||
//             (op==LE&&cmpVal<=0)
//         ){
//             RecId newIndex={block,slot};
//             RelCacheTable::setSearchIndex(relId,&newIndex);
//             return newIndex;
//         }
//         slot++;
//         }
//         RecId invalid={-1,-1};
//         RelCacheTable::setSearchIndex(relId,&invalid);
//         return invalid;
// }

// int BlockAccess::renameRelation(char oldRelName[ATTR_SIZE],char newRelName[ATTR_SIZE]){
//     RelCacheTable::resetSearchIndex(RELCAT_RELID);
//     Attribute newRelationName;
//     strcpy(newRelationName.sVal,newRelName);
//     RecId newRelationRecId=BlockAccess::linearSearch(RELCAT_RELID,RELCAT_ATTR_RELNAME,newRelationName,EQ);
//     if(newRelationRecId.block!=-1&&newRelationRecId.slot!=-1){
//         return E_RELEXIST;
//     }
//     RelCacheTable::resetSearchIndex(RELCAT_RELID);

//     Attribute oldRelationName;
//     strcpy(oldRelationName.sVal,oldRelName);
//     RecId oldRelationRecId =BlockAccess::linearSearch(RELCAT_RELID, RELCAT_ATTR_RELNAME, oldRelationName, EQ);
//     if(oldRelationRecId.block==-1&&oldRelationRecId.slot==-1){
//         return E_RELNOTEXIST;
//     }

//     RecBuffer relCatBuf(oldRelationRecId.block);
//     Attribute CatRecord[RELCAT_NO_ATTRS];

//     relCatBuf.getRecord(CatRecord,oldRelationRecId.slot);
//     strcpy(CatRecord[RELCAT_REL_NAME_INDEX].sVal, newRelName);
//     relCatBuf.setRecord(CatRecord, oldRelationRecId.slot);
//     RelCacheTable::resetSearchIndex(ATTRCAT_RELID);
//     for(int i=0;i<CatRecord[RELCAT_NO_ATTRIBUTES_INDEX].nVal;i++){
//         oldRelationRecId=BlockAccess::linearSearch(ATTRCAT_RELID,ATTRCAT_ATTR_RELNAME,oldRelationName,EQ);
//         if (oldRelationRecId.block == -1 && oldRelationRecId.slot == -1) {
//         break;   // SAFETY BREAK
//         }
//         RecBuffer attrCatBuf(oldRelationRecId.block);
//         Attribute attrCatRecord[ATTRCAT_NO_ATTRS];
//         attrCatBuf.getRecord(attrCatRecord,oldRelationRecId.slot);
//         strcpy(attrCatRecord[ATTRCAT_REL_NAME_INDEX].sVal,newRelName);
//         attrCatBuf.setRecord(attrCatRecord,oldRelationRecId.slot);
//     }
//     return SUCCESS;    
// }

// // int BlockAccess::renameAttribute(char relName[ATTR_SIZE],char oldName[ATTR_SIZE],char newRelName[ATTR_SIZE]){
// //     RelCacheTable::resetSearchIndex(RELCAT_RELID);
// //     Attribute relNameAttr;
// //     strcpy(relNameAttr.sVal,relName);
// //     RecId relRecId=BlockAccess::linearSearch(RELCAT_RELID,RELCAT_ATTR_RELNAME,relNameAttr,EQ);
// //     if(relRecId.block==-1&&relRecId.slot==-1){
// //         return E_RELNOTEXIST;
// //     }
// //     RelCacheTable::resetSearchIndex(ATTRCAT_RELID);
// //     RecId attrToRenameRecId{-1,-1};
// //     Attribute attrCatEntryRecord[ATTRCAT_NO_ATTRS];
// //     while(true){
// //         RecId RecIds=BlockAccess::linearSearch(ATTRCAT_RELID,ATTRCAT_ATTR_RELNAME,relNameAttr,EQ);
// //         if(RecIds.block==-1&&RecIds.slot==-1){
// //             break;
// //         }
// //         RecBuffer attrCatBuf(RecIds.block);
// //         Attribute attrCatEntryRecord[ATTRCAT_NO_ATTRS];
// //         attrCatBuf.getRecord(attrCatEntryRecord,RecIds.slot);
// //         if(strcmp(attrCatEntryRecord[ATTRCAT_ATTR_NAME_INDEX].sVal,oldName)==0){
// //             attrToRenameRecId=RecIds;
// //             break;
// //         }
// //         if(strcmp(attrCatEntryRecord->sVal,newRelName)==0){
// //             return E_ATTREXIST;
// //         }

// //     }
// //     if(attrToRenameRecId.block==-1&&attrToRenameRecId.slot==-1){
// //         return E_ATTRNOTEXIST;
// //     }
// //     RecBuffer attrCatBuf(attrToRenameRecId.block);
// //     attrCatBuf.getRecord(attrCatEntryRecord,attrToRenameRecId.slot);
// //     strcpy(attrCatEntryRecord[ATTRCAT_ATTR_NAME_INDEX].sVal,newRelName);
// //     attrCatBuf.setRecord(attrCatEntryRecord,attrToRenameRecId.slot);
// //     return SUCCESS;
// // }
// int BlockAccess::renameAttribute(char relName[ATTR_SIZE],char oldName[ATTR_SIZE],char newRelName[ATTR_SIZE]){

//     RelCacheTable::resetSearchIndex(RELCAT_RELID);

//     Attribute relNameAttr;
//     strcpy(relNameAttr.sVal,relName);

//     RecId relRecId=BlockAccess::linearSearch(RELCAT_RELID,RELCAT_ATTR_RELNAME,relNameAttr,EQ);

//     if(relRecId.block==-1&&relRecId.slot==-1){
//         return E_RELNOTEXIST;
//     }

//     RelCacheTable::resetSearchIndex(ATTRCAT_RELID);

//     RecId attrToRenameRecId{-1,-1};
//     Attribute attrCatEntryRecord[ATTRCAT_NO_ATTRS];

//     while(true){

//         RecId RecIds=BlockAccess::linearSearch(ATTRCAT_RELID,ATTRCAT_ATTR_RELNAME,relNameAttr,EQ);

//         if(RecIds.block==-1&&RecIds.slot==-1){
//             break;
//         }

//         RecBuffer attrCatBuf(RecIds.block);
//         attrCatBuf.getRecord(attrCatEntryRecord,RecIds.slot);
//         //  if(strcmp(attrCatEntryRecord[ATTRCAT_ATTR_NAME_INDEX].sVal,oldName)==0){
//         //     attrToRenameRecId=RecIds;
//         //     break;
//         // }

//         // if(strcmp(attrCatEntryRecord[ATTRCAT_ATTR_NAME_INDEX].sVal,newRelName)==0){
//         //     return E_ATTREXIST;
//         // }
//         if(strcmp(attrCatEntryRecord[ATTRCAT_ATTR_NAME_INDEX].sVal,newRelName)==0){
//         RelCacheTable::resetSearchIndex(ATTRCAT_RELID);
//         return E_ATTREXIST;
//         }

//         if(strcmp(attrCatEntryRecord[ATTRCAT_ATTR_NAME_INDEX].sVal,oldName)==0){
//         attrToRenameRecId=RecIds;
//         }

       
//     }
//     if(attrToRenameRecId.block==-1&&attrToRenameRecId.slot==-1){
//         return E_ATTRNOTEXIST;
//     }

//     RelCacheTable::resetSearchIndex(ATTRCAT_RELID);
//     if(attrToRenameRecId.block==-1&&attrToRenameRecId.slot==-1){
//         return E_ATTRNOTEXIST;
//     }

//     RecBuffer attrCatBuf(attrToRenameRecId.block);
//     Attribute attrCatEntryRecord[ATTRCAT_NO_ATTRS];
//     attrCatBuf.getRecord(attrCatEntryRecord,attrToRenameRecId.slot);

//     strcpy(attrCatEntryRecord[ATTRCAT_ATTR_NAME_INDEX].sVal,newRelName);
//     attrCatBuf.setRecord(attrCatEntryRecord,attrToRenameRecId.slot);

//     return SUCCESS;
// }

// #include "BlockAccess.h"
// #include "../define/constants.h"
// #include <cstring>
// #include "../Buffer/BlockBuffer.h"

// /* ------------------------------------------------------------ */
// /* LINEAR SEARCH */
// /* ------------------------------------------------------------ */
// RecId BlockAccess::linearSearch(int relId,
//                                 char attrName[ATTR_SIZE],
//                                 union Attribute value,
//                                 int op) {

//     RecId prevRecId;
//     if (RelCacheTable::getSearchIndex(relId, &prevRecId) != SUCCESS) {
//         return {-1, -1};
//     }

//     int block, slot;

//     if (prevRecId.block == -1 && prevRecId.slot == -1) {
//         RelCatEntry relCatEntry;
//         RelCacheTable::getRelCatEntry(relId, &relCatEntry);
//         block = relCatEntry.firstBlk;
//         slot = 0;
//     } else {
//         block = prevRecId.block;
//         slot  = prevRecId.slot + 1;
//     }

//     AttrCatEntry attrCatEntry;
//     if (AttrCacheTable::getAttrCatEntry(relId, attrName, &attrCatEntry) != SUCCESS) {
//         return {-1, -1};
//     }

//     while (block != -1) {
//         RecBuffer recBuffer(block);
//         HeadInfo head;
//         recBuffer.getHeader(&head);

//         unsigned char slotMap[head.numSlots];
//         recBuffer.getSlotMap(slotMap);

//         if (slot >= head.numSlots) {
//             block = head.rblock;
//             slot = 0;
//             continue;
//         }

//         if (slotMap[slot] == SLOT_UNOCCUPIED) {
//             slot++;
//             continue;
//         }

//         Attribute record[head.numAttrs];
//         recBuffer.getRecord(record, slot);

//         int cmpVal = compareAttrs(record[attrCatEntry.offset],
//                                   value,
//                                   attrCatEntry.attrType);

//         if ((op == NE && cmpVal != 0) ||
//             (op == EQ && cmpVal == 0) ||
//             (op == GT && cmpVal > 0) ||
//             (op == GE && cmpVal >= 0) ||
//             (op == LT && cmpVal < 0) ||
//             (op == LE && cmpVal <= 0)) {

//             RecId newIndex = {block, slot};
//             RelCacheTable::setSearchIndex(relId, &newIndex);
//             return newIndex;
//         }

//         slot++;
//     }

//     RecId invalid = {-1, -1};
//     RelCacheTable::setSearchIndex(relId, &invalid);
//     return invalid;
// }

// /* ------------------------------------------------------------ */
// /* RENAME RELATION */
// /* ------------------------------------------------------------ */
// int BlockAccess::renameRelation(char oldRelName[ATTR_SIZE],
//                                 char newRelName[ATTR_SIZE]) {

//     RelCacheTable::resetSearchIndex(RELCAT_RELID);

//     Attribute newRelationName;
//     strcpy(newRelationName.sVal, newRelName);

//     RecId recId = BlockAccess::linearSearch(
//         RELCAT_RELID, RELCAT_ATTR_RELNAME, newRelationName, EQ);

//     if (recId.block != -1 && recId.slot != -1) {
//         return E_RELEXIST;
//     }

//     RelCacheTable::resetSearchIndex(RELCAT_RELID);

//     Attribute oldRelationName;
//     strcpy(oldRelationName.sVal, oldRelName);

//     recId = BlockAccess::linearSearch(
//         RELCAT_RELID, RELCAT_ATTR_RELNAME, oldRelationName, EQ);

//     if (recId.block == -1 && recId.slot == -1) {
//         return E_RELNOTEXIST;
//     }

//     RecBuffer relCatBuf(recId.block);
//     Attribute relCatRecord[RELCAT_NO_ATTRS];
//     relCatBuf.getRecord(relCatRecord, recId.slot);

//     strcpy(relCatRecord[RELCAT_REL_NAME_INDEX].sVal, newRelName);
//     relCatBuf.setRecord(relCatRecord, recId.slot);

//     RelCacheTable::resetSearchIndex(ATTRCAT_RELID);

//     while (true) {
//         RecId attrRecId = BlockAccess::linearSearch(
//             ATTRCAT_RELID, ATTRCAT_ATTR_RELNAME, oldRelationName, EQ);

//         if (attrRecId.block == -1 && attrRecId.slot == -1) {
//             break;
//         }

//         RecBuffer attrCatBuf(attrRecId.block);
//         Attribute attrCatRecord[ATTRCAT_NO_ATTRS];
//         attrCatBuf.getRecord(attrCatRecord, attrRecId.slot);

//         strcpy(attrCatRecord[ATTRCAT_REL_NAME_INDEX].sVal, newRelName);
//         attrCatBuf.setRecord(attrCatRecord, attrRecId.slot);
//     }

//     return SUCCESS;
// }

// /* ------------------------------------------------------------ */
// /* RENAME ATTRIBUTE */
// /* ------------------------------------------------------------ */
// int BlockAccess::renameAttribute(char relName[ATTR_SIZE],
//                                  char oldName[ATTR_SIZE],
//                                  char newName[ATTR_SIZE]) {

//     RelCacheTable::resetSearchIndex(RELCAT_RELID);

//     Attribute relNameAttr;
//     strcpy(relNameAttr.sVal, relName);

//     RecId relRecId = BlockAccess::linearSearch(
//         RELCAT_RELID, RELCAT_ATTR_RELNAME, relNameAttr, EQ);

//     if (relRecId.block == -1 && relRecId.slot == -1) {
//         return E_RELNOTEXIST;
//     }

//     RelCacheTable::resetSearchIndex(ATTRCAT_RELID);

//     RecId attrToRenameRecId = {-1, -1};
//     Attribute attrCatRecord[ATTRCAT_NO_ATTRS];

//     while (true) {
//         RecId recId = BlockAccess::linearSearch(
//             ATTRCAT_RELID, ATTRCAT_ATTR_RELNAME, relNameAttr, EQ);

//         if (recId.block == -1 && recId.slot == -1) {
//             break;
//         }

//         RecBuffer attrCatBuf(recId.block);
//         attrCatBuf.getRecord(attrCatRecord, recId.slot);

//         if (strcmp(attrCatRecord[ATTRCAT_ATTR_NAME_INDEX].sVal, newName) == 0) {
//             RelCacheTable::resetSearchIndex(ATTRCAT_RELID);
//             return E_ATTREXIST;
//         }

//         if (strcmp(attrCatRecord[ATTRCAT_ATTR_NAME_INDEX].sVal, oldName) == 0) {
//             attrToRenameRecId = recId;
//         }
//     }

//     RelCacheTable::resetSearchIndex(ATTRCAT_RELID);

//     if (attrToRenameRecId.block == -1 && attrToRenameRecId.slot == -1) {
//         return E_ATTRNOTEXIST;
//     }

//     RecBuffer attrCatBuf(attrToRenameRecId.block);
//     attrCatBuf.getRecord(attrCatRecord, attrToRenameRecId.slot);

//     strcpy(attrCatRecord[ATTRCAT_ATTR_NAME_INDEX].sVal, newName);
//     attrCatBuf.setRecord(attrCatRecord, attrToRenameRecId.slot);

//     return SUCCESS;
// }
