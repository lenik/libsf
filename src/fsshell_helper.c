
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined (__ANDROID__) || defined( __linux )

// for readlink
#include <unistd.h>  
// for setmntent ...
#include <mntent.h>
// for readdir
#include <sys/types.h>
#include <dirent.h>
// for Query SN
#include <fcntl.h>
#include <scsi/scsi.h>
#include <scsi/sg.h>
#include <sys/ioctl.h>
// for isspace
#include <ctype.h>

#endif

#include "fsshell_helper.h"

#if defined (__ANDROID__) || defined( __linux )
char *strstrip(char *s)
{
  size_t size;
  char *end;
  size = strlen(s);
  if (!size)
    return s;
  end = s + size - 1;
  while (end >= s && isspace(*end))
    end--;
  *(end + 1) = '\0';
  while (*s && isspace(*s))
    s++;
  return s;
}
#endif

int strStartWiths(const char *str1,const char *str2)
{
    while(*str1 == *str2)
    {
        if(*str1 == '\0') // equal
            return 1;
         
        str1++;
        str2++;
    }
    if(*str2 == '\0')
      return 1;

    return 0;
}



#if defined (__ANDROID__) || defined( __linux )
// sBlkDev -> sdb1  sr1 scd1 ...  (/dev/sdb1  /dev/sr1 /dev/scd1...)
// return -> /media/usb/disk0 /media/usb/cdrom0 ...
char * GetBlockDevMountPath(char* sBlkDev)
{
  char *Result = NULL;        
  int  nLen = 0;
  char *filename = "/proc/mounts";  // /etc/mtab   // /etc/fstab
  FILE *mntfile;  
  struct mntent *mntent;

  mntfile = setmntent(filename, "r");
  if (!mntfile) {
          printf("GetBlockDevMountPath: Failed to read mtab file, error [%s]\n",
                          strerror(errno));
          return Result;
  }  

  mntent = getmntent(mntfile);
  while( NULL != mntent )
  {
    //printf("GetBlockDevMountPath: %s, %s, %s, %s\n",
    //                      mntent->mnt_dir,
    //                      mntent->mnt_fsname,
    //                      mntent->mnt_type,
    //                      mntent->mnt_opts);
    if (strstr(mntent->mnt_fsname, sBlkDev)!=NULL) 
    {
      nLen = strlen(mntent->mnt_dir)+1;
      Result = (char*)malloc(nLen);
      strcpy(Result, mntent->mnt_dir);
      break;
    }
    mntent = getmntent(mntfile);
  }

  endmntent(mntfile);
  return Result;
}
#endif

#if defined (__ANDROID__) || defined( __linux )
// sMntPath -> /media/usb/disk0 /media/usb/cdrom0 ...
// return -> /dev/sdb1  /dev/sr1...
char * GetBlockDevByMountPath(char* sMntPath)
{
  char *Result = NULL;        
  int  nLen = 0;
  char *filename = "/proc/mounts";  // /etc/mtab   // /etc/fstab
  FILE *mntfile;  
  struct mntent *mntent;

  mntfile = setmntent(filename, "r");
  if (!mntfile) {
    printf("GetBlockDevByMountPath: Failed to read mtab file, error [%s]\n",
            strerror(errno));
    return Result;
  }

  mntent = getmntent(mntfile);
  while( NULL != mntent )
  {
    printf("GetBlockDevByMountPath: %s, %s, %s, %s\n",
                            mntent->mnt_dir,
                            mntent->mnt_fsname,
                            mntent->mnt_type,
                            mntent->mnt_opts);
    if (strstr(mntent->mnt_dir, sMntPath)!=NULL) 
    {
      nLen = strlen(mntent->mnt_fsname)+1;
      Result = (char*)malloc(nLen);
      strcpy(Result, mntent->mnt_fsname);
      break;
    }
    mntent = getmntent(mntfile);
  }

  endmntent(mntfile);
  return Result;
}
#endif

