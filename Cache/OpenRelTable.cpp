#include "OpenRelTable.h"
#include <cstdlib>
#include <cstring>
#define STUDENTS_RELID 2
#include "../Buffer/BlockBuffer.h"
#include "RelCacheTable.h"
#include "AttrCacheTable.h"
#include "../BlockAccess/BlockAccess.h"

OpenRelTableMetaInfo OpenRelTable::tableMetaInfo[MAX_OPEN];
OpenRelTable::OpenRelTable(){
    for(int i=0;i<MAX_OPEN;i++){
        RelCacheTable::relCache[i]=nullptr;
        AttrCacheTable::attrCache[i]=nullptr;
        tableMetaInfo[i].free=true;
    }
    // OPEN RELATIONCAT

    RecBuffer relCatBlock(RELCAT_BLOCK);
    Attribute relCatRec[RELCAT_NO_ATTRS];
    relCatBlock.getRecord(relCatRec,RELCAT_SLOTNUM_FOR_RELCAT);
    RelCacheEntry relCatEntry;
    RelCacheTable::recordToRelCatEntry(relCatRec,&relCatEntry.relCatEntry);
    relCatEntry.recId={RELCAT_BLOCK,RELCAT_SLOTNUM_FOR_RELCAT};
    RelCacheTable::relCache[RELCAT_RELID]=(RelCacheEntry*)malloc(sizeof(RelCacheEntry));
    *RelCacheTable::relCache[RELCAT_RELID]=relCatEntry;

    // OPEN ATTRIBUTECAT

    Attribute attrCatRelRec[RELCAT_NO_ATTRS];
    relCatBlock.getRecord(attrCatRelRec,RELCAT_SLOTNUM_FOR_ATTRCAT);
    RelCacheEntry attrCatRelEntry;
    RelCacheTable::recordToRelCatEntry(attrCatRelRec,&attrCatRelEntry.relCatEntry);
    attrCatRelEntry.recId={RELCAT_BLOCK,RELCAT_SLOTNUM_FOR_ATTRCAT};
    RelCacheTable::relCache[ATTRCAT_RELID]=(RelCacheEntry*)malloc(sizeof(RelCacheEntry));
    *RelCacheTable::relCache[ATTRCAT_RELID]=attrCatRelEntry;

    // LOAD ATTRIBUTES OF RELATIONCAT

    RecBuffer attrCatBlock(ATTRCAT_BLOCK);
    AttrCacheEntry *head=nullptr,*prev=nullptr;
    for(int i=0;i<RELCAT_NO_ATTRS;i++){
        Attribute rec[ATTRCAT_NO_ATTRS];
        attrCatBlock.getRecord(rec,i);
        AttrCacheEntry *node=(AttrCacheEntry*)malloc(sizeof(AttrCacheEntry));
        AttrCacheTable::recordToAttrCatEntry(rec,&node->attrCatEntry);
        node->recId={ATTRCAT_BLOCK,i};
        node->next=nullptr;
        if(!head)head=node;
        else prev->next=node;
        prev=node;
    }
    AttrCacheTable::attrCache[RELCAT_RELID]=head;

    // LOAD ATTRIBUTES OF ATTRIBUTECAT

    head=prev=nullptr;
    for(int i=RELCAT_NO_ATTRS;i<RELCAT_NO_ATTRS+ATTRCAT_NO_ATTRS;i++){
        Attribute rec[ATTRCAT_NO_ATTRS];
        attrCatBlock.getRecord(rec,i);
        AttrCacheEntry *node=(AttrCacheEntry*)malloc(sizeof(AttrCacheEntry));
        AttrCacheTable::recordToAttrCatEntry(rec,&node->attrCatEntry);
        node->recId={ATTRCAT_BLOCK,i};
        node->next=nullptr;
        if(!head)head=node;
        else prev->next=node;
        prev=node;
    }
    AttrCacheTable::attrCache[ATTRCAT_RELID]=head;

    tableMetaInfo[RELCAT_RELID].free=false;
    strcpy(tableMetaInfo[RELCAT_RELID].relName,"RELATIONCAT");
    tableMetaInfo[ATTRCAT_RELID].free=false;
    strcpy(tableMetaInfo[ATTRCAT_RELID].relName,"ATTRIBUTECAT");  
}

