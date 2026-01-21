#include <iostream>
#include <cstring>
#include "Buffer/StaticBuffer.h"
#include "Cache/OpenRelTable.h"
#include "Disk_Class/Disk.h"
#include "FrontendInterface/FrontendInterface.h"
#include "define/constants.h"
//stage-4
int main(int argc,char *argv[]){
    Disk disk_run;
    StaticBuffer buffer;
    OpenRelTable cache;

    return FrontendInterface::handleFrontend(argc,argv);
}
// #include "FrontendInterface/FrontendInterface.h"

// int main(int argc, char *argv[]) {
//   /* Initialize the Run Copy of Disk */
//   Disk disk_run;
//   // StaticBuffer buffer;
//   // OpenRelTable cache;

//   return FrontendInterface::handleFrontend(argc, argv);
// }
// int main(int argc, char *argv[]) {
//   Disk disk_run;

//   unsigned char buffer[BLOCK_SIZE];
//   Disk::readBlock(buffer, 7000);
//   char message[] = "hello";
//   memcpy(buffer + 20, message, 6);
//   Disk::writeBlock(buffer, 7000);

//   unsigned char buffer2[BLOCK_SIZE];
//   char message2[6];
//   Disk::readBlock(buffer2, 7000);
//   memcpy(message2, buffer2 + 20, 6);
//   std::cout << message2;

//   return 0;
// }

//Stage-3 1st part

// int main(int argc, char *argv[]) {
//   Disk disk_run;
//   StaticBuffer buffer;

//   // create objects for the relation catalog and attribute catalog
//   RecBuffer relCatBuffer(RELCAT_BLOCK);
//   RecBuffer attrCatBuffer(ATTRCAT_BLOCK);

//   HeadInfo relCatHeader;
//   HeadInfo attrCatHeader;

//   // load the headers of both the blocks into relCatHeader and attrCatHeader.
//   // (we will implement these functions later)
//   relCatBuffer.getHeader(&relCatHeader);
//   attrCatBuffer.getHeader(&attrCatHeader);

//   for (int i=0; i < relCatHeader.numEntries; i++) {

//     Attribute relCatRecord[RELCAT_NO_ATTRS]; // will store the record from the relation catalog

//     relCatBuffer.getRecord(relCatRecord, i);
//     if (strlen(relCatRecord[RELCAT_REL_NAME_INDEX].sVal) == 0)
//         continue;

//     printf("Relation: %s\n", relCatRecord[RELCAT_REL_NAME_INDEX].sVal);

//     int attrBlock = ATTRCAT_BLOCK;

// while (attrBlock != -1) {

//     RecBuffer attrCatBuffer(attrBlock);
//     HeadInfo attrHeader;
//     attrCatBuffer.getHeader(&attrHeader);

//     for (int j = 0; j < attrHeader.numEntries; j++) {

//         Attribute attrCatRecord[ATTRCAT_NO_ATTRS];
//         attrCatBuffer.getRecord(attrCatRecord, j);

//         if (strcmp(attrCatRecord[ATTRCAT_REL_NAME_INDEX].sVal,
//                    relCatRecord[RELCAT_REL_NAME_INDEX].sVal) == 0) {

//             const char *attrType =
//                 attrCatRecord[ATTRCAT_ATTR_TYPE_INDEX].nVal == NUMBER
//                     ? "NUM" : "STR";

//             printf("  %s: %s\n",
//                    attrCatRecord[ATTRCAT_ATTR_NAME_INDEX].sVal,
//                    attrType);
//         }
//     }

//     // move to next attribute catalog block
//     attrBlock = attrHeader.rblock;
// }
//     }

//   return 0;
// }

//Stage-2 Q1

// #include <cstdio>
// #include <cstring>

// #include "Disk_Class/Disk.h"
// #include "Buffer/BlockBuffer.h"
// #include "define/constants.h"

// int main(int argc, char *argv[]) {
//     // Initialize disk
//     Disk disk_run;

//     // Buffer for Relation Catalog (always starts at RELCAT_BLOCK)
//     RecBuffer relCatBuffer(RELCAT_BLOCK);
//     HeadInfo relCatHeader;

//     // Read relation catalog header
//     relCatBuffer.getHeader(&relCatHeader);

//     // Traverse all relations in Relation Catalog
//     for (int i = 0; i < relCatHeader.numSlots; i++) {

//         Attribute relCatRecord[RELCAT_NO_ATTRS];
//         relCatBuffer.getRecord(relCatRecord, i);

//         // Skip empty slots (safety)
//         if (strlen(relCatRecord[RELCAT_REL_NAME_INDEX].sVal) == 0)
//             continue;

//         // Print relation name
//         printf("Relation: %s\n",
//                relCatRecord[RELCAT_REL_NAME_INDEX].sVal);

//        traverse
//         int attrBlock = ATTRCAT_BLOCK;

//         while (attrBlock != -1) {

//             RecBuffer attrCatBuffer(attrBlock);
//             HeadInfo attrHead;
//             attrCatBuffer.getHeader(&attrHead);

//             // Traverse slots in current attribute catalog block
//             for (int j = 0; j < attrHead.numSlots; j++) {

//                 Attribute attrCatRecord[ATTRCAT_NO_ATTRS];
//                 attrCatBuffer.getRecord(attrCatRecord, j);

//                 // Skip empty slots
//                 if (strlen(attrCatRecord[ATTRCAT_REL_NAME_INDEX].sVal) == 0)
//                     continue;

//                 // Check if attribute belongs to current relation
//                 if (strcmp(attrCatRecord[ATTRCAT_REL_NAME_INDEX].sVal,
//                            relCatRecord[RELCAT_REL_NAME_INDEX].sVal) == 0) {

