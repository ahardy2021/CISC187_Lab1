A pretext before we begin this: I have been working with .NET IL quite a lot recently, and will sometimes do translations into IL. This is simply to demonstrate how a program might assemble.
1. Assuming you want to create an array of elements of type T with length 100 (because why pick one type when you could pick any?), there are two options that are available in C. Note that I am not assuming any default namespace here.
```cpp
T arr[100] = {1,2,3,4,/* etc. */};
// this is the "safe" way to do this. fixed size means you know when you're going over.
// all un-assigned elements in the array constructor should have their binary contents set to zero, I think? ints should be zero, pointers should be null, etc., i don't know how it works with floats.

/// -------------------
#include<cstdlib>
// must use the above library per C++ documentation
T* arr = std::malloc(sizeof(T) * 100);
// this technique is Very Bad and you should not use it if you value memory security and non-leakage. but, it allows you to resize the array later.
// at the same time, if you want to do that, you should probably just be using vector<T> instead.
// however, this model *is* very useful for the fact it lets us directly understand how an array is stored. i'll be assuming we're using this model in the later questions about how operations work.
```
While googling information for this problem, I stumbled upon documentation for `std::array`. I'll provide an example use of this below.
```cpp
#include<array>
std::array<T, 100> arr;
// for the most part, this is almost the exact same as T[100]. however, the documentation states it "doesn't decay to T* automatically", which helps divert Bad Memory Practice. it also offers methods to directly communicate its length later by retrieving the value of the template parameter N.
```

For the fact that it's probably the most common way to do this, I'll be assuming the use of `T[]` for the rest of this lab.

2. The size of each element in the array is determined by the result of calling `sizeof(T)`, as that's the necessary amount of bytes to store one `T`. Assuming `T` is some pointer type, `sizeof(T)` should give `8` when compiling for an x64 target. 
3. This question asks for the number of steps when looking for one element in 100 elements, but I'll go a bit further and generalize for a generic `N`. For this question, I'll assume we're using `T* arr` for demonstration purposes.
* Reading: While you could argue that this is simply using `T[i]`, that would be an oversimplification of what happens under the hood. Assuming an index `size_t i`, `arr[i]` should translate to `*((size_t)arr + sizeof(T) * i)`. This would require a multiplication operation, an addition operation, and a reference operation, for three total operations. (The cast operation is there for type clarity on C++'s part, and shouldn't actually add additional operations.) Example IL-like assembly for this could be the following:
```dotnet
ldloc.0 // assuming arr is index 0 local variable
ldloc.2 // assuming i is index 2 local variable
ldloc.1 // assuming T is index 1 local variable
call sizeof(type)
mul
add
ref // not an actual IL operation, but considering the frequency with with C/C++ use it, it may be one in the relevant assmebly
```
This gives us a total of seven operations -- more than the initial three I had expected. 
* Search Failure: Assuming that `T` has some defined behavior for `operator==` and that this counts as one operation, and a given `T target`, an example step-by-step search algorithm could look like this:
```cpp
// decls
T[] arr;   // index 0: the array we're wearching 
T target;  // index 1; what we're searching against
size_t N;  // index 2; length of array i.e. 100
size_t i = 0; // index 3; index we found the answer at
// actual logic
for (; i < n; i++) {
	if (arr[i] == target) {
		break;
	}
}
// the reason you would do it like this is to have i as the index you found it at
```
Running the for loop with no hits, you would have executed 101 (condition) + 100 (increment) + 100 (in-loop condition) + 0 (break) statements, for a total of 301. But what about assembly?
```il
ldc.i4    0 // push const 0
stloc.3   // i = 0

br.s      loop_check
// ^^ this is how IL does jumps, i'll be using IL since i'm pretty familiar
loop_body:
// if (arr[i] == target)
ldloc.1 // push target
ldloc.3 // push i
ldloc.0 // push arr
// stack: target, i, arr
call void[].operator[] // actually 7 operations, as we saw above!
// i will assume we copy pasted the above code instead
// and yes this is how you would do it in C#, the first argument is on top.
// stack: target, arr[i]
call T.operator== // assume this as 1 operation (ceq)
// stack: bool
// break
brtrue.s loop_end // only run once, if at all! but it won't be
loop_next:
ldloc.3  // push i
ldc.i4   1
add      // stack: i+1
// this is inefficient but we will make up the instruction we lost shortly
stloc.3 // store as i
loop_check:
// i < n
ldloc.3 // stack: i
ldloc.2 // stack: i, N
blt     loop_body
// make up lost instruction with conditional jump
// this jumps if and only if the second element on stack is less than the first element
loop_end:
// program continues
```
Assuming that `loop_body` runs 100 times, `loop_next` should run 100 times, and `loop_check` should run 101 times.
There are 8 instructions in `loop_body`, 4 instructions in `loop_next`, and 3 instructions in `loop_body`. We can quickly get the number of total instructions executed by taking the diagonal of the product of two matrices.
$$\left(\matrix{100 \\ 100 \\ 101}\right)\times\left(\matrix{8 & 4 & 3}\right)=\left(\matrix{800 & 400 & 300 \\ 800 & 400 & 300 \\ 808 & 404 & 303}\right)$$
$800 + 404 + 303 = 1503$ total instructions. Wow, that's not great, huh? Fortunately, the entire array (and probably also the local variables) should have been able to sit in L1 cache while the loop was running, so your program shouldn't have taken much time at all due to strong cache hits.

* Insertion at the beginning of the array. There are two ways to take this, the other of which I will address if I get time.
The first one is assignment. Fairly straightforwards -- `arr[0] = v`. Except this turns into  `*(T*)arr = v`, for a `call`, `ref`, and `set*` group of three operations after compiler optimizes for multiply by zero, ignoring what you'd need to push onto the stack (2 more items, for 5 total operations). The casts are, once again, essentially free, since we're only coercing the data to a different view.

