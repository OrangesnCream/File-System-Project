/**************************************************************
* Class:  CSC-415-03 Fall 2023
* Names: Alexander Scott Griffin, Noah Hai, Naw San, Luis Alvarado Rivas
* Student IDs:916295762, 922492620, 922923089, 920763269
* GitHub Name: csc415-filesystem-Naw-San
* Group Name: Plaid
* Project: Basic File System
*
* File: b_io.c
*
* Description: Basic File System - Key File I/O Operations
*
**************************************************************/
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>			// for malloc
#include <string.h>			// for memcpy
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include "b_io.h"
#include "mfs.h"
#include "fsLow.h"

#define MAXFCBS 20
#define B_CHUNK_SIZE 512

typedef struct b_fcb
	{
	/** TODO add al the information you need in the file control block **/
	char * buffer;		//holds the open file buffer
	int blockInFile;
	int byteInBuffer;
	int buflen;//size of file
	int mode;
	DirectoryEntry* fi;
	DirectoryEntry* parent;
	char name[256];
	} b_fcb;
	
b_fcb fcbArray[MAXFCBS];

int startup = 0;	//Indicates that this has not been initialized

//Method to initialize our file system
void b_init ()
	{
	//init fcbArray to all free
	for (int i = 0; i < MAXFCBS; i++)
		{
		fcbArray[i].buffer = NULL; //indicates a free fcbArray
		fcbArray[i].fi = NULL;
		fcbArray[i].blockInFile=0;
		fcbArray[i].byteInBuffer=0;
		fcbArray[i].buflen=0;
		fcbArray[i].mode=0;
		fcbArray[i].name[0]='\0';
		}
		
	startup = 1;
	}

//Method to get a free FCB element
b_io_fd b_getFCB ()
	{
	for (int i = 0; i < MAXFCBS; i++)
		{
		if (fcbArray[i].buffer == NULL)
			{
			return i;		//Not thread safe (But do not worry about it for this assignment)
			}
		}
	return (-1);  //all in use
	}
	



