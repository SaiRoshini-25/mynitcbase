#include "OpenRelTable.h"

#include <cstdlib>
#include <cstring>

// OpenRelTableMetaInfo OpenRelTable::tableMetaInfo[MAX_OPEN];

OpenRelTable::OpenRelTable(){
    for(int i=0;i<MAX_OPEN;i++){
        RelCacheTable::relCache[i]=nullptr;
        AttrCacheTable::attrCache[i]=nullptr;
        //tableMetaInfo[i].free = true;
    }

    RecBuffer relCatBlock(RELCAT_BLOCK);

    Attribute relCatRecord[RELCAT_NO_ATTRS];
    relCatBlock.getRecord(relCatRecord,RELCAT_SLOTNUM_FOR_RELCAT);

    struct RelCacheEntry relCacheEntry;
    RelCacheTable::recordToRelCatEntry(relCatRecord,&relCacheEntry.relCatEntry);
    relCacheEntry.recId.block=RELCAT_BLOCK;
    relCacheEntry.recId.slot=RELCAT_SLOTNUM_FOR_RELCAT;

    RelCacheTable::relCache[RELCAT_RELID]=(struct RelCacheEntry *)malloc(sizeof(RelCacheEntry));
    *(RelCacheTable::relCache[RELCAT_RELID])=relCacheEntry;

    Attribute attrCatRecord[ATTRCAT_NO_ATTRS];
    relCatBlock.getRecord(attrCatRecord,RELCAT_SLOTNUM_FOR_ATTRCAT);

    RelCacheEntry attrCatRelEntry;
    RelCacheTable::recordToRelCatEntry(attrCatRecord,&attrCatRelEntry.relCatEntry);

    attrCatRelEntry.recId.block=RELCAT_BLOCK;
    attrCatRelEntry.recId.slot=RELCAT_SLOTNUM_FOR_ATTRCAT;

    RelCacheTable::relCache[ATTRCAT_RELID]=(struct RelCacheEntry *)malloc(sizeof(RelCacheEntry));
    *(RelCacheTable::relCache[ATTRCAT_RELID])=attrCatRelEntry;

    // tableMetaInfo[RELCAT_RELID].free = false;
    // strcpy(tableMetaInfo[RELCAT_RELID].relName, RELCAT_RELNAME);
    // tableMetaInfo[ATTRCAT_RELID].free = false;
    // strcpy(tableMetaInfo[ATTRCAT_RELID].relName, ATTRCAT_RELNAME);

    RecBuffer attrCatBlock(ATTRCAT_BLOCK);
    AttrCacheEntry *prev=nullptr;
    AttrCacheEntry *head=nullptr;

    for(int i=0;i<RELCAT_NO_ATTRS;i++){
        Attribute attrCatRecord[ATTRCAT_NO_ATTRS];
        attrCatBlock.getRecord(attrCatRecord,i);
        
        AttrCacheEntry *curr=(struct AttrCacheEntry *)malloc(sizeof(AttrCacheEntry));
        AttrCacheTable::recordToAttrCatEntry(attrCatRecord,&curr->attrCatEntry);
        curr->recId.block=ATTRCAT_BLOCK;
        curr->recId.slot=i;
        curr->next=nullptr;
        if(head==nullptr){
            head=curr;
        }
        else{
            prev->next=curr;
        }
        prev=curr;
    
    }
    AttrCacheTable::attrCache[RELCAT_RELID]=head;
    prev=nullptr;
    head=nullptr;
    for(int i=RELCAT_NO_ATTRS;i<RELCAT_NO_ATTRS+ATTRCAT_NO_ATTRS;i++){
        Attribute attrRecord[ATTRCAT_NO_ATTRS];
        attrCatBlock.getRecord(attrRecord,i);
        AttrCacheEntry *curr=(AttrCacheEntry *)malloc(sizeof(AttrCacheEntry));
        AttrCacheTable::recordToAttrCatEntry(attrRecord,&curr->attrCatEntry);
        curr->recId.block=ATTRCAT_BLOCK;
        curr->recId.slot=i;
        curr->next=nullptr;
        if(head==nullptr){
            head=curr;
        }
        else{
            prev->next=curr;
        }
        prev=curr;
    
    }
    AttrCacheTable::attrCache[ATTRCAT_RELID]=head;
}

OpenRelTable::~OpenRelTable(){
    for(int i=0;i<MAX_OPEN;i++){
        if(RelCacheTable::relCache[i]!=nullptr){
            free(RelCacheTable::relCache[i]);
            RelCacheTable::relCache[i]=nullptr;
        }
        AttrCacheEntry *curr=AttrCacheTable::attrCache[i];
        while(curr!=nullptr){
            AttrCacheEntry *next=curr->next;
            free(curr);
            curr=next;
        }
        AttrCacheTable::attrCache[i]=nullptr;
    }
}

//stage-3 q1