For insertion, this is a terrible disaster. We now need to bump everything backwards by one space! Fortunately, we've got for loops to do it, but it'll require us to keep close track of assembly instructions.
```cpp
T[] arr;
T item;
size_t length = 100;
// overwrites i[99]
for (
	size_t i = length - 2; // 2 C++/4 ASM instructions
	i > 0; // 1 C++/4 ASM instructions; runs length-1 times
	i-- // 1 C++/3 ASM instructions; runs length - 2 times...
) { 
	arr[i] // 1 C++/6 ASM instructions to get address, 1 for write = 7 total
	= arr[i-1]; // 2 C++/7 ASM instructions to get address, 1 for read = 8 total
	// 3 C++/15 ASM total in body
}
// C++ total = 2 + 99 + 98 + 196 = 395 instructions. not terrible, i guess.
// ASM total = 4 + 396 + 294 + (15 * 98 = 1470) = 2164 ASM instructions. yikes...
arr[0] = item;
// C++ total = 2 (index write)
// ASM total = 3 if optimized to *arr = item (push push write)
// for a grand total of 397 / 2164 C++/ASM instructions.
```

* Insertion at the end of the array.
Assignment for this becomes `arr[n-1] = v`, which appears as three operations, but spirals into `*(T*)((size_t) arr + sizeof(T) * (n - 1))`, which has `add`, `sub`/`deinc`, `mul`, `call sizeof(Type)`, and `set*`, for 5 definite instructions (with stack manip adding at least three or four more; three if the compiler uses `deinc` for `n-1`, four if it uses `sub`). This becomes a full 8 or 9 instructions!

For insertion, we simply overwrite as usual, or if we want to bump things forwards, would take similar numbers of C++ instructions as before. Code snippet below:
```cpp
T[] arr;
T item;
size_t length = 100;
// ...
size_t end_i = length-1; 
for (
	size_t i = 0; // 
	i < end_i; // saves 2 asm intructions by using local var
	i++
) {
	arr[i] = arr[i+1]; // body is same length
}
arr[end_i] = item; // takes 5 more ASM instructions than before.
```

* Deletion at the beginning of the array.
If we want to bump forwards, or not bump, we only need write a buffer to `arr[0]`, which takes 3 C++/8 ASM instructions (reducible further by using templates), as explained below

Assuming we're trying to maintain the positions of all other elements, this isn't too bad. While this would normally be somewhat difficult, we can actually abuse array defaults for this one, and recycle our above code!
```cpp
/*
in here will be our code for inserting at the end of an array and bumping backwards. see above for instruction counts.
we will be ignoring the last line and doing the following instead.
*/
T* nullBytes = malloc(sizeof(T)); // 3 C++ / 4 ASM instructions, 1 of which is extremely slow (it's the malloc call to nobody's surprise)
arr[0] = (T) *nullBytes; // 2 C++ / 10 ASM instrutions
// yes i'm casting a buffer to a type. this is how you write zeroes, trust me i googled it (don't trust me at all i spent 10 seconds looking this up)
// this could be done without the intermediary, saving 2 C++ and ASM instructions, but i avoided it here for clarity. your compiler should save those two, so i'll count them off for a total of 3/8 instructions
// this adds a total of only 1 ASM instruction over insertion, but is significantly slowed down by needing to call malloc() to create empty bytes.
// the reason this is set up the way it is, is to prevent any issues in case you use raw structs; if we knew the data width ahead of time, we could avoid much of this by static-allocating on stack (or even replacing using const at compile time) instead of heap.
// we could instead get around this by using template functions: a signature like
void deleteFront<T>(T* arr);
// would let us make compile-time constants, saving us from making 1 C++/all ~200 ASM calls to sizeof(T), as well as letting us statically allocate the following
T[] buf;
// which should only contain null bytes while potentially avoiding a costly malloc call.
```
* Deletion at the end of an array.
Again, similar to above, but copied from inserting at front and bumping forwards. We take two more C++/7 more ASM instructions due to needing to index to the end of the array first, but the rest should look the same.

What problem was this? Oh, it was all problem 3. Might have gone a little overboard, oh well.
Edit: I decided to write code for all of these, and I'm pretty glad I did! Was a nice exercise in memory management.
4. Looks like we're trying to implement the `count` function! Nice, that'll be a great refresher. I'll just write a snippet and walk through it with comments below.
Wait, we have to count steps? Ah well, could be worse.
```cpp
size_t count<T>(T* arr, T item, size_t length) {
	// arrays haze size_t length, and this should be the same type as the length...
	// trust me this makes sense in my head ot not use int
	// dev should supply length
	
	size_t out = 0;
	// stloc.0
	for (
		size_t i = 0; // 1 C++/2 ASM (+1 jump)
		i < length; // 1 C++ / 4 ASM (+1 jump) x 101
		i++ // 1 C++ / 3 ASM x100
	) {
		if (arr[i] == item) // 1 C++ / 9 ASM +1
			out++; // 1 C++ / 3 -1 ASM x out
	}
	return out;// 1 C++ / 2 ASM
}
```
That's 1610 + out \* 2 Assembly instructions, or 304 + out C++ instructions.

5. Finding the memory address of an array is surprisingly easy in C++; getting that to something that is *not* an address is slightly more of a challenge. I didn't find an easy way to do it, but I was still able to treat addresses like elements of `size_t`. I somewhat suspect I could coerce C++ into letting me cast an address to one using dereferencing through `void*` to `size_t`, but given it's also possible to use `printf` to output memory, it would make sense that you could instead interpret the memory address by writing the pointer to an output stream and reading the input from there after flushing it.