OpenRelTable::~OpenRelTable(){
    for(int i=2;i<MAX_OPEN;i++){
        if(!tableMetaInfo[i].free){
            OpenRelTable::closeRel(i);
        }
    }
    for(int i=0;i<2;i++){
        if(RelCacheTable::relCache[i]){
            free(RelCacheTable::relCache[i]);
            RelCacheTable::relCache[i]=nullptr;
        }
    }

    /* FIX: ATTRIBUTE CACHE IS A LINKED LIST → FREE ALL NODES */
    for(int i=0;i<2;i++){
        AttrCacheEntry *curr = AttrCacheTable::attrCache[i];
        while(curr){
            AttrCacheEntry *next = curr->next;
            free(curr);
            curr = next;
        }
        AttrCacheTable::attrCache[i]=nullptr;
    }
}

int OpenRelTable::getFreeOpenRelTableEntry(){
    for(int i=0;i<MAX_OPEN;i++){
        if(tableMetaInfo[i].free){
            return i;
        }
    }
    return E_CACHEFULL;
}
int OpenRelTable::getRelId(char relName[ATTR_SIZE]){
    for(int i=0;i<MAX_OPEN;i++){
        if(!tableMetaInfo[i].free && strcmp(tableMetaInfo[i].relName,relName)==0){
            return i;
        }
    }
    return E_RELNOTOPEN;
}

int OpenRelTable::openRel(char relName[ATTR_SIZE]){
     /************ Check if relation already open ************/
    int relId=getRelId(relName);
    if(relId>=0){
        return relId;
    }
     /************ Find a free slot in Open Relation Table ************/
    relId=OpenRelTable::getFreeOpenRelTableEntry();
    if(relId<0){
        return E_CACHEFULL;
    }
    /****** Setting up Relation Cache entry for the relation ******/
    // search for the entry with relation name, relName, 
	// in the Relation Catalog using BlockAccess::linearSearch().
    //* Care should be taken to reset the searchIndex of the relation RELCAT_RELID
    //* before calling linearSearch().

  	// relcatRecId stores the rec-id of the relation `relName` in the Relation Catalog
    Attribute attrVal;
    strcpy(attrVal.sVal,relName);
    RelCacheTable::resetSearchIndex(RELCAT_RELID);
    RecId relcatRecId=BlockAccess::linearSearch(RELCAT_RELID,(char*)RELCAT_ATTR_RELNAME,attrVal,EQ);
    if(relcatRecId.block==-1 and relcatRecId.slot==-1){
        return E_RELNOTEXIST;
    }
    // TODO: read the record entry corresponding to relcatRecId and create a relCacheEntry
	// TODO: on it using RecBuffer::getRecord() and RelCacheTable::recordToRelCatEntry().
    RecBuffer relCatBlock(relcatRecId.block);
    Attribute relCatRecord[RELCAT_NO_ATTRS];
    relCatBlock.getRecord(relCatRecord,relcatRecId.slot);
    RelCacheEntry *relCacheEntry=(RelCacheEntry*)malloc(sizeof(RelCacheEntry));
    RelCacheTable::recordToRelCatEntry(relCatRecord,&(relCacheEntry->relCatEntry));
    relCacheEntry->recId=relcatRecId;
    
    RelCacheTable::relCache[relId]=relCacheEntry;

    /****** Setting up Attribute Cache entry for the relation ******/

	/*iterate over all the entries in the Attribute Catalog corresponding to each
	attribute of the relation relName by multiple calls of BlockAccess::linearSearch()
	care should be taken to reset the searchIndex of the relation, ATTRCAT_RELID,
	corresponding to Attribute Catalog before the first call to linearSearch().*/
	// {
	// 	let attrcatRecId store a valid record id an entry of the relation, relName,
	// 	in the Attribute Catalog.
	// 	RecId attrcatRecId;

	// 	read the record entry corresponding to attrcatRecId and create an
	// 	Attribute Cache entry on it using RecBuffer::getRecord() and
	// 	AttrCacheTable::recordToAttrCatEntry().
	// 	update the recId field of this Attribute Cache entry to attrcatRecId.
	// 	add the Attribute Cache entry to the linked list of listHead.
	// NOTE: make sure to allocate memory for the AttrCacheEntry using malloc()
	// }

    AttrCacheEntry *listhead=nullptr;
    AttrCacheEntry *tail=nullptr;
    /* iterate over all the entries in the Attribute Catalog corresponding
       to each attribute of the relation relName by multiple calls of
       BlockAccess::linearSearch().
       Care should be taken to reset the searchIndex of the relation
       ATTRCAT_RELID before the first call to linearSearch(). */
        RelCacheTable::resetSearchIndex(ATTRCAT_RELID);
    while(true){
        RecId attrcatRecId=BlockAccess::linearSearch(ATTRCAT_RELID,(char*)ATTRCAT_ATTR_RELNAME,attrVal,EQ);
        if(attrcatRecId.block==-1 and attrcatRecId.slot==-1){
            break;
        }
        RecBuffer attrCatBlock(attrcatRecId.block);
        Attribute attrCatRecord[ATTRCAT_NO_ATTRS];
        attrCatBlock.getRecord(attrCatRecord,attrcatRecId.slot);
        AttrCacheEntry *node=(AttrCacheEntry*)malloc(sizeof(AttrCacheEntry));
        AttrCacheTable::recordToAttrCatEntry(attrCatRecord,&(node->attrCatEntry));
        node->recId=attrcatRecId;
        node->next=nullptr;
        if(listhead==nullptr){
            listhead=tail=node;
        }
        else{
            tail->next=node;
            tail=node;
        }
    }
    AttrCacheTable::attrCache[relId]=listhead;
    
    /****** Setting up metadata in the Open Relation Table for the relation******/

	// update the relIdth entry of the tableMetaInfo with free as false and
	// relName as the input.
    tableMetaInfo[relId].free=false;
    strcpy(tableMetaInfo[relId].relName,relName);
    return relId;
}
int OpenRelTable::closeRel(int relId){
    if(relId==RELCAT_RELID || relId==ATTRCAT_RELID){
        return E_NOTPERMITTED;
    }
    if(relId<0 || relId>=MAX_OPEN){
        return E_OUTOFBOUND;
    }
    if(tableMetaInfo[relId].free){
        return E_RELNOTOPEN;
    }
    if(RelCacheTable::relCache[relId]){
        free(RelCacheTable::relCache[relId]);
        RelCacheTable::relCache[relId]=nullptr;
    }
    AttrCacheEntry *curr=AttrCacheTable::attrCache[relId];
    while(curr){
        AttrCacheEntry *next=curr->next;
        free(curr);
        curr=next;
    }
    AttrCacheTable::attrCache[relId]=nullptr;
    tableMetaInfo[relId].free=true;
    return SUCCESS;
}












