/**************************************************************
* Class:  CSC-415-0# Fall 2021
* Names:
* Student IDs:
* GitHub Name:
* Group Name:
* Project: Basic File System
*
* File: mkdir.c
*
* Description: Makedirectory and type check methods
*
**************************************************************/

#include "mfs.h"
#include "fsLow.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

//don't change this file without warning ahead of time on discord

//fs_isFile
//fs_isDir
//fs_mkdir
int fs_mkDir(char * pathname, mode_t mode){
    ppInfo* dirInfo=malloc(sizeof(ppInfo));
    int infoStatus=ParsePath(pathname,dirInfo);
    if(dirInfo->index!=-1){
        exit(EXIT_FAILURE);
    }

    return -1;
}
int ParsePath(char* path,ppInfo* ppi){
    char* saveptr;
    //error checks 
    if (path == NULL)
		return(-1);
	if (ppi == NULL)
		return(-1);

	DirectoryEntry* startdir;
    if(path[0]=='/'){
        //checking for root 
        startdir=rootDirectory;
    }else{
        //if not root then relative
        startdir=cwd;
    }
    DirectoryEntry* parent;
    char* token1 = strtok_r(path,"/",&saveptr);
    if (token1 == NULL){
		{
			if(strcmp(path,"/") == 0) 
			{
				ppi->parent = parent;
				ppi->index = -1;
				ppi->lastElement = NULL;
				return (0);
			}
			return (-1);
		}
    }
    while(token1!=NULL){
        int index=FindEntryInDir(parent,token1);
        char* token2=strtok_r(NULL,"/",saveptr);
        if(token2==NULL){
            ppi->parent=parent;
            ppi->index=index;
            ppi->lastElement=strdup(token1);
            return 0;
        }
        if(index==-1){
            return -2;
        }
        if(GetType(&(parent[index]))!=TYPE_DIRECTORY){
            return -2;
        }
        DirectoryEntry* temp=LoadDir(&(parent[index]));
        if(temp==NULL){
            return -3;
        }
        if(parent!=startdir){
            free(parent);
        }
        parent=temp;
        token1=token2;
        //end of loop
    }

}
int fs_isFile(char * filename){
    ppInfo* dirInfo=malloc(sizeof(ppInfo));
    int result=ParsePath(filename,dirInfo);
    if(dirInfo->index==-1){
        exit(EXIT_SUCCESS);
    }
    return (GetType(&dirInfo->parent[dirInfo->index])==TYPE_FILE);

}//return 1 if file, 0 otherwise
int fs_isDir(char * pathname){
    ppInfo* dirInfo=malloc(sizeof(ppInfo));
    int result=ParsePath(pathname,dirInfo);
    if(dirInfo->index==-1){
        exit(EXIT_SUCCESS);
    }
    return (GetType(&dirInfo->parent[dirInfo->index])==TYPE_DIRECTORY);
    
}//return 1 if dir, 0 otherwise
enum FileType GetType(DirectoryEntry* child){
    return child->type;
}
DirectoryEntry* LoadDir(DirectoryEntry* child){
    int bytesNeeded=child->Size;
	int blocksNeeded=(bytesNeeded+(vcb.block_size-1))/vcb.block_size;
    DirectoryEntry* buffer=malloc( blocksNeeded*vcb.block_size);
    if(blocksNeeded!=LBAread(buffer,blocksNeeded,child->location)){
        exit(EXIT_FAILURE);
    }
    DirectoryEntry* result=malloc(bytesNeeded);
    memmove(result,buffer,bytesNeeded);
    free(buffer);
    //result freed by user 
    return result;
}
int FindEntryInDir(DirectoryEntry* parent, char* name){
    if (parent == NULL) return -1;
	if (name == NULL) return -1;
	int MaxEntries = (parent->Size) / sizeof(DirectoryEntry);
    for(int i=0; i<MaxEntries;i++){
        int x=strcmp(parent[i].name,name);
        if(x==0){
            return i;
        }
    }
    return -1;


}

fdDir * fs_opendir(const char *pathname) {
    // Use ParsePath to handle the path parsing and directory loading
    ppInfo dirInfo;
    int parseResult = ParsePath((char *)pathname, &dirInfo);
    if (parseResult != 0) {
        printf("Error parsing path\n");
        return NULL;
    }

    // Check if the directory exists
    if (fs_isDir((char *)pathname) == 0) {
        printf("Directory does not exist\n");
        return NULL;
    }

    // Allocate and initialize the fdDir structure
    fdDir *dirp = (fdDir *)malloc(sizeof(fdDir));
    if (dirp == NULL) {
        printf("Memory allocation for fdDir failed\n");
        return NULL;
    }

    // Initialize the fdDir structure with the directory info
    dirp->dirEntryPosition = 0;
    DirectoryEntry* loadedDir = LoadDir(dirInfo.parent);
    if (loadedDir == NULL) {
        free(dirp);
        printf("Loading the directory failed\n");
        return NULL;
    }

    return dirp;
}

struct fs_diriteminfo *fs_readdir(fdDir *dirp) 
{
    if (dirp == NULL) {
        printf("Invalid directory pointer\n");
        return NULL;
    }

    // Check if we are at the end of the directory
    if (dirp->dirEntryPosition >= dirp->d_reclen) {
        // Reset the position for the next call to opendir
        dirp->dirEntryPosition = 0;
        return NULL;
    }

    struct fs_diriteminfo *dirEntry = &(dirp->di[dirp->dirEntryPosition]);

    // Increment the position for the next call to readdir
    dirp->dirEntryPosition++;

    // Return the current directory entry
    return dirEntry;
}


int fs_closedir(fdDir *dirp)
{
    if (dirp == NULL) {
        return -1;
    }

    // Free any allocated memory for the directory entries if needed
    if (dirp->di != NULL) {
        free(dirp->di); 
        dirp->di = NULL;
    }

    // Free the fdDir structure itself
    free(dirp);

    // Return success
    return 0;
}

