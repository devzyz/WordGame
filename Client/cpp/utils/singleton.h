#ifndef SINGLETON_H
#define SINGLETON_H

#include <memory>

// 通用单例基类
template<typename T>
class Singleton
{
public:
    static std::shared_ptr<T> GetInstance()
    {
        static std::shared_ptr<T> instance(new T);
        return instance;
    }

    virtual ~Singleton() = default;

protected:
    Singleton() = default;
    Singleton(const Singleton&) = delete;
    Singleton& operator=(const Singleton&) = delete;
};

#endif // SINGLETON_H
