/**************************************************************
* Class:  CSC-415
* Name: Professor Bierman
* Student ID: N/A
* Project: Basic File System
*
* File: fsLow.h
*
* Description: This file provides the ability to read and write 
*   Logical Blocks and is the main interface for the file system
*   project.  
*   Note that the layer uses one more block than that presented
*   to the file organization module.  This block is used to 
*   hold the partition information and is not accessible from
*   any other layer.  But, when you use the hexdump utility
*   you will see that the first block is not part of the volume.
*
*   The file created by this layer represents the physical hard 
*	drive.  It presents to the logical layer (your layer) as just
*	a logical block array (a series of blocks - nominally 512 bytes,
*	that the logical layer can utilize). 
*
*	It is imperative that the logical layer (your layer) first
*	call startPartitionSystem before using any function and when
*	finished calls closePartitionSystem() to ensure that the 
*	file that represents the physical drive is properally closed.
*
**************************************************************/
//
// Start Partition System
//
// This is the first function to call before your filesystem starts
// If the filename already exists, then the input values stored in 
// volSize and blockSize are ignored.  If the file does not exist, it will 
// be created to the specified volume size in units of the block size
// (must be power of 2) plus one for the partition header.
//
// On return 
// 		return value 0 = success;
//		return value -1 = file exists but can not open for write
//		return value -2 = insufficient space for the volume		
//		volSize will be filled with the volume size
//		blockSize will be filled with the block size
#ifndef uint64_t
typedef u_int64_t uint64_t;
#endif
#ifndef uint32_t
typedef u_int32_t uint32_t;
#endif
typedef unsigned long long ull_t;



int startPartitionSystem (char * filename, uint64_t * volSize, uint64_t * blockSize);

int closePartitionSystem ();

int initFileSystem (uint64_t numberOfBlocks, uint64_t blockSize);
void exitFileSystem ();

uint64_t LBAwrite (void * buffer, uint64_t lbaCount, uint64_t lbaPosition);

uint64_t LBAread (void * buffer, uint64_t lbaCount, uint64_t lbaPosition);

void runFSLowTest();  //Do not use this, for testing only

#define MINBLOCKSIZE 512
#define PART_SIGNATURE	0x526F626572742042
#define PART_SIGNATURE2	0x4220747265626F52
#define PART_CAPTION "CSC-415 - Operating Systems File System Partition Header\n\n"

#define	PART_ACTIVE 		1
#define	PART_INACTIVE 		0

#define	PART_NOERROR 		0
#define PART_ERR_INVALID	-4

enum FileType { 
TYPE_FILE, // regular file 
TYPE_DIRECTORY // Represents a directory 
};

typedef struct DirectoryEntry{
char name[255];	         //name of file
 uint64_t inode;                   // Unique inode for the file 
 enum FileType type;          // File or directory
unsigned int Size;              // the size of the file, not fixed
time_t creation_time;        // Timestamp of file creation
time_t modified;	//last modified
time_t accessed;	//last accessed 
int location;		//location of file


}DirectoryEntry;

#define MAX_DIR_ENTRIES (blockSize / sizeof(DirectoryEntry))

typedef struct VCB{
	uint64_t fs_size;  // Size of the file system
	uint64_t block_size;  // Size of each block
	uint64_t bitmap_block;  // Block number of the bitmap
	uint64_t root_dir_block; // Block number of the root directory
	uint64_t total_free_blocks;
    uint64_t total_blocks;
	//uint64_t first_free_block;
	//uint64_t last_free_block;
}VCB;
int allocateSpace(VCB*,uint64_t);
int initRootDir(int ,DirectoryEntry*,uint64_t,VCB* );
int initializeVCB(VCB*, uint64_t, uint64_t);
int deallocateSpace(VCB*, uint64_t , uint64_t);

DirectoryEntry* rootDirectory=NULL;
DirectoryEntry* cwd=NULL;//placeholder for parsepath test 
VCB* vcb;
char* bitmap;
//bitmap helpers
int find_contiguous_space(int n);
int find_free_block();
int check_bit(int i);
void set_bit(int i);
void clear_bit(int i);




