//
// Created by admin、 on 2023/12/20.
//

#ifndef SIM_TRADER_SERVER_PROCESS_LOCK_H
#define SIM_TRADER_SERVER_PROCESS_LOCK_H
/* Too many parameters ，Different types of locks
 * Write dead!!!!!!!!!
 * */
/* Set non blocking write lock */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>

#define PROCESS_FILE_LOCK_FILL_PATH "/tmp/process_lock_file_22222"

class ProcessLock {
public:
    ProcessLock() {
        m_fd = open(PROCESS_FILE_LOCK_FILL_PATH, O_WRONLY | O_CREAT, 0777);
    }

    inline void try_lock() {
        int ret = flock(m_fd, LOCK_EX);
        printf("%d", ret);
    };

    ~ProcessLock() {
        flock(m_fd, LOCK_UN);
        close(m_fd);
    }

private:
    int m_fd = 0;
};

#endif //SIM_TRADER_SERVER_PROCESS_LOCK_H
