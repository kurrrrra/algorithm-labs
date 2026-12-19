#pragma once

#include <cassert> //assert
#include <cstddef> //std::size_t, std::max_align_t
#include <cstdlib> //malloc, free
#include <limits>  //std::numeric_limits
#include <new>     //placement new
#include <stdexcept>
#include <utility> //std::swap, std::move_if_noexcept 

template<typename T>
class Array final {
    //malloc подходит для обычных типов, но не для повышенного выравнивания
    static_assert(alignof(T) <= alignof(std::max_align_t), "This array does not support types with increased alignment :(");

public:
    class Iterator {
    public:
        Iterator(Array& array, int index, int step)
            : array_(array), index_(index), step_(step) {}
        
        //Получает значение массива в текущей позиции итератора
        const T& get() const {
            assert(isValid());
            return array_[index_];
        }

        //Устанавливает значение в текущей позиции итератора
        void set(const T& value) {
            assert(isValid());
            array_[index_] = value;
        }
        
        //Перемещает текущую позицию итератора на следующий элемент
        void next() {
            assert(hasNext());
            index_ += step_;
        }

        //Возвращает true, если итератор может перейти к следующему элементу, или false в противном случае
        bool hasNext() const {
            if (!isValid()) {
                return false;
            }
            const int nextIndex = index_ + step_;
            return nextIndex >= 0 && nextIndex < array_.size_;
        }

        //Разыменование
        T& operator*() const {
            assert(isValid());
            return array_[index_];
        }

        //Префиксный ++
        Iterator& operator++() {
            assert(isValid());
            index_ += step_;
            return *this;
        }

        //Постфиксный ++
        Iterator operator++(int) {
            Iterator previous = *this;
            ++(*this);
            return previous;
        }

        bool operator==(const Iterator& other) const {
            return &array_ == &other.array_
                && index_ == other.index_ && step_ == other.step_;
        }

        bool operator!=(const Iterator& other) const {
            return !(*this == other);
        }

    private:
        //Проверка
        bool isValid() const {
            return index_ >= 0 && index_ < array_.size_;
        }
        Array& array_;
        int index_;
        int step_; //+1 вперёд, -1 назад
    };

    class ConstIterator {
    public:
        ConstIterator(const Array& array, int index, int step)
            : array_(array), index_(index), step_(step) {}

        //Получает значение массива в текущей позиции итератора
        const T& get() const {
            assert(isValid());
            return array_[index_];
        }
        //Перемещает текущую позицию итератора на следующий элемент
        void next() {
            assert(hasNext());
            index_ += step_;
        }
        //Возвращает true, если итератор может перейти к следующему элементу, или false в противном случае
        bool hasNext() const {
            if (!isValid()) {
                return false;
            }
            const int nextIndex = index_ + step_;
            return nextIndex >= 0 && nextIndex < array_.size_;
        }
        
        const T& operator*() const {
            return get();
        }

        ConstIterator& operator++() {
            assert(isValid());
            index_ += step_;
            return *this;
        }

        ConstIterator operator++(int) {
            ConstIterator previous = *this;
            ++(*this);
            return previous;
        }

        bool operator==(const ConstIterator& other) const {
            return &array_ == &other.array_
                && index_ == other.index_ && step_ == other.step_;
        }

        bool operator!=(const ConstIterator& other) const {
            return !(*this == other);
        }

    private:
        //Проверка текущего эллемента
        bool isValid() const {
            return index_ >= 0 && index_ < array_.size_;
        }
        const Array& array_;
        int index_;
        int step_;
    };

    //Возвращает итератор, указывающий на первый элемент массива. При помощи такого итератора массив можно обойти в прямом порядке: от первого элемента до последнего
    Iterator iterator() { return Iterator(*this, 0, 1); }
    ConstIterator iterator() const { return ConstIterator(*this, 0, 1); }
    //Возвращает итератор, указывающий на последний элемент массива. При помощи такого итератора массив можно обойти в обратном порядке: от последнего элемента к первому
    Iterator reverseIterator() { return Iterator(*this, size_ - 1, -1); }
    ConstIterator reverseIterator() const { return ConstIterator(*this, size_ - 1, -1); }

    Iterator begin() { return iterator(); }
    Iterator end() { return Iterator(*this, size_, 1); }
    ConstIterator begin() const { return iterator(); }
    ConstIterator end() const { return ConstIterator(*this, size_, 1); }
    ConstIterator cbegin() const { return begin(); }
    ConstIterator cend() const { return end(); }

    Array() : Array(8) {} //Конструктор по умолчанию

    explicit Array(int capacity)
        : data_(nullptr), size_(0), capacity_(capacity) {
        if (capacity < 0) {
            throw std::invalid_argument("Negative array capacity");
        }
        data_ = allocate(capacity_);
    }

