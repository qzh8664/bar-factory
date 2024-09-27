//
// Created by admin、 on 2023/6/9.
//
#include "tonglian_subscriber.h"
#include "common_header.h"
#include "common/tonglian_content.h"

int main(int argc, char *argv[]) {
    tonglian_content::GetInstance().init();
    tonglian_subscriber subscriber;
    subscriber.subscriber();
    while (true) {
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    }
    return 0;
}

