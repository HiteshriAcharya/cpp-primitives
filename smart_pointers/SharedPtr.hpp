/**
 * Further improvementa:
 * 
 * Introduce an implcit weak ptr ==> only the weak ptr decides who deletes the control block!
 * The implicit weak ref. exists only to represent there is still one strong owner alive.
 * Remove the implicit weak ref when no strong owners left.
 */

#include <memory>
#include <atomic>

template <typename T>
class WeakPtr;

struct ControlBlock{
    std::atomic<std::size_t> strong_ref_count_;
    std::atomic<std::size_t> weak_ref_count_;

    ControlBlock() : strong_ref_count_(1), weak_ref_count_(1) {}
};

template <typename T>
class SharedPtr{
private:

    template <typename U>
    friend class WeakPtr;

    ControlBlock* control_block_;

    void release(){

        if(!control_block_){
            return;
        }

        if(control_block_->strong_ref_count_.fetch_sub(1, std::memory_order_acq_rel) == 1){
            delete data_;

            if(control_block_->weak_ref_count_.fetch_sub(1, std::memory_order_acq_rel) == 1){
                delete control_block_;
            }
        }

        data_ = nullptr;
        control_block_ = nullptr;
    }

public:

    SharedPtr() : data_(nullptr), control_block_(nullptr) {};

    explicit SharedPtr(T* data) 
        : data_(data), 
        control_block_(data ? new ControlBlock : nullptr) {};

    SharedPtr(const SharedPtr& other) 
        : data_(other.data_), 
        control_block_(other.control_block_)
        
    {
        if(control_block_){
            control_block_->strong_ref_count_.fetch_add(1, std::memory_order_relaxed);
        }
    }

    SharedPtr& operator=(const SharedPtr& other){

        if(this == &other){
            return *this;
        }

        release();

        data_ = other.data_;
        control_block_ = other.control_block_;

        if(control_block_){
            control_block_->strong_ref_count_.fetch_add(1, std::memory_order_relaxed);
        }

        return *this;
    }

    SharedPtr(SharedPtr&& other) noexcept 
        : data_(other.data_), 
        control_block_(other.control_block_) 
    {
            other.data_ = nullptr;
            other.control_block_ = nullptr;
    }

    SharedPtr& operator=(SharedPtr&& other) noexcept {

        if(this == &other){
            return *this;
        }

        release();

        data_ = other.data_;
        control_block_ = other.control_block_;

        other.data_ = nullptr;
        other.control_block_ = nullptr;

        return *this;
    }

    ~SharedPtr(){
        release();
    }

    T& operator*() const{
        return *data_;
    }

    T* operator->() const{
        return data_;
    }

    T* get() const{
        return data_;
    }

    std::size_t get_count() const{
        
        if(!control_block_){
            return 0;
        }

        return control_block_->strong_ref_count_.load(std::memory_order_relaxed);
    }

    explicit operator bool() const {
        return data_ != nullptr;
    }
};

template <typename T>
class WeakPtr{
private:
    T* data_;
    ControlBlock* control_block_;

    void release(){

        if(!control_block_){
            return;
        }

        if(control_block_->weak_ref_count_.fetch_sub(1, std::memory_order_acq_rel) == 1){
            delete control_block_;
        }

        data_ = nullptr;
        control_block_ = nullptr;
    }

public:
    WeakPtr() : data_(nullptr), control_block_(nullptr) {}

    WeakPtr(const SharedPtr<T>& other) : data_(other.data_), control_block_(other.control_block_){
        if(control_block_){
            control_block_->weak_ref_count_.fetch_add(1, std::memory_order_relaxed);
        }
    }

    WeakPtr(const WeakPtr& other) : data_(other.data_), control_block_(other.control_block_){
        if(control_block_){
            control_block_->weak_ref_count_.fetch_add(1, std::memory_order_relaxed);
        }
    }
    
    WeakPtr& operator=(const WeakPtr& other){

        if(this == &other){
            return *this;
        }

        release();

        data_ = other.data_;
        control_block_ = other.control_block_;

        if(control_block_){
            control_block_->weak_ref_count_.fetch_add(1, std::memory_order_relaxed);
        }

        return *this;
    }

    WeakPtr(WeakPtr&& other) noexcept : data_(other.data_), control_block_(other.control_block_) {
        other.data_ = nullptr;
        other.control_block_ = nullptr;
    }

    WeakPtr& operator=(WeakPtr&& other) noexcept {

        if(this == &other){
            return *this;
        }

        release();

        data_ = other.data_;
        control_block_ = other.control_block_;

        other.data_ = nullptr;
        other.control_block_ = nullptr;

        return *this;
    }

    ~WeakPtr() {
        release();
    }

    bool expired() const{

        if(!control_block_){
            return true;
        } else if(control_block_->strong_ref_count_.load(std::memory_order_relaxed) == 0){
            return true;
        } else{
            return false;
        }
    }

    SharedPtr<T> lock() const{

        if (!control_block_) {
        return SharedPtr<T>();
        }

        std::size_t curr_strong_count = control_block_->strong_ref_count_.load(std::memory_order_relaxed); 
        while(curr_strong_count > 0){
            if(control_block_->strong_ref_count_.compare_exchange_weak(curr_strong_count, 
                                                                       curr_strong_count+1, 
                                                                       std::memory_order_acquire,
                                                                       std::memory_order_relaxed)){
                SharedPtr<T> result;
                result.data_ = data_;
                result.control_block_ = control_block_;

                return result;
            }
        }

        return SharedPtr<T>();
    }
};