//stage-4 Q1

// OpenRelTable::OpenRelTable(){
//     // INITIALIZE CACHE TABLES
//     for(int i=0;i<MAX_OPEN;i++){
//         RelCacheTable::relCache[i]=nullptr;
//         AttrCacheTable::attrCache[i]=nullptr;
//     }

//     // OPEN RELATIONCAT

//     RecBuffer relCatBlock(RELCAT_BLOCK);
//     Attribute relCatRec[RELCAT_NO_ATTRS];
//     relCatBlock.getRecord(relCatRec,RELCAT_SLOTNUM_FOR_RELCAT);
//     RelCacheEntry relCatEntry;
//     RelCacheTable::recordToRelCatEntry(relCatRec,&relCatEntry.relCatEntry);
//     relCatEntry.recId={RELCAT_BLOCK,RELCAT_SLOTNUM_FOR_RELCAT};
//     RelCacheTable::relCache[RELCAT_RELID]=(RelCacheEntry*)malloc(sizeof(RelCacheEntry));
//     *RelCacheTable::relCache[RELCAT_RELID]=relCatEntry;

//     // OPEN ATTRIBUTECAT

//     Attribute attrCatRelRec[RELCAT_NO_ATTRS];
//     relCatBlock.getRecord(attrCatRelRec,RELCAT_SLOTNUM_FOR_ATTRCAT);
//     RelCacheEntry attrCatRelEntry;
//     RelCacheTable::recordToRelCatEntry(attrCatRelRec,&attrCatRelEntry.relCatEntry);
//     attrCatRelEntry.recId={RELCAT_BLOCK,RELCAT_SLOTNUM_FOR_ATTRCAT};
//     RelCacheTable::relCache[ATTRCAT_RELID]=(RelCacheEntry*)malloc(sizeof(RelCacheEntry));
//     *RelCacheTable::relCache[ATTRCAT_RELID]=attrCatRelEntry;

