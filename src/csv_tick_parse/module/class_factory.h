//
// Created by admin、 on 2022/11/29.
//

#ifndef JSQPY_CLASS_FACTORY_H
#define JSQPY_CLASS_FACTORY_H
#ifndef _CLASS_FACTORY_H
#define _CLASS_FACTORY_H

#include <iostream>
#include <map>
#include <list>
#include "static_utils.h"
#include "module.h"
#include "memory"
// 存放的是Register中的 instance函数
//typedef void *(*fun_ptr)();
typedef std::shared_ptr<module> fun_ptr;
typedef std::map<const char *, fun_ptr> create_obj_map;
typedef std::list<fun_ptr> create_obj_list;

class ClassFactory {
public:
    static std::shared_ptr<module> get_instance(const char *);

    static std::list<fun_ptr> & get_instance_list();

    static void register_class(const char *, const fun_ptr&);
};

#endif
#endif //JSQPY_CLASS_FACTORY_H
