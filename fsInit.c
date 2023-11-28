/**************************************************************
* Class:  CSC-415-0# Fall 2021
* Names: Alexander Scott Griffin, Noah Hai, Naw San, Luis Alvarado Rivas
* Student IDs:916295762, 922492620, 922923089, 920763269
* GitHub Name: csc415-filesystem-Naw-San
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


int initFileSystem (uint64_t numberOfBlocks, uint64_t blockSize)
	{
	printf ("Initializing File System with %ld blocks with a block size of %ld\n", numberOfBlocks, blockSize);
	/* TODO: Add any code you need to initialize your file system. */

	// Initialize the Volume
  
    vcb=malloc(sizeof(VCB));
    if(initializeVCB(vcb, numberOfBlocks * blockSize, blockSize)!=0){
        printf("Error Initializing Volume Control\n");
        return -1;
    }

    // Write the block to disk
    if (LBAwrite(&vcb, 1, SUPERBLOCK_POSITION) != 1) {
        printf("Error writing superblock\n");
        return -1;
    }

    //printf("Setting up and writing Bitmap\n");
    // Initialize and write the bitmap
    int bytesNeeded=(numberOfBlocks / 8)+((numberOfBlocks % 8)!=0);
    bitmap=malloc(bytesNeeded);
    int blocksNeeded=(bytesNeeded+(vcb->block_size-1))/vcb->block_size;
    if (LBAwrite(bitmap,blocksNeeded,BITMAP_POSITION) != blocksNeeded) {
        printf("Error writing bitmap, size: %d\n", blocksNeeded);
        return -1;
    }
    //set_bit(int i)
    for(int i=0;i<blocksNeeded+1;i++){
        set_bit(i);
    }
     printf("Initializing Root Directory\n");
    // Initialize the root directory
    rootLocation=initRootDir(9,&rootDirectory, blockSize,vcb);
    vcb->bitmap_block = BITMAP_POSITION;
    vcb->root_dir_block = rootLocation;
    printf("\n%d\n",rootLocation);
    cwd=rootDirectory;
    //printf("File System Initialization Complete\n");
    return 0;  // Successful initialization
}


// Initialization of the VCB including the free space parameters
int initializeVCB(VCB* vcb, uint64_t file_system_size, uint64_t size_of_block) {
    if (!vcb) return -1;  // handle null pointer error, return an error code
    
    vcb->fs_size = file_system_size;
    vcb->block_size = size_of_block;

    
    // Assuming some initial setup values for illustration.
    //vcb->bitmap_block = 2;  // for instance
   // vcb->root_dir_block = 1;  // for instance

    // Free space management initialization.
    vcb->total_blocks = file_system_size / size_of_block;

    vcb->total_free_blocks = vcb->total_blocks;
   // vcb->first_free_block = 0;  
    //vcb->last_free_block = total_blocks - 1;

    return 0;  // success indication
}





int initRootDir(int defaultEntries,DirectoryEntry **parent,uint64_t blockSize,VCB* vcb){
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
	if (*parent!=NULL){
		p=*parent;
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
    *parent=dir;
    if (parent!=NULL){
		printf("\nyay");
	}else{
		printf("\nFUUUUUUUUUUUUUUUUUUUUUUUCK");
	}
	LBAwrite(dir,blocksNeeded,startBlock);

    
	free(dir);

   
	return startBlock;
}


// Allocating free space 
int allocateSpace(VCB* vcb, uint64_t blocks_required) {
    if (!vcb || blocks_required == 0 || vcb->total_free_blocks < blocks_required) 
	    return -1; // error handling

    uint64_t allocated_block_start = find_contiguous_space(blocks_required);
    if (allocated_block_start == -1) {
        printf("Allocation failed\n");
        return -1;
    }
     for (int i = 0; i < blocks_required; i++) {
        // Set the bit at index i to 1 (occupied)
        set_bit( allocated_block_start + i);
    }

    return allocated_block_start; // returns the block number of the start of allocated space
}

// Releasing space 
int deallocateSpace(VCB* vcb, uint64_t start_block, uint64_t blocks_to_free) {
    if (!vcb || start_block > vcb->total_blocks || blocks_to_free == 0||blocks_to_free<1
    ||start_block+blocks_to_free>vcb->total_blocks){ 
        return -1; // error handling
    }
    for (int i = 0; i < blocks_to_free; i++) {
        // Clear the bit at index i to 0 (free)
        clear_bit(start_block+ i);
    }
    return 0; // indicates successful deallocation
}
//BITMAP HELPERS
void clear_bit(int i) {
    // Check if the index is valid
    if (i < 0 || i >= vcb->total_blocks) {
        printf("Invalid index\n");
        return;
    }
    // Clear the bit at index i to 0
    bitmap[i / 8] &= ~(1 << (i % 8));
    // Increment the number of free blocks
    vcb->total_free_blocks++;
}

void set_bit(int i) {
    // Check if the index is valid
    if (i < 0 || i >= vcb->total_blocks) {
        printf("Invalid index\n");
        return;
    }
    // Set the bit at index i to 1
    bitmap[i / 8] |= (1 << (i % 8));
    // Decrement the number of free blocks
    vcb->total_free_blocks--;
}
int check_bit(int i) {
    // Check if the index is valid
    if (i < 0 || i >= vcb->total_blocks) {
        printf("Invalid index\n");
        return -1;
    }
    // Check if the bit at index i is 1 or 0 using AND
    if (bitmap[i / 8] & (1 << (i % 8))) {
        // The bit is 1, the block is occupied
        return 1;
    } else {
        // The bit is 0, the block is free
        return 0;
    }
}
int find_free_block() {
    // Loop through the bitmap array
    for (int i = 0; i < vcb->total_blocks; i++) {
        // Check if the bit at index i is 0 (free)
        if (check_bit(i) == 0) {
            // Return the index of the free block
            return i;
        }
    }
    // No free block found
    return -1;
}
int find_contiguous_space( int n) {
    // Check if the requested space is valid
    if (n < 1 || n > vcb->total_blocks) {
        printf("Invalid space\n");
        return -1;
    }
    // Check if there are enough free blocks
    if (n > vcb->total_free_blocks) {
        printf("Not enough free space\n");
        return -1;
    }
    // Loop through the bitmap array
    for (int i = 0; i < vcb->total_blocks - n + 1; i++) {
        // Assume the space is available
        int available = 1;
        // Loop through the next n bits
        for (int j = 0; j < n; j++) {
            // Check if the bit at index i + j is 1 (occupied)
            if (check_bit(i + j) == 1) {
                // The space is not available
                available = 0;
                // Break the inner loop
                break;
            }
        }
        // Check if the space is available
        if (available == 1) {
            // Return the index of the first free block in the space
            return i;
        }
    }
    // No contiguous space found
    return -1;
}
	
void exitFileSystem ()
	{
    free(vcb);
    free(bitmap);
	printf ("System exiting\n");
	}