//     // LOAD ATTRIBUTES OF RELATIONCAT

//     RecBuffer attrCatBlock(ATTRCAT_BLOCK);
//     AttrCacheEntry *head=nullptr,*prev=nullptr;
//     for(int i=0;i<RELCAT_NO_ATTRS;i++){
//         Attribute rec[ATTRCAT_NO_ATTRS];
//         attrCatBlock.getRecord(rec,i);
//         AttrCacheEntry *node=(AttrCacheEntry*)malloc(sizeof(AttrCacheEntry));
//         AttrCacheTable::recordToAttrCatEntry(rec,&node->attrCatEntry);
//         node->recId={ATTRCAT_BLOCK,i};
//         node->next=nullptr;
//         if(!head)head=node;
//         else prev->next=node;
//         prev=node;
//     }
//     AttrCacheTable::attrCache[RELCAT_RELID]=head;

//     // LOAD ATTRIBUTES OF ATTRIBUTECAT

//     head=prev=nullptr;
//     for(int i=RELCAT_NO_ATTRS;i<RELCAT_NO_ATTRS+ATTRCAT_NO_ATTRS;i++){
//         Attribute rec[ATTRCAT_NO_ATTRS];
//         attrCatBlock.getRecord(rec,i);
//         AttrCacheEntry *node=(AttrCacheEntry*)malloc(sizeof(AttrCacheEntry));
//         AttrCacheTable::recordToAttrCatEntry(rec,&node->attrCatEntry);
//         node->recId={ATTRCAT_BLOCK,i};
//         node->next=nullptr;
//         if(!head)head=node;
//         else prev->next=node;
//         prev=node;
//     }
//     AttrCacheTable::attrCache[ATTRCAT_RELID]=head;

//     // OPEN STUDENTS RELATION

//     int block=RELCAT_BLOCK;
//     while(block!=-1){
//         RecBuffer rb(block);
//         HeadInfo h;
//         rb.getHeader(&h);
//         for(int slot=0;slot<h.numSlots;slot++){
//             Attribute rec[RELCAT_NO_ATTRS];
//             rb.getRecord(rec,slot);
//             if(strcmp(rec[RELCAT_REL_NAME_INDEX].sVal,"Students")==0){
//                 RelCacheEntry stuEntry;
//                 RelCacheTable::recordToRelCatEntry(rec,&stuEntry.relCatEntry);
//                 stuEntry.recId={block,slot};
//                 RelCacheTable::relCache[STUDENTS_RELID]=(RelCacheEntry*)malloc(sizeof(RelCacheEntry));
//                 *RelCacheTable::relCache[STUDENTS_RELID]=stuEntry;
//             }
//         }
//         block=h.rblock;
//     }

//     // LOAD STUDENTS ATTRIBUTES

//     block=ATTRCAT_BLOCK;
//     head=prev=nullptr;
//     while(block!=-1){
//         RecBuffer rb(block);
//         HeadInfo h;
//         rb.getHeader(&h);
//         for(int slot=0;slot<h.numSlots;slot++){
//             Attribute rec[ATTRCAT_NO_ATTRS];
//             rb.getRecord(rec,slot);
//             if(strcmp(rec[ATTRCAT_REL_NAME_INDEX].sVal,"Students")==0){
//                 AttrCacheEntry *node=(AttrCacheEntry*)malloc(sizeof(AttrCacheEntry));
//                 AttrCacheTable::recordToAttrCatEntry(rec,&node->attrCatEntry);
//                 node->recId={block,slot};
//                 node->next=nullptr;
//                 if(!head)head=node;
//                 else prev->next=node;
//                 prev=node;
//             }
//         }
//         block=h.rblock;
//     }
//     AttrCacheTable::attrCache[STUDENTS_RELID]=head;
// }

// // DESTRUCTOR

// OpenRelTable::~OpenRelTable(){
//     for(int i=0;i<MAX_OPEN;i++){
//         if(RelCacheTable::relCache[i]!=nullptr){
//             free(RelCacheTable::relCache[i]);
//             RelCacheTable::relCache[i]=nullptr;
//         }
//         AttrCacheEntry *curr=AttrCacheTable::attrCache[i];
//         while(curr!=nullptr){
//             AttrCacheEntry *next=curr->next;
//             free(curr);
//             curr=next;
//         }
//         AttrCacheTable::attrCache[i]=nullptr;
//     }
// }