// Interface to open a buffered file
// Modification of interface for this assignment, flags match the Linux flags for open
// O_RDONLY, O_WRONLY, or O_RDWR
DirectoryEntry*  GetFileInfo(char* filename){
	ppInfo* dirInfo=malloc(sizeof(ppInfo));
    int infoStatus=ParsePath((char*)filename,dirInfo);
	if(infoStatus==-2){
        printf("\nINVALID PATH\n");
        exit(EXIT_SUCCESS);
    }
    if(infoStatus==-1){
        printf("\nNULL PATH\n");
        exit(EXIT_SUCCESS);
	}
    if(dirInfo->index==-1){
       printf("\n Does not exist\n");
	   return NULL; 
    }

	return &dirInfo->parent[dirInfo->index];

}
DirectoryEntry*  GetParentInfo(char* filename){
	ppInfo* dirInfo=malloc(sizeof(ppInfo));
    int infoStatus=ParsePath((char*)filename,dirInfo);
	if(infoStatus==-2){
        printf("\nINVALID PATH\n");
    	exit(EXIT_SUCCESS);
    }
    if(infoStatus==-1){
        printf("\nNULL PATH\n");
        exit(EXIT_SUCCESS);
	}
    if(dirInfo->index==-1){
       printf("\n Does not exist\n");
	   return NULL; 
    }

	return dirInfo->parent;

}
b_io_fd b_open (char * filename, int flags)
	{
	
	if (startup == 0) b_init();  //Initialize our system

	//*** TODO ***//  Write open function to return your file descriptor
	//				  You may want to allocate the buffer here as well
	//				  But make sure every file has its own buffer
	int fd=b_getFCB();
	if(fd==-1){
		return -1;
	}
	DirectoryEntry* openfile=GetFileInfo(filename);

	fcbArray[fd].fi=openfile;
	fcbArray[fd].buffer=malloc(B_CHUNK_SIZE+1);
	fcbArray[fd].parent=GetParentInfo(filename);
	strcpy(fcbArray[fd].name,filename);
	if(flags==O_RDONLY){
		printf("Reading ...\n");
		fcbArray[fd].mode=O_RDONLY;
	}else if(flags&O_WRONLY==O_WRONLY){
		printf("Writing...\n");
		fcbArray[fd].mode=O_WRONLY;
		if(flags&O_TRUNC==O_TRUNC&&fcbArray[fd].fi!=NULL){
			printf("Truncating...\n");
			int bytesNeeded=fcbArray[fd].fi->Size;
			int blocksNeeded=(bytesNeeded+(vcb->block_size-1))/vcb->block_size;
			bytesNeeded=blocksNeeded*vcb->block_size;
			char* temp=malloc(bytesNeeded);
			LBAread(temp,blocksNeeded,fcbArray[fd].fi->location);
			temp[0]='\0';
			LBAwrite(temp,blocksNeeded,fcbArray[fd].fi->location);
			free(temp);
		}
		if(flags&O_CREAT==O_CREAT&&fcbArray[fd].fi==NULL){
			printf("Creating...\n");
			ppInfo* dirInfo=malloc(sizeof(ppInfo));
    		if (dirInfo == NULL) {
    		// handle allocation error
   				 exit(EXIT_FAILURE);
   			}
   			 int infoStatus=ParsePath((char*)filename,dirInfo);
			if(infoStatus==-2){
				printf("\nINVALID PATH\n");
				return -1;
			}
			if(infoStatus==-1){
				printf("\nNULL PATH\n");
				return -1;
			}
			if(dirInfo->index!=-1){
				exit(EXIT_FAILURE);
			}

			int bytesNeeded=512;
			int blocksNeeded=(bytesNeeded+(vcb->block_size-1))/vcb->block_size;
			bytesNeeded=blocksNeeded*vcb->block_size;
			char * temp =malloc(bytesNeeded);
			int startBlock=allocateSpace(vcb, blocksNeeded); 
			
			temp[0]='\0';
			int index = findUnusedEntry(dirInfo->parent);
			printf(" in index %d\n",index);
			if (index < 0 || index >= dirInfo->parent->Size/sizeof(DirectoryEntry)) {
				// handle invalid index error
				exit(EXIT_FAILURE);
			}
			int parentWrite=(dirInfo->parent[0].Size+(vcb->block_size-1))/vcb->block_size;
			strcpy(dirInfo->parent[index].name,dirInfo->lastElement);
			dirInfo->parent[index].Size=blocksNeeded;
			dirInfo->parent[index].location=startBlock;
			dirInfo->parent[index].type=TYPE_FILE;
			time_t t =time(NULL);
			dirInfo->parent[index].creation_time=t;
			dirInfo->parent[index].accessed=t;
			dirInfo->parent[index].modified=t;
			LBAwrite(dirInfo->parent,parentWrite,dirInfo->parent[0].location);
			LBAwrite(temp,blocksNeeded,startBlock);
			fcbArray[fd].fi = malloc(sizeof(DirectoryEntry));
			fcbArray[fd].parent = malloc(sizeof(DirectoryEntry));
			memcpy(fcbArray[fd].fi,dirInfo->parent+index,sizeof(DirectoryEntry));
			memcpy(fcbArray[fd].parent,dirInfo->parent,sizeof(DirectoryEntry));
			free(temp);
			free(dirInfo);
		}
	}
	// This is where you are going to want to call GetFileInfo and b_getFCB
	return fd;
	}


// Interface to seek function	


