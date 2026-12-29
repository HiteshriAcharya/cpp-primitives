#include <memory>

template <typename T>
class UniquePtr{

private:
    T* data_;

public:

    UniquePtr() : data_(nullptr) {};
    UniquePtr(T* data) : data_(data) {};

    UniquePtr(const UniquePtr& other) = delete;
    UniquePtr& operator=(const UniquePtr& other) = delete;

    UniquePtr(UniquePtr&& other) noexcept : data_(other.data_){
        other.data_ = nullptr;
    }

    UniquePtr& operator=(UniquePtr&& other) noexcept{

        if(this == &other){
            return *this;
        }

        delete data_;

        data_ = other.data_;
        other.data_ = nullptr;

        return *this;
    }

    ~UniquePtr(){
        delete data_;
    }
};