#if defined (__ANDROID__) || defined( __linux )
// 在 GetBlockDevInfo 中调用
// sblk_disk_path -> ata-WDC_WD10EVDS-63N5B1_WD-WCAU49481174
void blkdiskpath_to_info(char* sblk_disk_path, struct block_dev_info* blk_dev_info)
{
  
  char* s_pos=NULL;
  /*  
  char  s_temp[256]={0};
  char  s_temp1[256]={0};
  char  s_temp2[256]={0};
  char  s_temp3[256]={0};
  char  s_disk_name[256]={0};            
  */
  char*  s_temp; 
  char*  s_temp1; 
  char*  s_temp2; 
  char*  s_temp3; 
  char*  s_disk_name;
      
  s_temp = (char*)malloc(OS_PATH_LEN); memset(s_temp, 0, OS_PATH_LEN);
  s_temp1= (char*)malloc(OS_PATH_LEN); memset(s_temp1, 0, OS_PATH_LEN);
  s_temp2= (char*)malloc(OS_PATH_LEN); memset(s_temp2, 0, OS_PATH_LEN);
  s_temp3= (char*)malloc(OS_PATH_LEN); memset(s_temp3, 0, OS_PATH_LEN);
  s_disk_name= (char*)malloc(OS_PATH_LEN); memset(s_disk_name, 0, OS_PATH_LEN);
    
  memset(blk_dev_info, 0, sizeof(struct block_dev_info));
  
  memset(s_disk_name, 0, OS_PATH_LEN);
  strcpy(s_disk_name, sblk_disk_path);
  
  blk_dev_info->m_bus_type=0;
  
  //printf("s_disk_name=%s \n",s_disk_name);   

  //**********************************************************
  if (strStartWiths(s_disk_name, "ata-")) {
    // ata-ST31000525SV_6VP17SN7
    // ata-WDC_WD10EVDS-63N5B1_WD-WCAU49481174 -> ../../sda
    // ata-VMware_Virtual_SATA_CDRW_Drive_00000000000000000001 -> ../../sr0
    blk_dev_info->m_bus_type=1;
    s_pos = strchr(s_disk_name, '-');  
    if (s_pos!=NULL) {
      s_pos++; // 跳过ata-
      if (s_pos!=NULL) {
        memset(s_temp, 0, OS_PATH_LEN);
        strcpy(s_temp, s_pos);
        s_pos = strrchr(s_temp, '_'); // 取最后一个_位置
        if (s_pos!=NULL) {
          *s_pos = '\0';
          s_pos++;
          if (s_pos!=NULL) 
            strcpy(blk_dev_info->m_dev_serial, s_pos);
        }
        strcpy(blk_dev_info->m_dev_info, s_temp); 
      }
    }
  } 
  //**********************************************************
  else if (strStartWiths(s_disk_name, "scsi-")) {
    // scsi-SATA_ST31000525SV_6VP17SN7
    // scsi-SATA_WDC_WD10EVDS-63_WD-WCAU49474761
    blk_dev_info->m_bus_type=2;
    s_pos = strchr(s_disk_name, '-'); 
    if (s_pos!=NULL) {
      s_pos++;
      if (s_pos!=NULL) {
        memset(s_temp, 0, OS_PATH_LEN);
        strcpy(s_temp, s_pos);
        s_pos = strrchr(s_temp, '_'); // 取最后一个_位置
        if (s_pos!=NULL) {
          *s_pos = '\0';
          s_pos++;
          if (s_pos!=NULL) 
            strcpy(blk_dev_info->m_dev_serial, s_pos);
        }
        strcpy(blk_dev_info->m_dev_info, s_temp); 
      }
    }              
  } 
  //**********************************************************
  else if (strStartWiths(s_disk_name, "usb-")) {   
    //printf("is usb \n");           
    // usb-USB_Device_SZU0011500012109-0:0
    // usb-USB_Device_SZU0011500012109-0:1
    // usb-USB_Device_SZU0011500012109-0:1-part1
    blk_dev_info->m_bus_type=3;
    
    s_pos = strchr(s_disk_name, '-'); 
    if (s_pos!=NULL) {
      s_pos++;
      
      memset(s_temp, 0, OS_PATH_LEN);
      strcpy(s_temp, s_pos);
      s_pos = strrchr(s_temp, '_'); // 取最后一个_位置
      if (s_pos!=NULL) {
        *s_pos = '\0';
        s_pos++;
        if (s_pos!=NULL) {
          memset(s_temp1, 0, OS_PATH_LEN);
          strcpy(s_temp1, s_pos); // s_temp1 -> SZU0011500012109-0:1-part1
          
          s_pos = strchr(s_temp1, '-'); 
          if (s_pos!=NULL) {
            *s_pos = '\0';
            s_pos++; 
            if (s_pos!=NULL) {
              memset(s_temp2, 0, OS_PATH_LEN);
              strcpy(s_temp2, s_pos); // s_pos -> 0:1-part1  
              s_pos = strchr(s_temp2, '-'); 
              if (s_pos!=NULL) {
                *s_pos = '\0';
                s_pos++; 
                if (s_pos!=NULL) {
                  memset(s_temp3, 0, OS_PATH_LEN);
                  strcpy(s_temp3, s_pos); // s_pos -> part1 
                   
                  if (strStartWiths(s_temp3, "part")) {
                    s_pos = s_pos+4;
                    if (s_pos!=NULL)
                      blk_dev_info->m_dev_Part = atoi(s_pos);     
                  }
                }
              }
              s_pos = strchr(s_temp2, ':'); 
              if (s_pos!=NULL) {
                *s_pos = '\0';
                s_pos++; 
                if (s_pos!=NULL)
                  blk_dev_info->m_dev_LUN = atoi(s_pos);         
              }
              if (s_temp2[0]>='0' && s_temp2[0]<='9')
                blk_dev_info->m_dev_intf = atoi(s_temp2);
            }               
          }
          strcpy(blk_dev_info->m_dev_serial, s_temp1);
        }
      }
      strcpy(blk_dev_info->m_dev_info, s_temp); 
    }              
  }
  free(s_temp);
  free(s_temp1);
  free(s_temp2);
  free(s_temp3);
  free(s_disk_name);
}
#endif