// // GET RELATION ID

// int OpenRelTable::getRelId(char relName[ATTR_SIZE]){
//     if(strcmp(relName,RELCAT_RELNAME)==0)
//         return RELCAT_RELID;
//     if(strcmp(relName,ATTRCAT_RELNAME)==0)
//         return ATTRCAT_RELID;
//     if(strcmp(relName,"Students")==0)
//         return STUDENTS_RELID;
//     return E_RELNOTOPEN;
// }



//stage-4

// #include "OpenRelTable.h"

// #include <cstdlib>
// #include <cstring>
// #define STUDENTS_RELID 2
// OpenRelTable::OpenRelTable() {

//     for(int i = 0; i < MAX_OPEN; i++){
//         RelCacheTable::relCache[i] = nullptr;
//         AttrCacheTable::attrCache[i] = nullptr;
//     }

//     /* =======================
//        OPEN RELATIONCAT
//        ======================= */
//     RecBuffer relCatBlock(RELCAT_BLOCK);

//     Attribute relCatRecord[RELCAT_NO_ATTRS];
//     relCatBlock.getRecord(relCatRecord, RELCAT_SLOTNUM_FOR_RELCAT);

//     RelCacheEntry relCatEntry;
//     RelCacheTable::recordToRelCatEntry(relCatRecord, &relCatEntry.relCatEntry);
//     relCatEntry.recId = {RELCAT_BLOCK, RELCAT_SLOTNUM_FOR_RELCAT};

//     RelCacheTable::relCache[RELCAT_RELID] =
//         (RelCacheEntry*) malloc(sizeof(RelCacheEntry));
//     *RelCacheTable::relCache[RELCAT_RELID] = relCatEntry;

//     /* =======================
//        OPEN ATTRIBUTECAT
//        ======================= */
//     Attribute attrCatRelRecord[RELCAT_NO_ATTRS];
//     relCatBlock.getRecord(attrCatRelRecord, RELCAT_SLOTNUM_FOR_ATTRCAT);

//     RelCacheEntry attrCatRelEntry;
//     RelCacheTable::recordToRelCatEntry(attrCatRelRecord,
//                                        &attrCatRelEntry.relCatEntry);
//     attrCatRelEntry.recId = {RELCAT_BLOCK, RELCAT_SLOTNUM_FOR_ATTRCAT};

//     RelCacheTable::relCache[ATTRCAT_RELID] =
//         (RelCacheEntry*) malloc(sizeof(RelCacheEntry));
//     *RelCacheTable::relCache[ATTRCAT_RELID] = attrCatRelEntry;

//     /* =======================
//        LOAD ATTRIBUTES OF
//        RELATIONCAT & ATTRIBUTECAT
//        ======================= */
//     RecBuffer attrCatBlock(ATTRCAT_BLOCK);

//     AttrCacheEntry *head = nullptr, *prev = nullptr;

//     for(int i = 0; i < RELCAT_NO_ATTRS; i++){
//         Attribute rec[ATTRCAT_NO_ATTRS];
//         attrCatBlock.getRecord(rec, i);

//         AttrCacheEntry *node =
//             (AttrCacheEntry*) malloc(sizeof(AttrCacheEntry));
//         AttrCacheTable::recordToAttrCatEntry(rec, &node->attrCatEntry);
//         node->recId = {ATTRCAT_BLOCK, i};
//         node->next = nullptr;

//         if(!head) head = node;
//         else prev->next = node;
//         prev = node;
//     }
//     AttrCacheTable::attrCache[RELCAT_RELID] = head;

//     head = prev = nullptr;
//     for(int i = RELCAT_NO_ATTRS;
//         i < RELCAT_NO_ATTRS + ATTRCAT_NO_ATTRS; i++){

//         Attribute rec[ATTRCAT_NO_ATTRS];
//         attrCatBlock.getRecord(rec, i);

//         AttrCacheEntry *node =
//             (AttrCacheEntry*) malloc(sizeof(AttrCacheEntry));
//         AttrCacheTable::recordToAttrCatEntry(rec, &node->attrCatEntry);
//         node->recId = {ATTRCAT_BLOCK, i};
//         node->next = nullptr;

