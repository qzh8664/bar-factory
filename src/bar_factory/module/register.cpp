//
// Created by admin、 on 2022/11/29.
//

#include "register.h"

//辅助注册类的实现
Register::Register(const char *class_name, fun_ptr fp) {
    ClassFactory::register_class(class_name, fp);
}