#if defined (__ANDROID__) || defined( __linux )
// sBlkDev: /dev/sdb1  /dev/sr1 /dev/scd1...  
// return : 0-OK , <>0 - FAIL
int GetBlockDevInfo(char* sBlkDev, struct block_dev_info* blk_dev_info)
{
  int   n_ret = 1;
  struct block_dev_info target;
  char* s_pos=NULL;
  /*
  char  s_blk_name[256]={0};
  char  s_full_blk_name[256]={0};
  char  s_full_path[256]={0};
  */
  char*  s_blk_name;
  char*  s_full_blk_name;
  char*  s_full_path;
  char* s_disk_path="/dev/disk/by-id";
  int   n_len=0;
  DIR *dirptr=NULL;
  int i=1;
  struct dirent *entry;

  s_blk_name = (char*)malloc(OS_PATH_LEN); memset(s_blk_name, 0, OS_PATH_LEN);
  s_full_blk_name = (char*)malloc(OS_PATH_MAX); memset(s_full_blk_name, 0, OS_PATH_MAX);
  s_full_path = (char*)malloc(OS_PATH_LEN); memset(s_full_path, 0, OS_PATH_LEN);

  memset(&target, 0, sizeof(struct block_dev_info));

  dirptr = opendir(s_disk_path);
  if(dirptr==NULL)
  {
    printf("opendir failed! \n");
  }
  else
  {    
	entry=readdir(dirptr);
	while( NULL != entry )
    {
      printf("filename%d=%s\n",i,entry->d_name);
      i++;

      memset(s_full_path, 0, OS_PATH_LEN);
      memset(s_blk_name, 0, OS_PATH_LEN);
      memset(s_full_blk_name, 0, OS_PATH_MAX);

      strcat(s_full_path, s_disk_path);
      strcat(s_full_path, (char*)"/");
      strcat(s_full_path, entry->d_name);

      n_len = readlink(s_full_path, s_blk_name, OS_PATH_LEN);
      if (n_len>0) {
        if (realpath(s_blk_name, s_full_blk_name)!=NULL) {
          if (strstr(s_full_blk_name, sBlkDev)!=NULL) {        
          
            n_ret = 0;
            
            blkdiskpath_to_info(entry->d_name, &target);

            strcpy(target.m_path, s_full_blk_name);
            s_pos = strrchr(s_full_blk_name, '/');
            if (s_pos!=NULL) {
              s_pos++;
              if (s_pos!=NULL) 
                strcpy(target.m_name, s_pos);
            }
            
            target.m_dev_LUN_type = 0;
            if (strstr(s_full_blk_name, "/sr")!=NULL) //sr0 sr1
              target.m_dev_LUN_type = 1;
            else if (strstr(s_full_blk_name, "/sd")!=NULL)  //sda sdb(sdb1 sdb2)
              target.m_dev_LUN_type = 2;
            else if (strstr(s_full_blk_name, "/ub")!=NULL)  //uba ubb(ubb1 ubb2)
              target.m_dev_LUN_type = 2;
            
            break;
          }
        }
      }      
      entry=readdir(dirptr);		
    }
    closedir(dirptr);
  }
  memcpy(blk_dev_info, &target, sizeof(struct block_dev_info));

  free(s_full_path);
  free(s_blk_name);
  free(s_full_blk_name);

  return n_ret;
  
}
#endif

#if defined (__ANDROID__) || defined( __linux )
struct block_dev_info_list {
  struct block_dev_info m_list[16];
};