//         if(!head) head = node;
//         else prev->next = node;
//         prev = node;
//     }
//     AttrCacheTable::attrCache[ATTRCAT_RELID] = head;

//     /* =======================
//        OPEN STUDENTS RELATION
//        ======================= */

//     int block = RELCAT_BLOCK;
//     while(block != -1) {
//         RecBuffer rb(block);
//         HeadInfo headInfo;
//         rb.getHeader(&headInfo);

//         for(int slot = 0; slot < headInfo.numSlots; slot++) {
//             Attribute rec[RELCAT_NO_ATTRS];
//             rb.getRecord(rec, slot);

//             if(strcmp(rec[RELCAT_REL_NAME_INDEX].sVal, "Students") == 0) {

//                 RelCacheEntry stuEntry;
//                 RelCacheTable::recordToRelCatEntry(rec,
//                                                    &stuEntry.relCatEntry);
//                 stuEntry.recId = {block, slot};

//                 RelCacheTable::relCache[STUDENTS_RELID] =
//                     (RelCacheEntry*) malloc(sizeof(RelCacheEntry));
//                 *RelCacheTable::relCache[STUDENTS_RELID] = stuEntry;
//             }
//         }
//         block = headInfo.rblock;
//     }

//     /* =======================
//        LOAD STUDENTS ATTRIBUTES
//        ======================= */
//     block = ATTRCAT_BLOCK;
//     head = prev = nullptr;

//     while(block != -1) {
//         RecBuffer rb(block);
//         HeadInfo h;
//         rb.getHeader(&h);

//         for(int slot = 0; slot < h.numSlots; slot++) {
//             Attribute rec[ATTRCAT_NO_ATTRS];
//             rb.getRecord(rec, slot);

//             if(strcmp(rec[ATTRCAT_REL_NAME_INDEX].sVal, "Students") == 0) {

//                 AttrCacheEntry *node =
//                     (AttrCacheEntry*) malloc(sizeof(AttrCacheEntry));
//                 AttrCacheTable::recordToAttrCatEntry(rec,
//                                                      &node->attrCatEntry);
//                 node->recId = {block, slot};
//                 node->next = nullptr;

//                 if(!head) head = node;
//                 else prev->next = node;
//                 prev = node;
//             }
//         }
//         block = h.rblock;
//     }
//     AttrCacheTable::attrCache[STUDENTS_RELID] = head;
// }
// OpenRelTable::~OpenRelTable(){
//     for(int i=0;i<MAX_OPEN;i++){
//         if(RelCacheTable::relCache[i]!=nullptr){
//             free(RelCacheTable::relCache[i]);
//             RelCacheTable::relCache[i]=nullptr;
//         }
//         AttrCacheEntry *curr=AttrCacheTable::attrCache[i];
//         while(curr!=nullptr){
//             AttrCacheEntry *next=curr->next;
//             free(curr);
//             curr=next;
//         }
//         AttrCacheTable::attrCache[i]=nullptr;
//     }
// }
// int OpenRelTable::getRelId(char relName[ATTR_SIZE]) {

//     if(strcmp(relName, RELCAT_RELNAME) == 0)
//         return RELCAT_RELID;

//     if(strcmp(relName, ATTRCAT_RELNAME) == 0)
//         return ATTRCAT_RELID;

//     if(strcmp(relName, "Students") == 0)
//         return STUDENTS_RELID;

//     return E_RELNOTOPEN;
// }


// OpenRelTableMetaInfo OpenRelTable::tableMetaInfo[MAX_OPEN];

// OpenRelTable::OpenRelTable(){
//     for(int i=0;i<MAX_OPEN;i++){
//         RelCacheTable::relCache[i]=nullptr;
//         AttrCacheTable::attrCache[i]=nullptr;
//         //tableMetaInfo[i].free = true;
//     }

//     RecBuffer relCatBlock(RELCAT_BLOCK);

//     Attribute relCatRecord[RELCAT_NO_ATTRS];
//     relCatBlock.getRecord(relCatRecord,RELCAT_SLOTNUM_FOR_RELCAT);

//     struct RelCacheEntry relCacheEntry;
//     RelCacheTable::recordToRelCatEntry(relCatRecord,&relCacheEntry.relCatEntry);
//     relCacheEntry.recId.block=RELCAT_BLOCK;
//     relCacheEntry.recId.slot=RELCAT_SLOTNUM_FOR_RELCAT;