//                     const char *attrType =
//                         (attrCatRecord[ATTRCAT_ATTR_TYPE_INDEX].nVal == NUMBER)
//                             ? "NUM"
//                             : "STR";

//                     printf("  %s: %s\n",
//                            attrCatRecord[ATTRCAT_ATTR_NAME_INDEX].sVal,
//                            attrType);
//                 }
//             }

//             // Move to next attribute catalog block
//             attrBlock = attrHead.rblock;
//         }

//         printf("\n");
//     }

//     return 0;
// }


//stage-2 Q2

// int main(int argc, char *argv[]) {

//     Disk disk_run;

//    rename students to batch

//     int attrBlock = ATTRCAT_BLOCK;

//     while (attrBlock != -1) {

//         RecBuffer attrCatBuffer(attrBlock);
//         HeadInfo attrHead;
//         attrCatBuffer.getHeader(&attrHead);

//         for (int j = 0; j < attrHead.numSlots; j++) {

//             Attribute attrRec[ATTRCAT_NO_ATTRS];
//             attrCatBuffer.getRecord(attrRec, j);

//             // Skip empty slots
//             if (strlen(attrRec[ATTRCAT_REL_NAME_INDEX].sVal) == 0)
//                 continue;

//             // Find Students.Class
//             if (strcmp(attrRec[ATTRCAT_REL_NAME_INDEX].sVal, "Students") == 0 &&
//                 strcmp(attrRec[ATTRCAT_ATTR_NAME_INDEX].sVal, "Class") == 0) {

//                 printf("Renaming attribute Class -> Batch\n");

//                 // Update attribute name
//                 strcpy(attrRec[ATTRCAT_ATTR_NAME_INDEX].sVal, "Batch");

//                 /*
//                   NOTE:
//                   The following line will be enabled once setRecord()
//                   is implemented in the Buffer Layer.
//                 */
//                 attrCatBuffer.setRecord(attrRec, j);
//             }
//         }

//         attrBlock = attrHead.rblock;
//     }

// print schemas 

//     RecBuffer relCatBuffer(RELCAT_BLOCK);
//     HeadInfo relCatHead;
//     relCatBuffer.getHeader(&relCatHead);

//     for (int i = 0; i < relCatHead.numSlots; i++) {

//         Attribute relRec[RELCAT_NO_ATTRS];
//         relCatBuffer.getRecord(relRec, i);

//         if (strlen(relRec[RELCAT_REL_NAME_INDEX].sVal) == 0)
//             continue;

//         printf("\nRelation: %s\n",
//                relRec[RELCAT_REL_NAME_INDEX].sVal);

//         int block = ATTRCAT_BLOCK;

//         while (block != -1) {

//             RecBuffer attrCatBuffer(block);
//             HeadInfo attrHead;
//             attrCatBuffer.getHeader(&attrHead);

//             for (int j = 0; j < attrHead.numSlots; j++) {

//                 Attribute attrRec[ATTRCAT_NO_ATTRS];
//                 attrCatBuffer.getRecord(attrRec, j);

//                 if (strlen(attrRec[ATTRCAT_REL_NAME_INDEX].sVal) == 0)
//                     continue;

//                 if (strcmp(attrRec[ATTRCAT_REL_NAME_INDEX].sVal,
//                            relRec[RELCAT_REL_NAME_INDEX].sVal) == 0) {

//                     const char *type =
//                         (attrRec[ATTRCAT_ATTR_TYPE_INDEX].nVal == NUMBER)
//                             ? "NUM" : "STR";

//                     printf("  %s: %s\n",
//                            attrRec[ATTRCAT_ATTR_NAME_INDEX].sVal,
//                            type);
//                 }
//             }

//             block = attrHead.rblock;
//         }
//     }

//     return 0;
// }

//stage-3

// int main(int argc, char *argv[]) {
//   Disk disk_run;
//   StaticBuffer buffer;
//   OpenRelTable cache;

//   for(int i=0;i<2;i++){
//       RelCatEntry relCatBuf;
//       RelCacheTable::getRelCatEntry(i,&relCatBuf);
//       printf("Relation: %s\n",relCatBuf.relName);
//       for(int j=0;j<relCatBuf.numAttrs;j++){
//             AttrCatEntry attrCatBuf;
//             AttrCacheTable::getAttrCatEntry(i,j,&attrCatBuf);
//             const char *attrType = attrCatBuf.attrType == NUMBER ? "NUM" : "STR";
//             printf("  %s: %s\n",attrCatBuf.attrName,attrType);
//       }
//   }

//   return 0;
// }

//Exercise-1-stage-3

// int main(int argc,char *argv[]){
//     Disk disk_run;
//     StaticBuffer buffer;
//     OpenRelTable cache;

//     char relName[ATTR_SIZE] = "Students";
//     OpenRelTable::openRel(relName);

//     for(int i=0;i<3;i++){
//         RelCatEntry relCatBuf;
//         int ret = RelCacheTable::getRelCatEntry(i,&relCatBuf);
//         if (ret != SUCCESS) continue;

//         printf("Relation: %s\n",relCatBuf.relName);
//         for(int j=0;j<relCatBuf.numAttrs;j++){
//             AttrCatEntry attrCatBuf;
//             AttrCacheTable::getAttrCatEntry(i,j,&attrCatBuf);
//             const char *attrType = attrCatBuf.attrType == NUMBER ? "NUM" : "STR";
//             printf("  %s: %s\n",attrCatBuf.attrName,attrType);
        
//         }
//     }
//     return 0;
// }