int GetBlockDevInfoArrBySerial(char* szSerial, struct block_dev_info_list * blk_info_list) 
{
  int n_cnt=0;
  int n_tmp = 0;
  int i = 0;
  int n_len = 0;
  DIR *dirptr=NULL;
  struct dirent *entry;
  struct block_dev_info target;
  char* s_pos=NULL;
  /*
  char  s_blk_name[256]={0};
  char  s_full_blk_name[256]={0};
  char  s_full_path[256]={0};
  */
  char*  s_blk_name;
  char*  s_full_blk_name;
  char*  s_full_path;
  char* s_disk_path="/dev/disk/by-id";  
  

  s_blk_name = (char*)malloc(OS_PATH_LEN); memset(s_blk_name, 0, OS_PATH_LEN);
  s_full_blk_name = (char*)malloc(OS_PATH_MAX); memset(s_full_blk_name, 0, OS_PATH_MAX);
  s_full_path = (char*)malloc(OS_PATH_LEN); memset(s_full_path, 0, OS_PATH_LEN);

  //printf("GetBlockDevInfoArrBySerial 0 \n");
  blk_info_list->m_list[0].m_bus_type=0;
  //printf("GetBlockDevInfoArrBySerial 1 \n");
  
  dirptr = opendir(s_disk_path);
  if(dirptr==NULL)  
  {
    //printf("opendir failed!\n");
  }
  else
  {    
    while(1)
    {
    
      entry=readdir(dirptr);
      if (entry==NULL) {
        //printf("readdir entry=NULL! \n");
        break;
      }

      blkdiskpath_to_info(entry->d_name, &target);
      //printf("GetBlockDevInfoArrBySerial0 %s len=%d\n", target.m_dev_serial, (int)strlen(target.m_dev_serial));
      // stricmp
      //printf("GetBlockDevInfoArrBySerial1 %s len=%d\n", szSerial, (int)strlen(szSerial));
      n_tmp = strcasecmp(szSerial, target.m_dev_serial);
      //printf("GetBlockDevInfoArrBySerial1 %s len=%d n_tmp=%d\n", szSerial, (int)strlen(szSerial), n_tmp);
      if (n_tmp==0) {
     
        target.m_dev_LUN_type = 0;
        
        memset(s_full_path, 0, OS_PATH_LEN);
        memset(s_blk_name, 0, OS_PATH_LEN);
        memset(s_full_blk_name, 0, OS_PATH_MAX);

        strcat(s_full_path, s_disk_path);
        strcat(s_full_path, (char*)"/");
        strcat(s_full_path, entry->d_name);

        n_len = readlink(s_full_path, s_blk_name, OS_PATH_LEN);
        //printf("readlink s_full_path=%s s_blk_name=%s! \n", s_full_path, s_blk_name);
        if (n_len>0) {
          //printf("readlink 0 s_blk_name=%s! \n", s_blk_name);
          if (realpath(s_blk_name, s_full_blk_name)!=NULL) {    
            //printf("realpath 1 s_full_blk_name=%s s_blk_name=%s! \n", s_full_blk_name, s_blk_name);
          } else {
            //printf("readlink 2 s_full_blk_name=%s! \n", s_full_blk_name);
            memset(s_full_blk_name, 0, OS_PATH_MAX);
            strcat(s_full_blk_name, "/dev");
            s_pos = strrchr(s_blk_name, '/');
            strcat(s_full_blk_name, s_pos);
            //printf("buildpath s_full_blk_name=%s s_blk_name=%s! \n", s_full_blk_name, s_blk_name);
          }

          if (strlen(s_full_blk_name)>0) {
            strcpy(target.m_path, s_full_blk_name);
            s_pos = strrchr(s_full_blk_name, '/');
            if (s_pos!=NULL) {
              s_pos++;
              if (s_pos!=NULL) 
                strcpy(target.m_name, s_pos);
            }
                          
            if (strstr(s_full_blk_name, "/sr")!=NULL) //sr0 sr1
              target.m_dev_LUN_type = 1;
            else if (strstr(s_full_blk_name, "/sd")!=NULL)  //sda sdb(sdb1 sdb2)
              target.m_dev_LUN_type = 2;
            else if (strstr(s_full_blk_name, "/ub")!=NULL)  //uba ubb(ubb1 ubb2)
              target.m_dev_LUN_type = 2;
          }
        }
        //printf("GetBlockDevInfoArrBySerial memcpy i=%d \n", i);
        memcpy(&blk_info_list->m_list[i], &target, sizeof(struct block_dev_info));
        i++;
        n_cnt++;
      }
    }
    closedir(dirptr);
  }
  free(s_full_path);
  free(s_blk_name);
  free(s_full_blk_name);  
 
  return n_cnt;
}
#endif

#if defined (__ANDROID__) || defined( __linux )
int SFGetDiskConnectionListByID(unsigned short wVID, unsigned short wPID, 
  struct disk_connect_info_list* disk_conn_info_list)
{
  int nCnt=0;

