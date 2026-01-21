#include "BlockAccess.h"
#include "../define/constants.h"
#include <cstring>
RecId BlockAccess::linearSearch(int relId,char attrName[ATTR_SIZE],union Attribute value,int op){
    RecId prevRecId;
    if(RelCacheTable::getSearchIndex(relId,&prevRecId)!=SUCCESS){
        return RecId{-1,-1};
    }
    int block,slot;
    if(prevRecId.block==-1&& prevRecId.slot==-1){
        RelCatEntry relCatEntry;
        RelCacheTable::getRelCatEntry(relId,&relCatEntry);
        block=relCatEntry.firstBlk;
        slot=0;
    }else{
        block=prevRecId.block;
        slot=prevRecId.slot+1;
    }

    AttrCatEntry attrCatEntry;
    if(AttrCacheTable::getAttrCatEntry(relId,attrName,&attrCatEntry) != SUCCESS){
        return {-1, -1};
    }

    while(block!=-1){
        RecBuffer recBuffer(block);
        HeadInfo head;
        recBuffer.getHeader(&head);
        
        unsigned char slotMap[head.numSlots];
        recBuffer.getSlotMap(slotMap);
        if(slot>=head.numSlots){
            block=head.rblock;
            slot=0;
            continue;
        }
        if(slotMap[slot]==SLOT_UNOCCUPIED){
            slot++;
            continue;
        }
        Attribute record[head.numAttrs];
        recBuffer.getRecord(record,slot);

        int offset=attrCatEntry.offset;
        
        int cmpVal=compareAttrs(record[offset],value,attrCatEntry.attrType);
        if(
            (op==NE&&cmpVal!=0)||
            (op==EQ&&cmpVal==0)||
            (op==GT&&cmpVal>0)||
            (op==GE&&cmpVal>=0)||
            (op==LT&&cmpVal<0)||
            (op==LE&&cmpVal<=0)
        ){
            RecId newIndex={block,slot};
            RelCacheTable::setSearchIndex(relId,&newIndex);
            return newIndex;
        }
        slot++;
        }
        RecId invalid={-1,-1};
        RelCacheTable::setSearchIndex(relId,&invalid);
        return invalid;
    }    