//work on this later 
int b_seek (b_io_fd fd, off_t offset, int whence) {

	if (startup == 0) b_init();  //Initialize our system

	// check that fd is between 0 and (MAXFCBS-1)
	if ((fd < 0) || (fd >= MAXFCBS) || fcbArray[fd].buffer == NULL)
		{
		return -1; 		//invalid file descriptor
		}
		
	// Calculate new file position
	int newpos;
	switch (whence) {
	case SEEK_SET:
		newpos = offset;
		break;
	case SEEK_CUR:
		newpos = fcbArray[fd].byteInBuffer + offset;
		break;
	case SEEK_END:
		//buflen == file size ?
		//add checks for the file length 
		if((getFilePointer(fd)+offset)>fcbArray[fd].fi->Size){
			// get more space 
			int bytesNeeded=fcbArray[fd].fi->Size+offset;
			int blocksNeeded=(bytesNeeded+(vcb->block_size-1))/vcb->block_size;
			bytesNeeded=blocksNeeded*vcb->block_size;
			char* temp=malloc((fcbArray[fd].fi->Size/B_CHUNK_SIZE)+((fcbArray[fd].fi->Size%B_CHUNK_SIZE)!=0));
			LBAread(temp,(fcbArray[fd].fi->Size/B_CHUNK_SIZE)+((fcbArray[fd].fi->Size%B_CHUNK_SIZE)!=0),fcbArray[fd].fi->location);
			deallocateSpace(vcb,fcbArray[fd].fi->location,(fcbArray[fd].fi->Size/B_CHUNK_SIZE)+((fcbArray[fd].fi->Size%B_CHUNK_SIZE)!=0));
			
			int startBlock=allocateSpace(vcb, blocksNeeded); 
			fcbArray[fd].fi->Size=bytesNeeded;
			fcbArray[fd].fi->location=startBlock;
			fcbArray[fd].fi->modified=time(NULL);
			LBAwrite(fcbArray[fd].parent,fcbArray[fd].parent->Size,fcbArray[fd].parent->location);
			LBAwrite(temp,blocksNeeded,startBlock);
			free(temp);

		}
		newpos = fcbArray[fd].buflen + offset;
		break;
	default:
		return -1;  // Invalid 'whence' parameter
	}

	// Check for out-of-bounds position
	if (newpos < 0 || newpos > fcbArray[fd].buflen) {
		return -1;  // Seeking out of bounds
	}

	fcbArray[fd].byteInBuffer = newpos;  // Update the file position
	return newpos;
		
}// b_seek()

//find eof function 
int findEndOfFile(DirectoryEntry* file,char *path){
	if(fs_isFile(path)!=1){
		printf("\nnot file\n");
		return -1;
	}
	file->accessed=time(NULL);
	char* buffer=malloc((file->Size/B_CHUNK_SIZE)*B_CHUNK_SIZE);

	int bytesRead;
	LBAread(buffer,(file->Size/B_CHUNK_SIZE)+((file->Size%B_CHUNK_SIZE)!=0),file->location);
	for(int i=0; i<file->Size; i++){
		if(buffer[i]=='\0'){
			bytesRead=i;
		}
	}
	free(buffer);
	return bytesRead;
}

