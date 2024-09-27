//
// Created by admin、 on 2023/2/24.
//

#ifndef SIM_TRADER_SERVER_MSG_HEADER_H
#define SIM_TRADER_SERVER_MSG_HEADER_H
typedef struct {
    unsigned char bStartFlag; //协议包起始标志 0xFF
    unsigned char bVer; //版本号
    unsigned char bEncryptFlag; //加密标志(如果不加密,则为0)
    unsigned char bFrag; //是否有包分片(1 有包分片 0 无包分片)
    unsigned short wLen; //总包长
    unsigned short wCmd; //命令号
    unsigned short wSeq; //包的序列号,业务使用
    unsigned short wCrc; //Crc16校验码
    unsigned int dwSID; //会话ID
    unsigned short wTotal;//有包分片时，分片总数
    unsigned short wCurSeq;//有包分片时，分片序号
} NtPkgHead; //协议包头

typedef struct {
    NtPkgHead stNtPkgHead;
    unsigned char sBody[0];
} NtPkg; //协议包
#endif //SIM_TRADER_SERVER_MSG_HEADER_H
