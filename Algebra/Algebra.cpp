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