  int fd;
  unsigned short wTargetVID; 
  unsigned short wTargetPID;
  unsigned char nTargetBusNum;
  unsigned char nTargetDevAddr;
  DIR *dirptr=NULL;
  struct dirent *entry;
  /*
  char  szPathUSB[256]={0};
  char  szFile[256]={0};
  */
  char* szPathUSB;
  char* szFile;
  char* szTmp =NULL;
  
  char busnum[64]={0};
  int  nPos=0;
  int  nLen=0;

  char*  s_sys_usbfs_path="/sys/bus/usb/devices";
  
  szPathUSB = (char*)malloc(OS_PATH_MAX); memset(szPathUSB, 0, OS_PATH_MAX);
  szFile = (char*)malloc(OS_PATH_MAX); memset(szFile, 0, OS_PATH_MAX);

  disk_conn_info_list->m_list[0].busnum = -1;
  
  
  //printf("SFGetDiskConnectionListByID: aaaaaaaaaaaaa \n");
  
  dirptr = opendir((const char*)s_sys_usbfs_path);
  if(dirptr==NULL)  
  {
    //printf("SFGetDiskConnectionListByID: opendir failed!\n");
  }
  else
  {    
    chdir(s_sys_usbfs_path);
    while(1)
    {
    
      entry=readdir(dirptr);
      if (entry==NULL) {
        //printf("SFGetDiskConnectionListByID: readdir entry=NULL! \n");
        break;
      }     
      //printf("SFGetDiskConnectionListByID: 0 readdir entry->d_name=%s \n", entry->d_name);
      if (strchr("0123456789", entry->d_name[0])==NULL) 
        continue;
      //printf("SFGetDiskConnectionListByID: 1 readdir entry->d_name=%s \n", entry->d_name);
      if (strchr(entry->d_name, ':')!=NULL) //ignore host or hub
        continue;
      //printf("SFGetDiskConnectionListByID: 2 readdir entry->d_name=%s \n", entry->d_name);
      //if (! S_ISDIR(entry->d_type))
      //  continue;
      //printf("SFGetDiskConnectionListByID: 3 readdir entry->d_name=%s \n", entry->d_name);

      //printf("SFGetDiskConnectionListByID: process entry->d_name=%s \n", entry->d_name);
      
      memset(szPathUSB, 0, OS_PATH_MAX);
      strcat(szPathUSB, s_sys_usbfs_path);
      strcat(szPathUSB, "/");
      strcat(szPathUSB, entry->d_name);
      strcat(szPathUSB, "/");
    
      memset(szFile, 0, OS_PATH_MAX);
      strcat(szFile, szPathUSB);
      strcat(szFile, "/idVendor");
      fd = open(szFile, O_RDONLY | O_NONBLOCK);
      if (fd < 0) {
        //printf("open FAIL: %s, errno=%d\n", szFile, errno);
        continue;
      }    
      szTmp = (char*)malloc(16); memset(szTmp, 0, 16);
      read(fd, szTmp, 16); 
      wTargetVID = (unsigned short)strtol(szTmp, NULL, 16);
      //printf("wTargetVID=%d szTmp=%s", wTargetVID, szTmp);
      free(szTmp);
      close(fd);

      memset(szFile, 0, OS_PATH_MAX);
      strcat(szFile, szPathUSB);
      strcat(szFile, "/idProduct");
      fd = open(szFile, O_RDONLY | O_NONBLOCK);
      if (fd < 0) {
        //printf("open FAIL: %s, errno=%d\n", szFile, errno);
        continue;
      }    
      szTmp = (char*)malloc(16); memset(szTmp, 0, 16);
      read(fd, szTmp, 16); 
      wTargetPID = (unsigned short)strtol(szTmp, NULL, 16);
      //printf("wTargetPID=%d szTmp=%s", wTargetPID, szTmp);
      free(szTmp);
      close(fd);

      //printf("SFGetDiskConnectionListByID: process entry->d_name=%s wTargetVID=%d, wTargetPID=%d \n", 
      //  entry->d_name, wTargetVID, wTargetPID);

      if ((wTargetVID==wVID || wVID==0) && (wTargetPID==wPID||wPID==0)) {
        memset(szFile, 0, OS_PATH_MAX);
        strcat(szFile, szPathUSB);
        strcat(szFile, "/busnum");
        //20190720 red hat 5.5 不存在busnum文件，直接读取目录名即可
        if (access(szFile, F_OK)==0) {
          //printf("access F_OK: %s, errno=%d\n", szFile, errno);
          
          fd = open(szFile, O_RDONLY | O_NONBLOCK);
          if (fd < 0) {
            //printf("open FAIL: %s, errno=%d\n", szFile, errno);
            continue;
          }
          szTmp = (char*)malloc(8); memset(szTmp, 0, 8);
          read(fd, szTmp, 8); 
          nTargetBusNum = (unsigned char)strtol(szTmp, NULL, 10);
          free(szTmp);
          close(fd);
        } else {
          nPos = 0;
          nLen = strlen(&entry->d_name[0]);
          
          while (1) {
            if (entry->d_name[nPos] != '-') {
              busnum[nPos] = entry->d_name[nPos];
              nPos++;
              
              if (nPos>=nLen)
                break;
                
            } else {           
            
              szTmp = &busnum[0];
              nTargetBusNum = (unsigned char)strtol(szTmp, NULL, 10);
              
              break;
            }
          }
        }

        memset(szFile, 0, OS_PATH_MAX);
        strcat(szFile, szPathUSB);
        strcat(szFile, "/devnum");
        fd = open(szFile, O_RDONLY | O_NONBLOCK);
        if (fd < 0) {
          //printf("open FAIL: %s, errno=%d\n", szFile, errno);
          continue;
        }    
        szTmp = (char*)malloc(8); memset(szTmp, 0, 8);
        read(fd, szTmp, 8); 
        nTargetDevAddr = (unsigned char)strtol(szTmp, NULL, 10);
        free(szTmp);
        close(fd);

        disk_conn_info_list->m_list[nCnt].busnum = (int)nTargetBusNum;
        disk_conn_info_list->m_list[nCnt].devnum = (int)nTargetDevAddr;

        //printf("SFGetDiskConnectionListByID: process entry->d_name=%s wTargetVID=%d, wTargetPID=%d nTargetBusNum=%d, nTargetDevAddr=%d\n", 
        //  entry->d_name, wTargetVID, wTargetPID, nTargetBusNum, nTargetDevAddr);

        nCnt++;
        if (nCnt>=128)
          break;
        disk_conn_info_list->m_list[nCnt].busnum = -1;
      }
    }
    closedir(dirptr);
  }