// Interface to write function	
int b_write (b_io_fd fd, char * buffer, int count) {
	int bytesWritten=0;
	if (startup == 0) b_init();  //Initialize our system

	// check that fd is between 0 and (MAXFCBS-1)
	if ((fd < 0) || (fd >= MAXFCBS))
	{
		return (-1); 					//invalid file descriptor
	}
	if(!(fcbArray[fd].mode&O_WRONLY==O_WRONLY)){
		return -1;
	}
	if((getFilePointer(fd)+count)>fcbArray[fd].fi->Size){
		// get more space 
		int bytesNeeded=fcbArray[fd].fi->Size+count;
		int blocksNeeded=(bytesNeeded+(vcb->block_size-1))/vcb->block_size;
		bytesNeeded=blocksNeeded*vcb->block_size;
		char* temp=malloc((fcbArray[fd].fi->Size/B_CHUNK_SIZE)*B_CHUNK_SIZE);
		LBAread(temp,(fcbArray[fd].fi->Size/B_CHUNK_SIZE)+((fcbArray[fd].fi->Size%B_CHUNK_SIZE)!=0),fcbArray[fd].fi->location);
		deallocateSpace(vcb,fcbArray[fd].fi->location,(fcbArray[fd].fi->Size/B_CHUNK_SIZE)+((fcbArray[fd].fi->Size%B_CHUNK_SIZE)!=0));
		//printf("write more space\n");
		int startBlock=allocateSpace(vcb, blocksNeeded); 
		fcbArray[fd].fi->Size=bytesNeeded;
		fcbArray[fd].fi->location=startBlock;
		fcbArray[fd].fi->modified=time(NULL);
		LBAwrite(fcbArray[fd].parent,fcbArray[fd].parent->Size,fcbArray[fd].parent->location);
		LBAwrite(temp,blocksNeeded,startBlock);
		free(temp);

	}
	LBAread(fcbArray[fd].buffer,1,fcbArray[fd].blockInFile);

	

	if(freeSpace(fd)>0){
		//printf("fill old buffer \n");
		if (count<freeSpace(fd)){
			//printf("fill old buffer1 \n");
			memcpy(fcbArray[fd].buffer,buffer,count);
			//printf("fill old buffer1 \n");

			bytesWritten+=count;
		}else{
			//printf("fill old buffer2 \n");
			memcpy(fcbArray[fd].buffer,buffer,freeSpace(fd));
			//printf("fill old buffer2 \n");
			bytesWritten+=freeSpace(fd);
		}
		fcbArray[fd].byteInBuffer=0;
		fcbArray[fd].blockInFile+=LBAwrite(fcbArray[fd].buffer,1,fcbArray[fd].blockInFile);
		count-=bytesWritten;
	}
	if(count>B_CHUNK_SIZE&&fcbArray[fd].byteInBuffer==0){
		//printf("fill big chunk\n");
		fcbArray[fd].blockInFile+=LBAwrite(buffer+bytesWritten,count/B_CHUNK_SIZE,fcbArray[fd].blockInFile);
		bytesWritten+=count/B_CHUNK_SIZE;
		count-=bytesWritten;
	}
	if(count>0){
		//printf("copy remanining \n");
		memcpy(fcbArray[fd].buffer,buffer,count);
		bytesWritten+=count;
		LBAwrite(fcbArray[fd].buffer,1,fcbArray[fd].blockInFile);
	}
	fcbArray[fd].buffer[fcbArray[fd].byteInBuffer+1]='\0';
	

		
	return bytesWritten;


}// b_write()



// Interface to read a buffer

