#ifndef FS_SHELL_HELPER_H
#define FS_SHELL_HELPER_H

#if defined (__ANDROID__) || defined( __linux )

#include <sys/stat.h>
#include <unistd.h>

#endif


#if defined (__ANDROID__) || defined( __linux )

#define OS_PATH_MAX PATH_MAX
#define OS_PATH_LEN 512

struct block_dev_info {
	int  m_bus_type;         // 0-Unknown, 1-ATA(SATA/PATA/IDE), 2-SCSI(SATA), 3-USB
	char m_name[32];         // sr0  sdb1 ...
	char m_path[256];        // /dev/sr0  /dev/sdb1 ...
	char m_dev_info[256];    // device info (model/vendor_name product_name rev ...)
	char m_dev_serial[128];  // device serial number
	int  m_dev_intf;         // device interface id
	int  m_dev_LUN;          // device storage LUN id   
	int  m_dev_LUN_type;     // LUN type: 0-Unknown disk, 1-CDROM, 2-DISK
	int  m_dev_Part;         // device storage LUN(x)'s partition id: 0-INVALID. 1,2,3... part id
};

struct disk_mount_info {
  int  m_SysLUN;          // 0, 1, 2 ...
  int  m_Type;            // LUN type: 0-Invalid, 1-CDROM, 2-DISK
  char m_blk_path[256];   // /dev/sr0  /dev/sdb1 ...
  char m_fs_Path[256];    // /mnt/usb/disk0
};

struct disk_mount_info_list {
  struct disk_mount_info m_list[8];
};

struct disk_connect_info {
  int busnum; //0-128(max 4)
  int devnum; //1-128
};

struct disk_connect_info_list {
  struct disk_connect_info m_list[128];
};

#endif

#ifdef __cplusplus
extern "C" {
#endif

extern int strStartWiths(const char *str1,const char *str2);

#if defined (__ANDROID__) || defined( __linux )
extern char * GetBlockDevMountPath(char* sBlkDev);
extern char * GetBlockDevByMountPath(char* sMntPath);
extern int GetBlockDevInfo(char* sBlkDev, struct block_dev_info* blk_dev_info);
extern char* GetBlockDevSN(char* szBlkDev);


extern int SFGetDiskConnectionListByID(unsigned short wVID, unsigned short wPID, struct disk_connect_info_list* disk_conn_info_list);
extern int SFGetDiskConnectionList(struct disk_connect_info_list* disk_conn_info_list);
extern int SFGetDiskConnectionCountByID(unsigned short wVID, unsigned short wPID);
extern int SFGetDiskConnectionCount();

extern int SFGetDiskMountInfoBySerial(char* szSerial, struct disk_mount_info_list* disk_mount_info_list);
extern int SFGetDiskMountInfoByConnection(unsigned int nBusNum, unsigned int nDevAddr, struct disk_mount_info_list* disk_mount_info_list);

#endif

#ifdef __cplusplus
}
#endif

#endif