  free(szPathUSB);
  free(szFile);

  return nCnt;
}
#endif

#if defined (__ANDROID__) || defined( __linux )
int SFGetDiskConnectionList(struct disk_connect_info_list* disk_conn_info_list)
{
  return SFGetDiskConnectionListByID(0xF118, 0, disk_conn_info_list);
}
#endif

#if defined (__ANDROID__) || defined( __linux )
int SFGetDiskConnectionCountByID(unsigned short wVID, unsigned short wPID)
{
  struct disk_connect_info_list disk_conn_info_list;
  return SFGetDiskConnectionListByID(wVID, wPID, &disk_conn_info_list);
}
#endif

#if defined (__ANDROID__) || defined( __linux )
int SFGetDiskConnectionCount()
{
  return SFGetDiskConnectionCountByID(0xF118, 0);
}
#endif

#if defined (__ANDROID__) || defined( __linux )
char* SFGetDiskSNByConnection(unsigned int nBusNum, unsigned int nDevAddr)
{
  int fd;
  unsigned char nTargetBusNum;
  unsigned char nTargetDevAddr;
  DIR *dirptr=NULL;
  struct dirent *entry;
  /*
  char  szPathUSB[256]={0};
  char  szFile[256]={0};
  */
  char* szPathUSB;
  char* szFile;
  char* szTmp=NULL;
  char* szSerial =NULL;
  
  char busnum[64]={0};
  int  nPos=0;
  int  nLen=0;

  char* s_sys_usbfs_path="/sys/bus/usb/devices";   
  
  szPathUSB = (char*)malloc(OS_PATH_MAX); memset(szPathUSB, 0, OS_PATH_MAX);
  szFile = (char*)malloc(OS_PATH_MAX); memset(szFile, 0, OS_PATH_MAX);

  dirptr = opendir(s_sys_usbfs_path);
  if(dirptr==NULL)  
  {
    printf("opendir failed!\n");
  }
  else
  {    
    while(1)
    {
    
      entry=readdir(dirptr);
      if (entry==NULL) {
        //printf("readdir entry=NULL! \n");
        break;
      }

      //printf("readdir entry->d_name=%s! \n", entry->d_name);

      if (strchr("0123456789", entry->d_name[0])==NULL) 
        continue;
      if (strchr(entry->d_name, ':')!=NULL) //ignore host or hub
        continue;
      //if (! S_ISDIR(entry->d_type))
      //  continue;
      
      memset(szPathUSB, 0, OS_PATH_MAX);
      strcat(szPathUSB, s_sys_usbfs_path);
      strcat(szPathUSB, "/");
      strcat(szPathUSB, entry->d_name);
      strcat(szPathUSB, "/");
    
      memset(szFile, 0, OS_PATH_MAX);
      strcat(szFile, szPathUSB);
      strcat(szFile, "/busnum");
      //20190720 red hat 5.5 不存在busnum文件，直接读取目录名即可
      if (access(szFile, F_OK)==0) {
        fd = open(szFile, O_RDONLY | O_NONBLOCK);
        if (fd < 0) {
          printf("open FAIL: %s, errno=%d\n", szFile, errno);
          continue;
        }    
        szTmp = (char*)malloc(8); memset(szTmp, 0, 8);
        read(fd, szTmp, 8); 
        nTargetBusNum = (unsigned char)strtol(szTmp, NULL, 10);
        free(szTmp);
        close(fd);
      } else {
        nPos = 0;
        nLen = strlen(&entry->d_name[0]);
        
        while (1) {
          if (entry->d_name[nPos] != '-') {
            busnum[nPos] = entry->d_name[nPos];
            nPos++;
            
            if (nPos>=nLen)
              break;
              
          } else {           
          
            szTmp = &busnum[0];
            nTargetBusNum = (unsigned char)strtol(szTmp, NULL, 10);
            
            break;
          }
        }
      
      }
      memset(szFile, 0, OS_PATH_MAX);
      strcat(szFile, szPathUSB);
      strcat(szFile, "/devnum");
      fd = open(szFile, O_RDONLY | O_NONBLOCK);
      if (fd < 0) {
        printf("open FAIL: %s, errno=%d\n", szFile, errno);
        continue;
      }    
      szTmp = (char*)malloc(8); memset(szTmp, 0, 8);
      read(fd, szTmp, 8); 
      nTargetDevAddr = (unsigned char)strtol(szTmp, NULL, 10);
      free(szTmp);
      close(fd);

      //printf("SFGetDiskSNByConnection: process entry->d_name=%s nTargetBusNum=%d, nTargetDevAddr=%d \n", 
      //  entry->d_name, nTargetBusNum, nTargetDevAddr);

      if ((unsigned int)nTargetBusNum==nBusNum && (unsigned int)nTargetDevAddr==nDevAddr) {

        memset(szFile, 0, OS_PATH_MAX);
        strcat(szFile, szPathUSB);
        strcat(szFile, "/serial");
        fd = open(szFile, O_RDONLY | O_NONBLOCK);
        if (fd < 0) {
          printf("open FAIL: %s, errno=%d\n", szFile, errno);
          continue;
        }    
        szSerial = (char*)malloc(128);
        memset(szSerial, 0 , 128);
        read(fd, szSerial, 128);
        close(fd);    

      //printf("SFGetDiskSNByConnection: process entry->d_name=%s nTargetBusNum=%d, nTargetDevAddr=%d szSerial=%s\n", 
      //  entry->d_name, nTargetBusNum, nTargetDevAddr, szSerial);

        break;
      }

    }
    closedir(dirptr);
  }  
  free(szPathUSB);
  free(szFile);

  return szSerial;
}
#endif

