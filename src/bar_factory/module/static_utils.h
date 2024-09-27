//
// Created by admin、 on 2022/11/29.
//

#ifndef JSQPY_STATIC_UTILS_H
#define JSQPY_STATIC_UTILS_H
//static_utils.h静态辅助类

class Static {
public:
    template<int N, class T>
    static T &_static() {
        //initial once
        static T _instance;
        return _instance;
    }
};

#endif //JSQPY_STATIC_UTILS_H
