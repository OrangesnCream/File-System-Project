/**************************************************************
* Class:  CSC-415-0# Fall 2021
* Names: Naw San
* Student IDs: 922923089
* GitHub Name: Naw-San
* Group Name: Plaid
* Project: Basic File System
*
* File: fsInit.c
*
* Description: Main driver for file system assignment.
*
* This file is where you will start and initialize your system
*
**************************************************************/


#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <stdio.h>
#include <string.h>

#include "fsLow.h"
#include "mfs.h"


// SUPERBLOCK_Position = the VCB_Position
#define SUPERBLOCK_POSITION 0
#define BITMAP_POSITION 1
#define ROOT_DIR_POSITION 2


/* This is not the final DirectoryEntry, if you guys have some ideas,
 * add them here. I saw Luis added these components in his codes.
 *
 * time_t creation_time;  // Timestamp of file creation
 * time_t modified;	//last modified
 * time_t accessed;	//last accessed
 * int location;	//location of file
 * 
 * */






int initFileSystem (uint64_t numberOfBlocks, uint64_t blockSize)
	{
	printf ("Initializing File System with %ld blocks with a block size of %ld\n", numberOfBlocks, blockSize);
	/* TODO: Add any code you need to initialize your file system. */

	// Initialize the Volume
    VCB vcb;
    vcb.fs_size = numberOfBlocks * blockSize;
    vcb.block_size = blockSize;
    vcb.bitmap_block = BITMAP_POSITION;
    vcb.root_dir_block = ROOT_DIR_POSITION;

    //printf("Writing Volume to disk\n"); 
    // Write the block to disk
    if (LBAwrite(&vcb, 1, SUPERBLOCK_POSITION) != 1) {
        printf("Error writing superblock\n");
        return -1;
    }

    //printf("Setting up and writing Bitmap\n");
    // Initialize and write the bitmap
    char bitmap[numberOfBlocks];
    memset(bitmap, 0, numberOfBlocks);  // Initially, all blocks are free
    bitmap[SUPERBLOCK_POSITION] = 1;  // The VCB is occupied
    bitmap[BITMAP_POSITION] = 1;      // Bitmap block is occupied
    bitmap[ROOT_DIR_POSITION] = 1;    // Root directory block is occupied
    if (LBAwrite(bitmap, 1, BITMAP_POSITION) != 1) {
        printf("Error writing bitmap\n");
        return -1;
    }

     printf("Initializing Root Directory\n");
    // Initialize the root directory
    int rootLocation=initRootDir(2,NULL, blockSize,&vcb);
    printf("\n%d\n",rootLocation);
    //printf("File System Initialization Complete\n");
    return 0;  // Successful initialization
}


// Initialization of the VCB including the free space parameters
int initializeVCB(VCB* vcb, uint64_t file_system_size, uint64_t size_of_block) {
    if (!vcb) return -1;  // handle null pointer error, return an error code

    vcb->fs_size = file_system_size;
    vcb->block_size = size_of_block;

    // Assuming some initial setup values for illustration.
    vcb->bitmap_block = 2;  // for instance
    vcb->root_dir_block = 1;  // for instance

    // Free space management initialization.
    uint64_t total_blocks = file_system_size / size_of_block;

    vcb->total_free_blocks = total_blocks;
    vcb->first_free_block = 0;  
    vcb->last_free_block = total_blocks - 1;

    return 0;  // success indication
}





int initRootDir(int defaultEntries,DirectoryEntry *parent,uint64_t blockSize,VCB* vcb){
	int bytesNeeded=defaultEntries*sizeof(DirectoryEntry);
	int blocksNeeded=(bytesNeeded+(blockSize-1))/blockSize;
	bytesNeeded=blocksNeeded*blockSize;
	int actualDirEntries=bytesNeeded/sizeof(DirectoryEntry);
	DirectoryEntry* dir=malloc(bytesNeeded);
	//free space function
	int startBlock=allocateSpace(vcb, blocksNeeded); 
	for(int i=0;i<actualDirEntries;i++){
		dir[i].name[0]='\0';
	}
	strcpy(dir[0].name,".");
	dir[0].Size=actualDirEntries*sizeof(DirectoryEntry);
	dir[0].location=startBlock;
	dir[0].type=TYPE_DIRECTORY;
	time_t t =time(NULL);
	dir[0].creation_time=t;
	dir[0].accessed=t;
	dir[0].modified=t;
	DirectoryEntry *p=&dir[0];
	if (parent!=NULL){
		p=parent;
	}else{
		p=&dir[0];
	}
	strcpy(dir[1].name,"..");
	dir[1].Size=p->Size;
	dir[1].location=p->location;//check for problems
	dir[1].type=p->type;
	dir[1].creation_time=p->creation_time;
	dir[1].modified=p->modified;
	dir[1].accessed=p->accessed;

	LBAwrite(dir,blocksNeeded,startBlock);
	free(dir);


	return startBlock;
}


// Allocating free space 
int allocateSpace(VCB* vcb, uint64_t blocks_required) {
    if (!vcb || blocks_required == 0 || vcb->total_free_blocks < blocks_required) 
	    return -1; // error handling

    uint64_t allocated_block_start = vcb->first_free_block;

    // Update VCB free space info
    vcb->first_free_block += blocks_required;
    vcb->total_free_blocks -= blocks_required;

    // Boundary check
    if (vcb->first_free_block > vcb->last_free_block) {
        vcb->first_free_block = vcb->last_free_block + 1;
    }

    return allocated_block_start; // returns the block number of the start of allocated space
}

// Releasing space 
int deallocateSpace(VCB* vcb, uint64_t start_block, uint64_t blocks_to_free) {
    if (!vcb || start_block > vcb->last_free_block || blocks_to_free == 0) return -1; // error handling
    
    vcb->total_free_blocks += blocks_to_free;
    return 0; // indicates successful deallocation
}
	
	
void exitFileSystem ()
	{
	printf ("System exiting\n");
	}







