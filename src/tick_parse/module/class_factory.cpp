//
// Created by admin、 on 2022/11/29.
//
//工厂类定义 class_factory.cpp
#include "class_factory.h"
#include "list"
#include "memory"

std::shared_ptr<module> ClassFactory::get_instance(const char *class_name) {
    if (Static::_static<0, create_obj_map>().find(class_name) == Static::_static<0, create_obj_map>().end()) {
        return NULL;
    }
    return Static::_static<0, create_obj_map>()[class_name];
}

std::list<fun_ptr> &ClassFactory::get_instance_list() {
    return Static::_static<0, create_obj_list>();
}

void ClassFactory::register_class(const char *class_name, const fun_ptr& fp) {
    Static::_static<0, create_obj_map>().insert(std::make_pair(class_name, fp));
    Static::_static<0, create_obj_list>().push_back(fp);
}