    //Копирование
    Array(const Array& other) : Array(other.capacity_) {
        try {
            for (; size_ < other.size_; ++size_) {
                new (data_ + size_) T(other.data_[size_]);
            }
        } catch (...) {
            //Недостроенные недостойны занимать память
            destroy(data_, size_);
            std::free(data_);
            data_ = nullptr;
            size_ = 0;
            throw;
        }
    }
    
    //Перемещение
    //std::move(a) xvalue
    Array(Array&& other) noexcept
        : data_(other.data_), size_(other.size_), capacity_(other.capacity_) {
        other.data_ = nullptr;
        other.size_ = 0;
        other.capacity_ = 0;
    }

    //lvalue копируется, rvalue -> other
    Array& operator=(Array other) {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        std::swap(capacity_, other.capacity_);
        return *this; //other очистится
    }

    //Деструктор освобождает память, выделенную под хранение элементов
    ~Array() {
        destroy(data_, size_);
        std::free(data_);
    }

    //Вставляет переданное значение в конец массива
    int insert(const T& value) {
        return insert(size_, value);
    }

    //Вставляет переданное значение в в указанную позицию
    int insert(int index, const T& value) {
        assert(index >= 0 && index <= size_);

        //Сохраняем значение (может быть из нашего же массива)
        T saved(value);
        if (size_ == capacity_) {
            grow();
        }

        //Двигаем все вправо (справа налево)
        int emptyInd = size_;
        try {
            for (; emptyInd > index; --emptyInd) {
                new (data_ + emptyInd) T(std::move_if_noexcept(data_[emptyInd - 1]));
                data_[emptyInd - 1].~T();
            }
            new (data_ + index) T(std::move_if_noexcept(saved));
        } catch (...) {
            //Если все сломалось, сохраняем уцелевшее, остальное чистим
            destroy(data_ + emptyInd + 1, size_ - emptyInd);
            size_ = emptyInd;
            throw;
        }
        ++size_;
        return index;
    }

    //Удаляет элемент из указанной позиции массива, сдвигая остальные элементы влево (сдвиги выполняются аналогично insert(), но память при этом не освобождается)
    void remove(int index) {
        assert(index >= 0 && index < size_);
        data_[index].~T();

        //Слева направо
        int emptyInd = index;
        try {
            for (; emptyInd < size_ - 1; ++emptyInd) {
                new (data_ + emptyInd) T(std::move_if_noexcept(data_[emptyInd + 1]));
                data_[emptyInd + 1].~T();
            }
        } catch (...) {
            destroy(data_ + emptyInd + 1, size_ - emptyInd - 1);
            size_ = emptyInd;
            throw;
        }
        --size_;
    }

    //Оператор индексирования позволяет обратиться к элементу массива по индексу для чтения и для записи
    T& operator[](int index) {
        assert(index >= 0 && index < size_);
        return data_[index];
    }

    //Оператор индексирования позволяет обратиться к элементу массива по индексу для чтения
    const T& operator[](int index) const {
        assert(index >= 0 && index < size_);
        return data_[index];
    }

    //Возвращает текущий размер (количество реально существующих в массиве) элементов
    int size() const {
        return size_;
    }

private:
    T* data_;
    int size_;     //Существующие элементы
    int capacity_; //Общая память (на сколько элементов выделена)

    //Выделить сырую память
    static T* allocate(int capacity) {
        if (capacity == 0) {
            return nullptr;
        }
        const auto count = static_cast<std::size_t>(capacity);
        if (count > std::numeric_limits<std::size_t>::max() / sizeof(T)) {
            throw std::bad_alloc();
        }
        T* memory = static_cast<T*>(std::malloc(sizeof(T) * count));
        if (memory == nullptr) {
            throw std::bad_alloc();
        }
        return memory;
    }

    static void destroy(T* data, int count) {
        for (int i = count - 1; i >= 0; --i) {
            data[i].~T();
        }
    }

    //Увеличить буфер
    void grow() {
        if (capacity_ > std::numeric_limits<int>::max() / 2) {
            throw std::length_error("Array capacity is too large");
        }
        const int newCapacity = capacity_ == 0 ? 1 : capacity_ * 2;
        T* newData = allocate(newCapacity);
        int created = 0;
        try {
            for (; created < size_; ++created) {
                new (newData + created) T(std::move_if_noexcept(data_[created]));
            }
        } catch (...) {
            destroy(newData, created);
            std::free(newData);
            throw;
        }

        destroy(data_, size_);
        std::free(data_);
        data_ = newData;
        capacity_ = newCapacity;
    }
};