// Filling the callers request is broken into three parts
// Part 1 is what can be filled from the current buffer, which may or may not be enough
// Part 2 is after using what was left in our buffer there is still 1 or more block
//        size chunks needed to fill the callers request.  This represents the number of
//        bytes in multiples of the blocksize.
// Part 3 is a value less than blocksize which is what remains to copy to the callers buffer
//        after fulfilling part 1 and part 2.  This would always be filled from a refill 
//        of our buffer.
//  +-------------+------------------------------------------------+--------+
//  |             |                                                |        |
//  | filled from |  filled direct in multiples of the block size  | filled |
//  | existing    |                                                | from   |
//  | buffer      |                                                |refilled|
//  |             |                                                | buffer |
//  |             |                                                |        |
//  | Part1       |  Part 2                                        | Part3  |
//  +-------------+------------------------------------------------+--------+
int b_read (b_io_fd fd, char * buffer, int count)
	{
	//*** TODO ***//  
	// Write buffered read function to return the data and # bytes read
	// You must use LBAread and you must buffer the data in B_CHUNK_SIZE byte chunks.
	int fileSize=findEndOfFile(fcbArray[fd].fi,fcbArray[fd].name);
	if (startup == 0) b_init();  //Initialize our system

	// check that fd is between 0 and (MAXFCBS-1)
	if ((fd < 0) || (fd >= MAXFCBS))
		{
		return (-1); 					//invalid file descriptor
		}
	// Your Read code here - the only function you call to get data is LBAread.
	// Track which byte in the buffer you are at, and which block in the file	
	if(!(fcbArray[fd].mode==O_RDONLY)){
		return -1;
	}
	if(fcbArray[fd].blockInFile==0){
		fcbArray[fd].blockInFile+=LBAread(fcbArray[fd].buffer,1,fcbArray[fd].fi->location);
	}
	int bytesRead=0;
	while (1){
		if( fcbArray[fd].blockInFile-1<(fileSize/B_CHUNK_SIZE)){ 
			if((freeSpace(fd))<=count){
				memcpy(buffer+bytesRead,fcbArray[fd].buffer+fcbArray[fd].byteInBuffer,(size_t)(freeSpace(fd)));
				bytesRead+=freeSpace(fd);
				count-=(freeSpace(fd));
				fcbArray[fd].byteInBuffer=0;
				fcbArray[fd].blockInFile+=LBAread(fcbArray[fd].buffer,1,getLocation(fd));
				continue;
			}
			if(count>=B_CHUNK_SIZE&&fcbArray[fd].byteInBuffer==0){
				fcbArray[fd].blockInFile+=LBAread(buffer+bytesRead,1,getLocation(fd));
				count-=B_CHUNK_SIZE;
				LBAread(fcbArray[fd].buffer,1,getLocation(fd));
				bytesRead+=B_CHUNK_SIZE;
				continue;
			}
			if((freeSpace(fd))>count){
				memcpy(buffer+bytesRead,fcbArray[fd].buffer+fcbArray[fd].byteInBuffer,count);
				bytesRead+=count;
				fcbArray[fd].byteInBuffer+=count;
				return bytesRead;
			}
			if(count<0){
				printf("\n ERROR COUNT NEGATIVE\n");
				return -1;
			}
		}else{
			//byteinbuff should be zero
			int spaceInFile=fileSize-(fileSize/B_CHUNK_SIZE)*B_CHUNK_SIZE;
			spaceInFile-=fcbArray[fd].byteInBuffer;
			if(spaceInFile<0){
				printf("\n ERROR COUNT NEGATIVE\n");
				return -1;
			}
			if(spaceInFile>count){
				memcpy(buffer+bytesRead,fcbArray[fd].buffer+fcbArray[fd].byteInBuffer,count);
				bytesRead+=count;
				fcbArray[fd].byteInBuffer+=count;
				return bytesRead;
			}else{
				count=spaceInFile;
				memcpy(buffer+bytesRead,fcbArray[fd].buffer+fcbArray[fd].byteInBuffer,count);
				bytesRead+=count;
				fcbArray[fd].byteInBuffer+=count;
				return bytesRead;
			}

			return 0;
			//return bytesRead;
		}

	}
	return -1;
}
//for keeping code readable
int freeSpace(int fd){
	return B_CHUNK_SIZE-fcbArray[fd].byteInBuffer;
}
int getLocation(int fd){
	return fcbArray[fd].fi->location+fcbArray[fd].blockInFile;
}
int getFilePointer(int fd){
	return getLocation(fd)-freeSpace(fd);
}


// b_close frees and allocated memory and places the file control block back 
// into the unused pool of file control blocks.
int b_close (b_io_fd fd)
	{
	//*** TODO ***//  Release any resources
	//free(fcbArray[fd].fi);
	//free(fcbArray[fd].parent);
	fcbArray[fd].fi=NULL;
	fcbArray[fd].parent=NULL;
	
	fcbArray[fd].blockInFile=0;
	fcbArray[fd].byteInBuffer=0;
	free(fcbArray[fd].buffer);
	}
