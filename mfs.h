/**************************************************************
* Class:  CSC-415-03 Fall 2023
* Names: Alexander Scott Griffin, Noah Hai, Naw San, Luis Alvarado Rivas
* Student IDs:916295762, 922492620, 922923089, 920763269
* GitHub Name: csc415-filesystem-Naw-San
* Group Name: Plaid
* Project: Basic File System
*
* File: mfs.h
*
* Description: 
*	This is the file system interface.
*	This is the interface needed by the driver to interact with
*	your filesystem.
*
**************************************************************/
#ifndef _MFS_H
#define _MFS_H
#include <sys/types.h>
#include <unistd.h>
#include <time.h>
#include <stdbool.h>
#include <sys/stat.h>
#include "b_io.h"
#include <linux/limits.h>

#include <dirent.h>
#define FT_REGFILE	DT_REG
#define FT_DIRECTORY DT_DIR
#define FT_LINK	DT_LNK

#ifndef uint64_t
typedef u_int64_t uint64_t;
#endif
#ifndef uint32_t
typedef u_int32_t uint32_t;
#endif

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
// This structure is returned by fs_readdir to provide the caller with information
// about each file as it iterates through a directory
typedef struct fs_diriteminfo
	{
    unsigned short d_reclen;    /* length of this record */
    enum FileType fileType;    
    char d_name[256]; 			/* filename max filename is 255 characters */
	}fs_diriteminfo;

// This is a private structure used only by fs_opendir, fs_readdir, and fs_closedir
// Think of this like a file descriptor but for a directory - one can only read
// from a directory.  This structure helps you (the file system) keep track of
// which directory entry you are currently processing so that everytime the caller
// calls the function readdir, you give the next entry in the directory
typedef struct
	{
	/*****TO DO:  Fill in this structure with what your open/read directory needs  *****/
	unsigned short  d_reclen;		/* length of this record */
	unsigned short	dirEntryPosition;	/* which directory entry position, like file pos */
	DirectoryEntry *	directory;			/* Pointer to the loaded directory you want to iterate */
	fs_diriteminfo * di;		/* Pointer to the structure you return from read */
	} fdDir;

// Key directory functions
int fs_mkdir(const char *pathname, mode_t mode);
int fs_rmdir(const char *pathname);

// Directory iteration functions
fdDir * fs_opendir(const char *pathname);
 fs_diriteminfo *fs_readdir(fdDir *dirp);
int fs_closedir(fdDir *dirp);

// Misc directory functions
char * fs_getcwd(char *pathname, size_t size);
int fs_setcwd(char *pathname);   //linux chdir
int fs_isFile(char * filename);	//return 1 if file, 0 otherwise
int fs_isDir(char * pathname);		//return 1 if directory, 0 otherwise
int fs_delete(char* filename);	//removes a file
//#define PATH_MAX 256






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
int initRootDir(int ,DirectoryEntry**,uint64_t,VCB* );
int initializeVCB(VCB*, uint64_t, uint64_t);
int deallocateSpace(VCB*, uint64_t , uint64_t);
extern char currentWorkingDir[PATH_MAX];
DirectoryEntry* rootDirectory;
DirectoryEntry* cwd;//placeholder for parsepath test 
VCB* vcb;
char* bitmap;
//bitmap helpers
int find_contiguous_space(int n);
int find_free_block();
int check_bit(int i);
void set_bit(int i);
void clear_bit(int i);






//This is the structure used by parse path
typedef struct{
	DirectoryEntry* parent;
	char* lastElement;
	int index;
}ppInfo;
//mkdir helpers
int ParsePath(char* pathname,ppInfo* ppi);
int FindEntryInDir(DirectoryEntry* parent, char* name);
enum FileType GetType(DirectoryEntry* child);
DirectoryEntry* LoadDir(DirectoryEntry* child);
int findUnusedEntry(DirectoryEntry* parent);

int rootLocation;


// This is the strucutre that is filled in from a call to fs_stat
struct fs_stat
	{
	off_t     st_size;    		/* total size, in bytes */
	blksize_t st_blksize; 		/* blocksize for file system I/O */
	blkcnt_t  st_blocks;  		/* number of 512B blocks allocated */
	time_t    st_accesstime;   	/* time of last access */
	time_t    st_modtime;   	/* time of last modification */
	time_t    st_createtime;   	/* time of last status change */
	
	/* add additional attributes here for your file system */
	};

int fs_stat(const char *path, struct fs_stat *buf);

//file helper functions 
int findEndOfFile(DirectoryEntry* file,char *path);
DirectoryEntry*  GetFileInfo(char* filename);
DirectoryEntry*  GetParentInfo(char* filename);


#endif

