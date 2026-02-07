#include "AttrCacheTable.h"

#include <cstring>

//stage-4
AttrCacheEntry* AttrCacheTable::attrCache[MAX_OPEN];

int AttrCacheTable::getAttrCatEntry(int relId,char attrname[ATTR_SIZE],AttrCatEntry *attrCatBuf){
    if(relId<0||relId>=MAX_OPEN){
        return E_OUTOFBOUND;
    }
    if(attrCache[relId]==nullptr){
        return E_RELNOTOPEN;
    }
    for(AttrCacheEntry* entry = attrCache[relId]; entry != nullptr; entry = entry->next){
        if(strcmp(entry->attrCatEntry.attrName,attrname)==0){
            *attrCatBuf=entry->attrCatEntry;
            return SUCCESS;
        }
    }
    return E_ATTRNOTEXIST;
}

// AttrCacheEntry *AttrCacheTable::attrCache[MAX_OPEN];
int AttrCacheTable::getAttrCatEntry(int relId,int attroffset,AttrCatEntry*attrcatBuf){
    if(relId<0||relId>=MAX_OPEN){
        return E_OUTOFBOUND;}
    if(attrCache[relId]==nullptr){
        return E_RELNOTOPEN;
    }    
    for(AttrCacheEntry *entry=attrCache[relId];entry!=nullptr;entry=entry->next){
        if(entry->attrCatEntry.offset==attroffset){
            *attrcatBuf=entry->attrCatEntry;
            return SUCCESS;
        }
    }
    return E_ATTRNOTEXIST;
}

void AttrCacheTable::recordToAttrCatEntry(union Attribute record[ATTRCAT_NO_ATTRS],AttrCatEntry *attrCatEntry){
    strcpy(attrCatEntry->relName,record[ATTRCAT_REL_NAME_INDEX].sVal);
    strcpy(attrCatEntry->attrName,record[ATTRCAT_ATTR_NAME_INDEX].sVal);
    attrCatEntry->attrType=(int)record[ATTRCAT_ATTR_TYPE_INDEX].nVal;
    attrCatEntry->primaryFlag=(bool)record[ATTRCAT_PRIMARY_FLAG_INDEX].nVal;
    attrCatEntry->rootBlock=(int)record[ATTRCAT_ROOT_BLOCK_INDEX].nVal;
    attrCatEntry->offset=(int)record[ATTRCAT_OFFSET_INDEX].nVal;
}

void AttrCacheTable::attrCatEntryToRecord(AttrCatEntry *attrCatEntry, Attribute record[ATTRCAT_NO_ATTRS])
{
    strcpy(record[ATTRCAT_REL_NAME_INDEX].sVal, attrCatEntry->relName);
    strcpy(record[ATTRCAT_ATTR_NAME_INDEX].sVal, attrCatEntry->attrName);

    record[ATTRCAT_ATTR_TYPE_INDEX].nVal = attrCatEntry->attrType;
    record[ATTRCAT_PRIMARY_FLAG_INDEX].nVal = attrCatEntry->primaryFlag;
    record[ATTRCAT_ROOT_BLOCK_INDEX].nVal = attrCatEntry->rootBlock;
    record[ATTRCAT_OFFSET_INDEX].nVal = attrCatEntry->offset;

    // copy the rest of the fields in the record to the attrCacheEntry struct
}