//     RelCacheTable::relCache[RELCAT_RELID]=(struct RelCacheEntry *)malloc(sizeof(RelCacheEntry));
//     *(RelCacheTable::relCache[RELCAT_RELID])=relCacheEntry;

//     Attribute attrCatRecord[ATTRCAT_NO_ATTRS];
//     relCatBlock.getRecord(attrCatRecord,RELCAT_SLOTNUM_FOR_ATTRCAT);

//     RelCacheEntry attrCatRelEntry;
//     RelCacheTable::recordToRelCatEntry(attrCatRecord,&attrCatRelEntry.relCatEntry);

//     attrCatRelEntry.recId.block=RELCAT_BLOCK;
//     attrCatRelEntry.recId.slot=RELCAT_SLOTNUM_FOR_ATTRCAT;

//     RelCacheTable::relCache[ATTRCAT_RELID]=(struct RelCacheEntry *)malloc(sizeof(RelCacheEntry));
//     *(RelCacheTable::relCache[ATTRCAT_RELID])=attrCatRelEntry;

//     // tableMetaInfo[RELCAT_RELID].free = false;
//     // strcpy(tableMetaInfo[RELCAT_RELID].relName, RELCAT_RELNAME);
//     // tableMetaInfo[ATTRCAT_RELID].free = false;
//     // strcpy(tableMetaInfo[ATTRCAT_RELID].relName, ATTRCAT_RELNAME);

//     RecBuffer attrCatBlock(ATTRCAT_BLOCK);
//     AttrCacheEntry *prev=nullptr;
//     AttrCacheEntry *head=nullptr;

//     for(int i=0;i<RELCAT_NO_ATTRS;i++){
//         Attribute attrCatRecord[ATTRCAT_NO_ATTRS];
//         attrCatBlock.getRecord(attrCatRecord,i);
        
//         AttrCacheEntry *curr=(struct AttrCacheEntry *)malloc(sizeof(AttrCacheEntry));
//         AttrCacheTable::recordToAttrCatEntry(attrCatRecord,&curr->attrCatEntry);
//         curr->recId.block=ATTRCAT_BLOCK;
//         curr->recId.slot=i;
//         curr->next=nullptr;
//         if(head==nullptr){
//             head=curr;
//         }
//         else{
//             prev->next=curr;
//         }
//         prev=curr;
    
//     }
//     AttrCacheTable::attrCache[RELCAT_RELID]=head;
//     prev=nullptr;
//     head=nullptr;
//     for(int i=RELCAT_NO_ATTRS;i<RELCAT_NO_ATTRS+ATTRCAT_NO_ATTRS;i++){
//         Attribute attrRecord[ATTRCAT_NO_ATTRS];
//         attrCatBlock.getRecord(attrRecord,i);
//         AttrCacheEntry *curr=(AttrCacheEntry *)malloc(sizeof(AttrCacheEntry));
//         AttrCacheTable::recordToAttrCatEntry(attrRecord,&curr->attrCatEntry);
//         curr->recId.block=ATTRCAT_BLOCK;
//         curr->recId.slot=i;
//         curr->next=nullptr;
//         if(head==nullptr){
//             head=curr;
//         }
//         else{
//             prev->next=curr;
//         }
//         prev=curr;
    
//     }
//     AttrCacheTable::attrCache[ATTRCAT_RELID]=head;
// }

// OpenRelTable::~OpenRelTable(){
//     for(int i=0;i<MAX_OPEN;i++){
//         if(RelCacheTable::relCache[i]!=nullptr){
//             free(RelCacheTable::relCache[i]);
//             RelCacheTable::relCache[i]=nullptr;
//         }
//         AttrCacheEntry *curr=AttrCacheTable::attrCache[i];
//         while(curr!=nullptr){
//             AttrCacheEntry *next=curr->next;
//             free(curr);
//             curr=next;
//         }
//         AttrCacheTable::attrCache[i]=nullptr;
//     }
// }

// int OpenRelTable::getRelId(char relName[ATTR_SIZE]){
//     if(strcmp(relName,RELCAT_RELNAME)==0){
//         return RELCAT_RELID;
//     }
//     if(strcmp(relName,ATTRCAT_RELNAME)==0){
//         return ATTRCAT_RELID;
//     }
//     return E_RELNOTOPEN;
// }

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