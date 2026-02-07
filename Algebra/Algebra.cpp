#include "Algebra.h"
#include <iostream>
#include <cstring>
#include <math.h>

bool isNumber(char *str){
    int len;
    float ignore;
    int ret=sscanf(str,"%f %n",&ignore,&len);
    return ret==1&&len==strlen(str);
}

int Algebra::select(char srcRel[ATTR_SIZE],char targetRel[ATTR_SIZE],char attr[ATTR_SIZE],int op,char strVal[ATTR_SIZE]){
    int srcRelId=OpenRelTable::getRelId(srcRel);
    if(srcRelId==E_RELNOTOPEN){
        return E_RELNOTOPEN;
    }
    AttrCatEntry attrCatEntry;
    if(AttrCacheTable::getAttrCatEntry(srcRelId,attr,&attrCatEntry)!=SUCCESS){
        return E_ATTRNOTEXIST;
    }
    int type=attrCatEntry.attrType;
    Attribute attrVal;
    if(type==NUMBER){
        int len = strlen(strVal);
        if(strVal[len - 1] == ';'){
        strVal[len - 1] = '\0';
        }
        if(isNumber(strVal)){
            attrVal.nVal=atof(strVal);
        }else{
            return E_ATTRTYPEMISMATCH;
        }
    }//else if(type==STRING){
    //     strcpy(attrVal.sVal,strVal);
    // }
    else if(type == STRING){
    int len = strlen(strVal);
    if(len > 0 && strVal[len - 1] == ';'){
        strVal[len - 1] = '\0';
    }
    strcpy(attrVal.sVal, strVal);
}


    RelCacheTable::resetSearchIndex(srcRelId);
    
    RelCatEntry relCatEntry;
    RelCacheTable::getRelCatEntry(srcRelId,&relCatEntry);
    printf("|");
    for(int i=0;i<relCatEntry.numAttrs;i++){
        AttrCatEntry attrCatEntry;
        AttrCacheTable::getAttrCatEntry(srcRelId,i,&attrCatEntry);
        printf("%s |",attrCatEntry.attrName);
    }
    printf("\n");
    while(true){
        RecId searchRes=BlockAccess::linearSearch(srcRelId,attr,attrVal,op);
        if(searchRes.block!=-1&&searchRes.slot!=-1){
            RecBuffer recBuffer(searchRes.block);
            HeadInfo head;
            recBuffer.getHeader(&head);
            
            Attribute record[head.numAttrs];
            recBuffer.getRecord(record,searchRes.slot);
            printf("|");
            for(int i=0;i<head.numAttrs;i++){
                AttrCatEntry temp;
                AttrCacheTable::getAttrCatEntry(srcRelId,i,&temp);
                if(temp.attrType==NUMBER){
                    printf(" %.0f |",record[i].nVal);
                }else{
                    printf(" %s |",record[i].sVal);
                }
            }
            printf("\n");
        
        }else{
            break;
        }
    }
    return SUCCESS;
}

int Algebra::insert(char relName[ATTR_SIZE], int nAttrs, char record[][ATTR_SIZE]){
    // if relName is equal to "RELATIONCAT" or "ATTRIBUTECAT"
    // return E_NOTPERMITTED;
    if(strcmp(relName,"RELATIONCAT")==0 || strcmp(relName,"ATTRIBUTECAT")==0){
        return E_NOTPERMITTED;
    }
    // get the relation's rel-id using OpenRelTable::getRelId() method
    int relId = OpenRelTable::getRelId(relName);

    // if relation is not open in open relation table, return E_RELNOTOPEN
     // (check if the value returned from getRelId function call = E_RELNOTOPEN)
    if (relId == E_RELNOTOPEN)
    {
        return E_RELNOTOPEN;
    }
   
    // get the relation catalog entry from relation cache
    // (use RelCacheTable::getRelCatEntry() of Cache Layer)
    RelCatEntry relCatEntry;
    RelCacheTable::getRelCatEntry(relId, &relCatEntry);
    
    
    /* if relCatEntry.numAttrs != numberOfAttributes in relation,
       return E_NATTRMISMATCH */
    if (relCatEntry.numAttrs != nAttrs)
    {
        return E_NATTRMISMATCH;
    }
    // let recordValues[numberOfAttributes] be an array of type union Attribute
    union Attribute recordValues[nAttrs];
    /*
        Converting 2D char array of record values to Attribute array recordValues
     */
    // iterate through 0 to nAttrs-1: (let i be the iterator)
    for (int i=0;i<nAttrs;i++){
        // get the attr-cat entry for the i'th attribute from the attr-cache
        // (use AttrCacheTable::getAttrCatEntry())
         // trim newline / carriage return / semicolon
        record[i][strcspn(record[i], "\r\n;")] = '\0';
        
        AttrCatEntry attrCatEntry;
        AttrCacheTable::getAttrCatEntry(relId,i,&attrCatEntry);
        int type=attrCatEntry.attrType;

        // let type = attrCatEntry.attrType;

        if (type == NUMBER)
        {
            // if the char array record[i] can be converted to a number
            // (check this using isNumber() function)
            if(isNumber(record[i])){
                recordValues[i].nVal=atof(record[i]);
            }
            else{
                return E_ATTRTYPEMISMATCH;
            }
        }
        else if (type == STRING)
        {
            strcpy(recordValues[i].sVal,record[i]);
        }
    }

    // insert the record by calling BlockAccess::insert() function
    // let retVal denote the return value of insert call
    int retVal=BlockAccess::insert(relId,recordValues);
    return retVal;
}