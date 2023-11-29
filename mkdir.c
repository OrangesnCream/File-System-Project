/**************************************************************
* Class:  CSC-415-03 Fall 2023
* Names: Alexander Scott Griffin, Noah Hai, Naw San, Luis Alvarado Rivas
* Student IDs:916295762, 922492620, 922923089, 920763269
* GitHub Name: csc415-filesystem-Naw-San
* Group Name: Plaid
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
int fs_delete(char* filename){
    ppInfo* dirInfo=malloc(sizeof(ppInfo));
    int infoStatus=ParsePath((char*)filename,dirInfo);
    if(dirInfo->index==-1){
        exit(EXIT_FAILURE);
    }
    int blocksNeeded=((dirInfo->parent[dirInfo->index].Size)+(vcb->block_size-1))/vcb->block_size;
    deallocateSpace(vcb,dirInfo->parent[dirInfo->index].location,blocksNeeded);
    dirInfo->parent[dirInfo->index].name[0]='\0';
    dirInfo->parent[dirInfo->index].location=-1;
    int blocksNeededForParent=((dirInfo->parent[0].Size)+(vcb->block_size-1))/vcb->block_size;
    LBAwrite(dirInfo->parent,blocksNeededForParent,dirInfo->parent[0].location);
    free(dirInfo);
    return 0;
}



int fs_rmdir(const char *pathname){
    ppInfo* dirInfo=malloc(sizeof(ppInfo));
    int infoStatus=ParsePath((char*)pathname,dirInfo);
    if(dirInfo->index==-1){
        exit(EXIT_FAILURE);
    }
    DirectoryEntry* dir =LoadDir(&(dirInfo->parent[dirInfo->index]));
    if(dir==NULL){
            return -3;
    }
    for(int i=2; i<dir[0].Size/sizeof(DirectoryEntry);i++){
        if(strcmp(dir[i].name,"")!=0){
            printf("\nDir not empty: %d\n",i);
            return -1;
        }
    }
    if(dir[1].location==dir[0].location){
        printf("\ncheck if root location 1 = %d ,",dir[0].location);
        printf("root location 2= %d \n",dir[1].location);
        return -1;
    }
    if(dir[0].location==cwd[0].location){
         printf("\nCan not delete CWD");
        return -1;
    }
    
    //check if its cwd or root 
    // fails if dir is not empty 
    //fails if path is / 
    //remove from disk 
    //remove from parent memory 
    int blocksNeeded=((dir->Size)+(vcb->block_size-1))/vcb->block_size;
    deallocateSpace(vcb,dir->location,blocksNeeded);
    dirInfo->parent[dirInfo->index].name[0]='\0';
    dirInfo->parent[dirInfo->index].location=-1;
    int blocksNeededForParent=((dirInfo->parent[0].Size)+(vcb->block_size-1))/vcb->block_size;
    LBAwrite(dirInfo->parent,blocksNeededForParent,dirInfo->parent[0].location);
    free(dirInfo);
    return 0;
}



int findUnusedEntry(DirectoryEntry *parent ){
    //returns index
    int found=-1;
    int originalsize=parent->Size/sizeof(DirectoryEntry);
    for(int i=0;i<originalsize;i++){
		if(parent[i].name[0]!='\0'){
            continue;
        }
        found=i;
        break;
	}
    if(found==-1){
    // If there is no space then add more
    int newSize=(originalsize+sizeof(DirectoryEntry));
    //init a new directory array
     DirectoryEntry* dir=malloc(newSize);
    int blocksNeeded=((newSize)+(vcb->block_size-1))/vcb->block_size;
	int startBlock=allocateSpace(vcb, blocksNeeded); 
    memcpy(dir,parent,originalsize);// Copy parent
    //update new array
    time_t t =time(NULL);
	dir[0].accessed=t;
	dir[0].modified=t;
    dir[0].location=startBlock;
    //set index for new space found
    found=newSize/sizeof(DirectoryEntry);
    //change the location of the parent dir in its parent to new location
    DirectoryEntry* grandParent=LoadDir(&(dir[1]));
    for(int i=0;i<grandParent->Size;i++){
        if(grandParent[i].location==parent[0].location){
            grandParent[i].location=startBlock;
        }
	}
    LBAwrite(grandParent,grandParent->Size/vcb->block_size,grandParent->location);
    free(grandParent);
    //write new dir to disk
    LBAwrite(dir,blocksNeeded,startBlock);
    //clear old parent from disk
    int parentClear=(parent[0].Size+(vcb->block_size-1))/vcb->block_size;
    deallocateSpace(vcb,parent[0].location,parentClear);
    //set parent in memory to new parent 
    parent=&dir[0];

    }
    return found;//return the available index

}
int fs_mkdir(const char *pathname, mode_t mode){
    ppInfo* dirInfo=malloc(sizeof(ppInfo));
    if (dirInfo == NULL) {
    // handle allocation error
    exit(EXIT_FAILURE);
    }
    int infoStatus=ParsePath((char*)pathname,dirInfo);
    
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
    //init new dir 
    int bytesNeeded=10*sizeof(DirectoryEntry);
	int blocksNeeded=(bytesNeeded+(vcb->block_size-1))/vcb->block_size;
	bytesNeeded=blocksNeeded*vcb->block_size;
	int actualDirEntries=bytesNeeded/sizeof(DirectoryEntry);
	DirectoryEntry* dir=malloc(actualDirEntries*sizeof(DirectoryEntry));
     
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
    //parent dir

    strcpy(dir[1].name,"..");
    if(cwd==NULL){
       printf("\ncwd is null test\n");
    }
	dir[1].Size=dirInfo->parent[0].Size;

	dir[1].location=dirInfo->parent->location;
	dir[1].type=dirInfo->parent->type;
	dir[1].creation_time=dirInfo->parent->creation_time;
	dir[1].modified=dirInfo->parent->modified;
	dir[1].accessed=dirInfo->parent->accessed;
    //now copy new dir in to parent 
;
    int index = findUnusedEntry(dirInfo->parent);

    if (index < 0 || index >= dirInfo->parent->Size/sizeof(DirectoryEntry)) {
    // handle invalid index error
    exit(EXIT_FAILURE);
    }

    memcpy(&dirInfo->parent[index],&dir[0],sizeof(DirectoryEntry));
    int parentWrite=(dirInfo->parent[0].Size+(vcb->block_size-1))/vcb->block_size;
    strcpy(dirInfo->parent[index].name,dirInfo->lastElement);
    //write parent changes to disk
    LBAwrite(dirInfo->parent,parentWrite,dirInfo->parent[0].location);
    //write new dir to disk
    LBAwrite(dir,blocksNeeded,startBlock);
	free(dir);
    free(dirInfo);
	return startBlock;
}
int ParsePath(char* pathname,ppInfo* ppi){
    char* path=malloc(PATH_MAX*sizeof(char));
	strncpy(path,pathname,PATH_MAX);//to avoid path being changed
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
    DirectoryEntry* parent=startdir;
    char* token1 = strtok_r(path,"/",&saveptr);
    if (token1 == NULL){
		{
			if(strcmp(path,"/") == 0) 
			{
                //root check 
                //if it's root parsepath returns -2
				ppi->parent = parent;
				ppi->index = 0;
				ppi->lastElement = NULL;
				return (0);
			}
			return (-1);
		}
    }
    while(token1!=NULL){
        int index=FindEntryInDir(parent,token1);
        char* token2=strtok_r(NULL,"/",&saveptr);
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
    if(result<0){
        exit(EXIT_SUCCESS);
    }
    return (GetType(&dirInfo->parent[dirInfo->index])==TYPE_FILE);

}//return 1 if file, 0 otherwise
int fs_isDir(char * pathname){
    ppInfo* dirInfo=malloc(sizeof(ppInfo));
    int result=ParsePath(pathname,dirInfo);
    if(result<0){
        exit(EXIT_SUCCESS);
    }
    if(dirInfo->index==-1){
        printf("\nDoes not exist");
        return 0;
    }
    return (GetType(&dirInfo->parent[dirInfo->index])==TYPE_DIRECTORY);
    
}//return 1 if dir, 0 otherwise
enum FileType GetType(DirectoryEntry* child){
    return child->type;
}
DirectoryEntry* LoadDir(DirectoryEntry* child){
    int bytesNeeded=child->Size;
	int blocksNeeded=(bytesNeeded+(vcb->block_size-1))/vcb->block_size;
    DirectoryEntry* buffer=malloc( blocksNeeded*vcb->block_size);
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
        printf("fs_opendir:Directory does not exist\n");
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
    DirectoryEntry* loadedDir = LoadDir(&dirInfo.parent[dirInfo.index]);
    if (loadedDir == NULL) {
        free(dirp);
        printf("Loading the directory failed\n");
        return NULL;
    }
    dirp->d_reclen=loadedDir[0].Size/sizeof(DirectoryEntry);
    dirp->directory=loadedDir;
    dirp->di=malloc(sizeof(fs_diriteminfo));
    strcpy(dirp->di->d_name,loadedDir[0].name);
    dirp->di->fileType=loadedDir->type;
    dirp->di->d_reclen=loadedDir[0].Size/sizeof(DirectoryEntry);
    return dirp;
}

fs_diriteminfo *fs_readdir(fdDir *dirp) 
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
    strcpy(dirp->di->d_name,dirp->directory[dirp->dirEntryPosition].name);
    dirp->di->fileType=dirp->directory->type;
    dirp->di->d_reclen=dirp->directory[dirp->dirEntryPosition].Size/sizeof(DirectoryEntry);

    struct fs_diriteminfo *dirEntry = dirp->di;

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

