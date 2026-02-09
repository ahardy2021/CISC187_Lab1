#include <cstring>
#include <iostream>

#include "main.hpp"


template<typename T> T readPos(size_t idx, T arr[]) {
    return arr[idx];
}

// Shim for fixed-length arrays
template<typename T, size_t len> void insertFirst(T arr[len], T item) {
    return insertFirst(len, arr, item);
}
// Will always insert at index 0 if possible, bumping other things forwards
template<typename T> void insertFirst(const size_t len, T arr[], T item) {
    // create uninitialized data to compare against
    T nullComp;
    memset(&nullComp, 0, sizeof(T));
    size_t firstEmpty = 0;
    for (; firstEmpty < len; firstEmpty++) {
        if (arr[firstEmpty] == nullComp)
            break;
    }
    if (firstEmpty == len) {
        // delete[] nullComp;
        return;
        // didn't find an index to safely insert at; aborting
    }
    // bump them all forwards by 1 space to push the empty spot to the front
    memmove(
        &(arr[1]),       // bumps them up
        arr,                   // from the start
        firstEmpty * sizeof(T) // the first empty index is also the number of elements we need to copy
    );
    // insert item (yes it took us that long to get here)
    arr[0] = item;
    // avoid memory leaks
    // delete[] nullComp;
}

// Shim for fixed-length arrays
template<typename T, size_t len> void insertLast(T arr[len], T item) {
    return insertLast(len, arr, item);
}
// Will always insert at index len-1 if possible, bumping other things backwards
template<typename T> void insertLast(const size_t len, T arr[], T item) {
    // uninitialized value
    // looks inside
    // initialized to '\0'
    T nullComp;
    memset(&nullComp, 0, sizeof(T));
    if (len == 0) {
        return;
        // explicit case because size_t is unsigned; -1 would integer underflow
    }

    size_t lastEmpty = len - 1;
    for (; lastEmpty > 0; lastEmpty--) {
        if (arr[lastEmpty] == nullComp)
            break;
    }
    if (arr[lastEmpty] != nullComp) {
        // welp. array was full. oops
        return;
    }
    // last_empty is an index where it is empty now
    // we need to copy elements forwards
    memmove(
        &(arr[lastEmpty]),       // align elements with last_empty
        &(arr [lastEmpty + 1]), // from last_empty+1 (not empty)
        (len - lastEmpty - 1) * sizeof(T)  // correctly copies zero elements if last_empty is the last element
    );
    arr[len - 1] = item;
    // delete[] nullComp;
}

// Shim for fixed-length arrays
template<typename T, size_t len> T deleteFirst(T arr[len]) {
    return deleteFirst(len, arr);
}
// To prevent memory leaks, returns the "deleted" item.
// It is *your* responsibility to dispose of it correctly (free() or delete, or neither if appropriate).
// Returns 1 item (the deleted item). REMEMBER: ONLY YOU CAN PREVENT MEMORY LEAKS.
template<typename T> T deleteFirst(const size_t len, T arr[]) {
    T out;
    // const T *mpt = malloc(sizeof(T)); // should contain only empty bytes
    T mpt;
    memset(&mpt, 0, sizeof(T));
    out = mpt;

    if (len == 0) {
        // delete[] mpt;
        return out;
    }

    size_t firstElIdx = 0;
    for (; firstElIdx < len; firstElIdx++) {
        if (arr[firstElIdx] != out) {
            // since out is empty
            break;
        }
    }
    if (firstElIdx == len) {
        // delete[] mpt;
        return out;
        // nothing to delete
    }
    out = arr[firstElIdx];
    memmove(
        &(arr[firstElIdx]),
        &(arr[firstElIdx + 1]),
        (len - firstElIdx - 1) * sizeof(T)
    ); // this entire call was autocompleted. thanks a ton clion

    arr[len - 1] = mpt;

    // delete[] mpt;
    return out;
}

// Shim for fixed-length arrays
template<typename T, size_t len> T deleteLast(T arr[len]) {
    return deleteLast(len, arr);
}
// Unlike other functions, does not "bump" the array.
// Since we are assuming we want to "front load" the array.
// as per deleteFront, it's your job to clean up your memory.
// Returns an array of 1 item (the deleted item)
template<typename T> T deleteLast(const size_t len, T arr[]) {
    T out;
    T mpt;
    memset(&mpt, 0, sizeof(T));
    out = mpt;
    if (len == 0) {
        return out;
    }
    // explicit case to prevent underflows and sanity check

    // traverse backwards on IDX until not null

    size_t idx = len - 1;
    for (; idx > 0; idx--) {
        if (arr[idx] != mpt) break;
        // pushes us out of loop if we found an empty case
    }
    // index may have hit zero, but wouldn't have checked.
    // may as well prevent unnecessary writes to heap
    if (arr[idx] == mpt) {
        // delete[] mpt;
        return out;
        // whoops the array was empty
    }
    out = arr[idx]; // store the value that's being given out
    arr[idx] = mpt;
    // mpt;
    return out;
}

// Shim for fixed-length arrays
template<typename T, size_t len> bool hasItem(T arr[len], const T item) {
    return hasItem(len, arr, item);
}
// Basic linear search
template<typename T> bool hasItem(const size_t len, T arr[], const T item) {
    for (size_t i = 0; i < len; i++) {
        if (arr[i] == item) return true;
    }
    return false;
    // CLion autocomplete did like 50% of this function for me
}

// Shim for fixed-length arrays
template<typename T, size_t len> size_t countItems(T arr[len], const T item) {
    return countItems(len, arr, item);
}
template<typename T> size_t countItems(const size_t len, T arr[], const T item) {
    size_t out = 0;
    for (size_t i = 0; i < len; i++) {
        if (arr[i] == item) {
            out++;
        }
    }
    return out;

    // also 50% of this function
}

int main() {
    constexpr int arr_len = 100;

    int nums[arr_len] = {};
    for (int i = 0; i < arr_len; i++) {
        int adding = i % 5 ? arr_len - i : i;
        // int adding = arr_len - i;
        // because i'm playing fizzbuzz on my compsci homework
        if (i % 3) {
            insertFirst<int, arr_len>(nums, adding);
        } else {
            insertLast<int, arr_len>(nums, adding);
        }
    }
    deleteFirst<int, arr_len>(nums); // removes 2, memsafe because not ptr
    deleteFirst<int, arr_len>(nums); // removes 3, memsafe because not ptr
    deleteLast<int, arr_len>(nums); // removes 1, memsafe because not ptr
    insertFirst<int, arr_len>(nums, 16);
    if (hasItem<int, arr_len>(nums, 3)) {
        printf("Had 3\n");
        // doesn't run, so it's valid
    }
    printf("%llu 16s\n", countItems<int, arr_len>(nums, 16));
    for (int k : nums) {
        printf("%d ", k);
    }
    printf("@%p", nums);
    //
}