#if defined (__ANDROID__) || defined( __linux )
int SFGetDiskMountInfoByConnection(unsigned int nBusNum, unsigned int nDevAddr, struct disk_mount_info_list* disk_mount_info_list)
{
  int nCnt=0;
  char* szSerial =NULL;
  char* szSerialTmp =NULL;

  szSerial = SFGetDiskSNByConnection(nBusNum, nDevAddr);
  if (szSerial!=NULL) {
    szSerialTmp = strstrip(szSerial);
    //printf("SFGetDiskMountInfoByConnection SFGetDiskSNByConnection szSerialTmp %s \n", szSerialTmp);
    nCnt = SFGetDiskMountInfoBySerial(szSerialTmp, disk_mount_info_list);
    free(szSerial);
  }

  return nCnt; 
}
#endif

#if defined (__ANDROID__) || defined( __linux )
int SFGetDiskMountInfoBySerial(char* szSerial, struct disk_mount_info_list* disk_mount_info_list)
{
  struct block_dev_info_list blk_info_list;
  int n_item = 0;
  int i=0;
  char* s_fs_path=NULL;
  
  disk_mount_info_list->m_list[0].m_Type = 0;

  memset(&blk_info_list, 0, sizeof(struct block_dev_info_list));
  GetBlockDevInfoArrBySerial(szSerial, &blk_info_list);
  
  for (i=0;i<16;i++) {
    if (blk_info_list.m_list[i].m_bus_type==3) { //USB
      if (blk_info_list.m_list[i].m_dev_LUN_type==1) // CDROM
      {
        memset(&disk_mount_info_list->m_list[n_item], 0, sizeof(struct disk_mount_info));
        disk_mount_info_list->m_list[n_item].m_SysLUN=blk_info_list.m_list[i].m_dev_LUN;
        disk_mount_info_list->m_list[n_item].m_Type=1;
        //printf("CDROM %s \n", blk_info_list.m_list[i].m_path);
        if (strlen(blk_info_list.m_list[i].m_path)>0) {
          strcpy(disk_mount_info_list->m_list[n_item].m_blk_path, 
            blk_info_list.m_list[i].m_path);
          
          s_fs_path=GetBlockDevMountPath(blk_info_list.m_list[i].m_path);
          if (s_fs_path!=NULL)
          {
            if (strlen(s_fs_path)>0) 
              strcpy(disk_mount_info_list->m_list[n_item].m_fs_Path, s_fs_path);
            free(s_fs_path);
          }
        }
        n_item++;
      } 
      else if (blk_info_list.m_list[i].m_dev_LUN_type==2) //DISK
      {
        if (blk_info_list.m_list[i].m_dev_Part>0 
            || strlen(blk_info_list.m_list[i].m_path)>0) {
          //printf("DISK %s \n", blk_info_list.m_list[i].m_path);
          s_fs_path=GetBlockDevMountPath(blk_info_list.m_list[i].m_path);
          if (s_fs_path!=NULL)
          {
            if (strlen(s_fs_path)>0) 
              strcpy(disk_mount_info_list->m_list[n_item].m_fs_Path, s_fs_path);
            free(s_fs_path);

            disk_mount_info_list->m_list[n_item].m_SysLUN=blk_info_list.m_list[i].m_dev_LUN;
            disk_mount_info_list->m_list[n_item].m_Type=2;

            strcpy(disk_mount_info_list->m_list[n_item].m_blk_path, 
                   blk_info_list.m_list[i].m_path);
            n_item++;
          }
                 
          
        }
      }
    }  
    if (n_item>=8)
      break;
      
    disk_mount_info_list->m_list[n_item].m_Type = 0;
  }
  
  return n_item;
}
#endif

