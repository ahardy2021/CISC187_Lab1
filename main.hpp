#ifndef LAB_1_MAIN_HPP
#define LAB_1_MAIN_HPP

// Normal arrays you would see during runtime

template<typename T> T      readPos    (size_t idx, T arr[]);
template<typename T> void   insertFirst(size_t len, T arr[], T item);
template<typename T> void   insertLast( size_t len, T arr[], T item);
template<typename T> T      deleteFirst(size_t len, T arr[]);
template<typename T> T      deleteLast( size_t len, T arr[]);
template<typename T> bool   hasItem(    size_t len, T arr[], T item);
template<typename T> size_t countItems( size_t len, T arr[], T item);

// Shims for fixed-length arrays that verify length

template<typename T, size_t len> void   insertFirst(T arr[len], T item);
template<typename T, size_t len> void   insertLast( T arr[len], T item);
template<typename T, size_t len> T      deleteFirst(T arr[len]);
template<typename T, size_t len> T      deleteLast( T arr[len]);
template<typename T, size_t len> bool   hasItem(    T arr[len], T item);
template<typename T, size_t len> size_t countItems( T arr[len], T item);

#endif //LAB_1_MAIN_HPP
