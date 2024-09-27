//
// Created by admin、 on 2022/11/29.
//

#ifndef JSQPY_REGISTER_H
#define JSQPY_REGISTER_H

//register.h 宏和辅助注册类
#ifndef _REGISTER_H
#define _REGISTER_H
#include "module.h"
#include "class_factory.h"

class Register {
public:
    Register(const char *, fun_ptr);
};

#define REGISTER(class_name)            \
    class Register##class_name {        \
        public:                         \
            static std::shared_ptr<module> instance() {         \
                static std::once_flag s_flag; \
                static std::shared_ptr<module> instance_(nullptr); \
                std::call_once(s_flag, [&]() { \
                     instance_ = std::make_shared<class_name>(#class_name); \
                 }); \
                return instance_; \
            }                           \
        private:                        \
            static const Register _static_register; \
    };                                   \
    const Register Register##class_name::_static_register(#class_name, Register##class_name::instance());
#endif


#endif //JSQPY_REGISTER_H