/*
int scsi_get_serial(int fd, void *buf, size_t buf_len) {
    // we shall retrieve page 0x80 as per http://en.wikipedia.org/wiki/SCSI_Inquiry_Command
    unsigned char inq_cmd[] = {INQUIRY, 1, 0x80, 0, buf_len, 0};
    unsigned char sense[32];
    struct sg_io_hdr io_hdr;
            int result;

    memset(&io_hdr, 0, sizeof (io_hdr));
    io_hdr.interface_id = 'S';
    io_hdr.cmdp = inq_cmd;
    io_hdr.cmd_len = sizeof (inq_cmd);
    io_hdr.dxferp = buf;
    io_hdr.dxfer_len = buf_len;
    io_hdr.dxfer_direction = SG_DXFER_FROM_DEV;
    io_hdr.sbp = sense;
    io_hdr.mx_sb_len = sizeof (sense);
    io_hdr.timeout = 5000;

    result = ioctl(fd, SG_IO, &io_hdr);
    if (result < 0)
        return result;

    if ((io_hdr.info & SG_INFO_OK_MASK) != SG_INFO_OK)
        return 1;

    return 0;
}
*/

/*
//szBlkDev -> /dev/sdb1  /dev/sr0  or scsi device file
char* GetBlockDevSN(char* szBlkDev) 
{
    int len=0;
    char* result=NULL;
    char scsi_serial[255];
    int rc;
    int fd;

    fd = open(szBlkDev, O_RDONLY | O_NONBLOCK);
    if (fd < 0) {
        printf("open FAIL, errno=%d\n", errno);
        return result;
    }

    memset(scsi_serial, 0, sizeof (scsi_serial));
    rc = scsi_get_serial(fd, scsi_serial, 255);
    // scsi_serial[3] is the length of the serial number
    // scsi_serial[4] is serial number (raw, NOT null terminated)
    if (rc < 0) {
        printf("FAIL, rc=%d, errno=%d\n", rc, errno);
    } else if (rc == 1) {
        printf("FAIL, rc=%d, drive doesn't report serial number\n", rc);
    } else {
        len = scsi_serial[3];
        if (len<=0) {
            printf("Failed to retrieve serial for len=%d %s\n", len, szBlkDev);
        } else {
            printf("Serial Number: %d %s\n", len, (char *) &scsi_serial[4]);
            result = (char*)malloc(len+1); 
            memset(result, 0, len+1);
            memcpy(result, (char *) &scsi_serial[4], len);
        }
    }
    close(fd);

    return result;
}
*/



