#include "Schema.h"
#include "../define/constants.h"
#include <cmath>
#include <cstring>
int Schema::openRel(char relName[ATTR_SIZE]){
    int ret=OpenRelTable::openRel(relName);
    if(ret>=0){
        return SUCCESS;
    }
    return ret;
}

int Schema::closeRel(char relName[ATTR_SIZE]){
    if(strcmp(relName,ATTRCAT_RELNAME)==0||strcmp(relName,RELCAT_RELNAME)==0){
        return E_NOTPERMITTED;
    }
    int relId=OpenRelTable::getRelId(relName);
    if(relId==E_RELNOTOPEN){
        return E_RELNOTOPEN;
    }
    return OpenRelTable::closeRel(relId);
}

int Schema::renameRel(char oldRelName[ATTR_SIZE],char newRelName[ATTR_SIZE]){
    if(strcmp(oldRelName,ATTRCAT_RELNAME)==0||strcmp(oldRelName,RELCAT_RELNAME)==0){
        return E_NOTPERMITTED;
    }
    if(strcmp(newRelName,ATTRCAT_RELNAME)==0 || strcmp(newRelName,RELCAT_RELNAME)==0){
        return E_NOTPERMITTED;
    }
    int oldRelId=OpenRelTable::getRelId(oldRelName);
    if(oldRelId!=E_RELNOTOPEN){
        return E_RELOPEN;
    }
    return BlockAccess::renameRelation(oldRelName,newRelName);
}

int Schema::renameAttr(char *relName,char *oldAttrName,char *newAttrName){
    if(strcmp(relName,ATTRCAT_RELNAME)==0||strcmp(relName,RELCAT_RELNAME)==0){
        return E_NOTPERMITTED;
    }
    int relId=OpenRelTable::getRelId(relName);
    if(relId!=E_RELNOTOPEN){
        return E_RELOPEN;
    }
    
    return BlockAccess::renameAttribute(relName,oldAttrName,newAttrName);
}