// int OpenRelTable::getFreeOpenRelTableEntry() {
//   for (int i = 0; i < MAX_OPEN; i++) {
//     if (tableMetaInfo[i].free) {
//       return i;
//     }
//   }
//   return E_CACHEFULL;
// }

// int OpenRelTable::getRelId(char relName[ATTR_SIZE]) {
//   for (int i = 0; i < MAX_OPEN; i++) {
//     if (!tableMetaInfo[i].free && strcmp(tableMetaInfo[i].relName, relName) == 0) {
//       return i;
//     }
//   }
//   return E_RELNOTOPEN;
// }

// int OpenRelTable::openRel(char relName[ATTR_SIZE]) {
//   int relId = getRelId(relName);
//   if(relId >= 0){
//     return relId;
//   }

//   relId = getFreeOpenRelTableEntry();
//   if(relId == E_CACHEFULL){
//     return E_CACHEFULL;
//   }

//   // Search for relation in Relation Catalog
//   RelCatEntry relCatEntry;
//   RelCacheTable::getRelCatEntry(RELCAT_RELID, &relCatEntry);

//   int currBlock = relCatEntry.firstBlk;
//   bool found = false;
//   RecId relCatRecId;
//   Attribute relCatRecord[RELCAT_NO_ATTRS];

//   while(currBlock != -1){
//       RecBuffer blockBuffer(currBlock);
//       HeadInfo head;
//       blockBuffer.getHeader(&head);

//       for(int i=0; i<head.numSlots; i++){
//           blockBuffer.getRecord(relCatRecord, i);
//           if(strcmp(relCatRecord[RELCAT_REL_NAME_INDEX].sVal, relName) == 0){
//               found = true;
//               relCatRecId.block = currBlock;
//               relCatRecId.slot = i;
//               break;
//           }
//       }
//       if(found) break;
//       currBlock = head.rblock;
//   }

//   if(!found){
//       return E_RELNOTEXIST;
//   }

//   // Create RelCacheEntry
//   RelCacheEntry *relCacheEntry = (RelCacheEntry*)malloc(sizeof(RelCacheEntry));
//   RelCacheTable::recordToRelCatEntry(relCatRecord, &relCacheEntry->relCatEntry);
//   relCacheEntry->recId = relCatRecId;
//   relCacheEntry->dirty = false;
//   relCacheEntry->searchIndex = {-1, -1};
  
//   RelCacheTable::relCache[relId] = relCacheEntry;

//   // Load Attributes
//   RelCatEntry attrCatRelEntry;
//   RelCacheTable::getRelCatEntry(ATTRCAT_RELID, &attrCatRelEntry);
  
//   currBlock = attrCatRelEntry.firstBlk;
//   AttrCacheEntry *head = nullptr;
//   AttrCacheEntry *prev = nullptr;

//   while(currBlock != -1){
//       RecBuffer blockBuffer(currBlock);
//       HeadInfo header;
//       blockBuffer.getHeader(&header);
      
//       for(int i=0; i<header.numSlots; i++){
//           Attribute attrCatRecord[ATTRCAT_NO_ATTRS];
//           blockBuffer.getRecord(attrCatRecord, i);

//           if(strcmp(attrCatRecord[ATTRCAT_REL_NAME_INDEX].sVal, relName) == 0){
//               AttrCacheEntry *entry = (AttrCacheEntry*)malloc(sizeof(AttrCacheEntry));
//               AttrCacheTable::recordToAttrCatEntry(attrCatRecord, &entry->attrCatEntry);
//               entry->recId.block = currBlock;
//               entry->recId.slot = i;
//               entry->dirty = false;
//               entry->searchIndex = {-1, -1};
//               entry->next = nullptr;

//               if(head == nullptr){
//                   head = entry;
//               } else {
//                   prev->next = entry;
//               }
//               prev = entry;
//           }
//       }
//       currBlock = header.rblock;
//   }

//   AttrCacheTable::attrCache[relId] = head;

//   tableMetaInfo[relId].free = false;
//   strcpy(tableMetaInfo[relId].relName, relName);

//   return relId;
// }

// int OpenRelTable::closeRel(int relId) {
//   if (relId == RELCAT_RELID || relId == ATTRCAT_RELID) {
//     return E_NOTPERMITTED;
//   }

//   if (relId < 0 || relId >= MAX_OPEN) {
//     return E_OUTOFBOUND;
//   }

//   if (tableMetaInfo[relId].free) {
//     return E_RELNOTOPEN;
//   }

//   if (RelCacheTable::relCache[relId] != nullptr) {
//       free(RelCacheTable::relCache[relId]);
//       RelCacheTable::relCache[relId] = nullptr;
//   }

//   AttrCacheEntry *curr = AttrCacheTable::attrCache[relId];
//   while (curr != nullptr) {
//     AttrCacheEntry *next = curr->next;
//     free(curr);
//     curr = next;
//   }
//   AttrCacheTable::attrCache[relId] = nullptr;

//   tableMetaInfo[relId].free = true;

//   return SUCCESS;
// }