# C++ guide for VirtuAlert, AlertWatch, and other C++ projects

This guide is prescriptive, so not all of our existing code fits it yet.

## Levels

1. Syntax, style, and formatting
2. Semantics
3. Architecture
$. Organizing code into files, and build systems

## Syntax, style, and formatting

These rules do not affect compilation or performance, but are intended to
make the code easy to read and uniform. Consistency will also make the
diffs between versions of the code easier to read.

Use the integer types from `stdint.h` whenever possible. e.g., 'uint32_t' in place
of 'unsigned int', 'int64_t' in place of 'long'.

Try to use 'uint8_t' for byte-sized values. But use 'char' if it will save a cast,
e.g. if you're calling a C function that returns a 'char *' and you have to
pass that to another C function.

Use tabs for indentation. The reason is that Backspace always deletes a whole tab,
so in some text editors it's more convenient than using spaces.

However, if you're writing Markdown-formatted documentation, Markdown requires spaces.
Use 4 spaces if you cannot use a tab. Set your text editor to 4 spaces and have it
display whitespace if possible.

If you're trying to align something, use spaces. Alignment is different from indentation.

TODO: Alignment example.

Each line of code should fit into half of a monitor's width, roughly 900 pixels,
or 80 characters. This is so that we can have two windows of code open side-by-side
without wrapping.

If a function declaration or function call has many arguments, it's fine to split
the arguments into individual lines:

    uint32_t some_func_with_a_long_name_and_many_arguments (
	    uint32_t arg1,
		uint32_t arg2,
		uint32_t arg3,
		uint32_t arg4
	) {
	    // Do stuff
	}

Lines are cheap, and this way Git can easily diff when an argument is added, removed,
renamed, or transposed.

The return type, function name, and opening parenthese should be on the same line.
The closing parenthese and opening bracket of the function body should be on the same
line.

If a function has only a few arguments, keep everything through the opening bracket
on the first line:

    uint32_t small_func (uint32_t x) {
	    // Do stuff
	}

Avoid this:

    uint32_t small_func (uint32_t x) 
	{
	    // Do stuff
	}

Always use brackets around control flow statements:

    if (some_boolean) {
	    do_something ();
	}
	
	if (some_boolean) {
	    do_something ();
	}
	else {
	    do_something_else ();
	}

Avoid this:

    if (some_boolean)
	    do_something

Without the brackets, it's easy to change the meaning of the code without
noticing what is inside and what is outside the scope of the if statement.

If a control flow statement gets long, break it into lines the same as a
function call or function definition:

    if (
	    something_very_complicated && very_long &&
		very_difficult_to_read &&
		difficult_to_fit_on_one_line
	) {
	    do_something ();
	}

Use parentheses to disambiguate order-of-operations. GCC will warn about this
if you forget.

    if (a && (b || c)) {
	    uint32_t x = (t + u) * v;
	    do_something (x);
	}

Avoid this:

    if (a && b || c) {
	    uint32_t x = t + u * v;
	    do_something ();
	}

Try not to use `goto`. If you do use it, it should only go forwards. One
acceptable case is to break out of a nested loop:

    for (uint32_t y = 0; y < height; y++) {
	    for (uint32_t x = 0; x < width; x++) {
		    if (some_condition (x, y)) {
			    // Need to escape a nested loop
				goto something;
			}
		}
	}
	
	something:
	// Something

When including headers, group them in order of narrowing scope, like this:

1. Standard C++ headers
2. Linux / Windows system headers
3. Popular third-party software
4. Less popular third-party software
5. Our own headers

Within the groups, put headers in alphabetical order. This is arbitrary,
but keeping it consistent will make the code more readable.

However, if you're writing a class, and the header and source file are both
named after the class, put that header first.

example-class.cpp:

    // Because we're in example-class.cpp
	#include "example-class.h"
	
	// C++ / STL
	#include <unordered_map>
	#include <vector>
	
	// Linux
	#include <epoll.h>
	#include <sys/time.h>
	
	// Qt
	#include <QByteArray>
	#include <QVector>
	
	// Smaller third-party code
	#include <curl/curl.h>
	#include <nlohmann/json.hpp>
	
	// Our own code
	#include "config.h"
	#include "timestamp.h"

When writing headers, use `#pragma once` instead of include guards. It's 
a little simpler and the only versions of GCC or Clang we could ever care about
all support it.

Source (.cpp) files don't need include guards and they don't need `#pragma once`.

Headers should not have `using` statements in them. This is because headers are
copy-pasted directly into code early in the compilation process, so the using
statement will be forced into the source files.

Avoid this:

header-1.h

    #include <string>
	using std::string;
	
	// Functions needed by code.cpp...

header-2.h

    #include "better-string-lib.h"
	using better_strings::string;
	
	// Functions needed by code.cpp...

code.cpp

    #include "header-1.h"
	#include "header-2.h"
	
	// Now I can't tell what kind of string this is.
	const string s;

Using statements should go at the top of source files, right below the 
headers. Headers should use fully-qualified names:

header.h

    ...
	struct Whatever {
	    std::string s;
	};

something.cpp

    #include "header.h"
	
	using namespace std;
	// Or
	using std::string;

Don't use the keywords `register`, `inline`, or `volatile`. They're almost
meaningless and the compiler often ignores them anyway.

Prefer structs over classes if you're making a new data structure and you aren't
sure which member fields need to be private. Structs and classes have the same
semantics in C++, but struct members are public by default, and class members
are private by default:

    struct Something {
		uint32_t x;
	};
	
	// This is the same.
	class Something {
	public:
	    uint32_t x;
	};

Put the public members above the private members.

If there's nothing in a constructor or destructor, remove it. The compiler
will make up one on-the-fly if it needs one:

    // This doesn't need a destructor because all its fields are either
	// POD or the default destructor will destroy them for us.
	
	struct Something {
	    uint32_t y;
		string s;
		vector <uint32_t> v;
	};

If a struct or class *does* have a field that needs to be destroyed,
and copying it would be confusing and bad, use `= delete` to make sure
it cannot be copied:

TODO: Make this spaces so Markdown won't fail.

    struct Something {
        Something ();
        ~Something ();
		
		// Disable the copy constructor, assignment operator, and the
		// new move-semantic versions of them both:
		
		Something (const Something &) = delete;
		Something (const Something &&) = delete;
		
		Something & operator = (const Something &) = delete;
		Something & operator = (const Something &&) = delete;
		
	private:
        weird_c_pointer * some_handle;
    };
    
    ...
    
    // This will error at compile time, saving us from accidentally
    // copying the weird_c_pointer:
    
    Something something_b = something_a;

Use snake_case for variables and functions, PascalCase for class names, and hyphened-names
for file names.

some-interesting-file.cpp

    struct SomeInterestingStruct {
	    SomeOtherStruct some_member_variable;
		
		void some_useful_function ();
	};

Put spaces almost everywhere but not right inside of parentheses:

    uint32_t some_func (uint32_t x, uint32_t & y, uint32_t * z);

Avoid this:

    uint32_t some_func( uint32_t x ,uint32_t &y,uint32_t*z ) ;

Use `auto` to abstract over type names:

	const uint8_t s = 5;
	
	// Because we used 'auto' here, we could change 's' to
	// a wider type like uint32_t without changing these lines.
	
	const auto & s1 = s;
	const auto & s2 = s;

Comments have a space after the slashes. If you need 4 lines or more,
use the `/* */` syntax:

	// One line
	
	// Two lines for long comments
	// that are long
	
	//
	// This can make things stand out a bit
	//
	
	/*
	For 4
	or more
	lines
	just use
	multi-line 
	comment syntax
	*/

Don't use comments as version control. If a big piece of code is not being
called from anywhere and isn't being maintained, don't leave it in and 
don't comment it out - Just delete it. It will still be there in Git history.

## Semantics

pointers

Use the 'const' keyword whenever possible. It does not necessarily make
code faster, but it makes it easier to read and edit.

In some cases, a non-const function can be split into a smaller non-const
function and a const function. This can make the code easier to read and
easier to re-use:

    void Something::mutating_func () {
	    x = 5;
	}
	
	// Before
	void Something::big_non_const_func () {
	    bool b = false;
		if (condition_a ()) {
		    b = true;
		}
		else if (condition_b ()) {
		    b = true;
		}
		
		if (b) {
		    mutating_func ();
		}
	}
	
	// After
	bool Something::const_func () const {
	    if (condition_a ()) {
		    return true;
		}
		else if (condition_b ()) {
			return true;
		}
		
		return false;
	}
	
	void Something::small_non_const_func () {
		const bool b = const_func ();
		
		if (b) {
			mutating_func ();
		}
	}

By splitting big_non_const_func, we were able to make most of the function
const, and the boolean 'b' which previously was mutable.

Const members of a struct can be initialized in the constructor with 
initializer lists:

	struct SomeStruct {
		const uint32_t x;
		uint32_t y;
		
		SomeStruct ();
	};
	
	SomeStruct::SomeStruct ():
		x (5),
		y (6)
	{}
	
	...
	
	SomeStruct s;
	s.y = 0;

This way, x can't be modified accidentally, even without SomeStruct.
The rest of SomeStruct can be mutable.

Use const references to pass around large structures whenever possible.

	void some_func (const std::vector <uint32_t> & v);

This avoids allocating, copying, and then destroying the whole structure.

All data should be either accessible through a single mutable variable,
or many const variables, never both:

    // This is fine, all possible ways to access 's'
	// are const:
	
	{
		const SomeStruct s;
		
		const SomeStruct & s1 = s;
		const SomeStruct & s2 = s;
		const SomeStruct & s3 = s;
	}
	
	// This is fine, s can be mutated but there's no
	// aliases:
	
	{
		SomeStruct s;
		
		s.mutate ();
	}
	
	// This is risky:
	
	{
		SomeStruct s;
		
		const SomeStruct & s1 = s;
		
		s.mutate ();
		
		// s has been mutated, violating the 'const' of
		// s1. This is legal C++, but it's not a good idea.
	}
	
	// This is bad too:
	
	{
		SomeStruct s;
		
		SomeStruct & s1 = s;
		
		s1.mutate ();
		
		// s has been mutated, even though we never touched it.
	}

This principle is called "Aliasing XOR mutability", and it's enforced
by the compiler in Rust. These problems can arise even without multi-threading.
Imitating Rust style can avoid many problems in C++.

Exceptions in C++ are difficult to work with. They aren't always documented well,
so it's easy for third-party code to throw an exception and crash the program
even though we didn't know it could throw anything.

They're useful to crash the program in a controlled way if an error is too
difficult to recover from. Doing this after the program has been running for
hours can be annoying, but it's convenient if the program just launched but
won't be able to make progress. For instance, if a critical config file or key is 
missing and the program will be useless without it:

    const auto secret_key = read_secret_key_file ("secret.key");
	
	if (secret_key.length () != expected_secret_key_length) {
		// We can't do crypto right if the key size is wrong
		// If crypto is critical to our business logic, it might be
		// simpler to just crash the program here than to go any farther.
		
		throw logic_error ("Secret key length is wrong.");
	}

However, exceptions are unnecessary for normal control flow.

	// Avoid this:
	
	uint32_t HashMap::get (uint32_t key) {
		if (contains_key (key)) {
			return private_get (key);
		}
		else {
			// This is a time-bomb
			throw logic_error ("Throwing an exception for control flow");
		}
	}
	
	// Prefer this:
	
	std::optional <uint32_t> HashMap::get (uint32_t key) {
		if (contains_key (key)) {
			return private_get (key);
		}
		else {
			// The caller will have to dereference the optional,
			// and it's obvious from the function signature that
			// the caller must deal with a "None" that isn't any
			// valid 32-bit number. This is equivalent to
			// Option <u32> in Rust, except that Rust's Option is
			// much stronger than std::optional.
			
			return std::optional <uint32_t> ();
		}
	}

## Architecture

Try not to use threads if possible.

The main reason to use a thread is to do CPU-bound work in parallel.

Sometimes threads can be used to treat blocking APIs as though they were
non-blocking, but this is not ideal.

Threads should not be used for timing alone, and threads should not be 
put to sleep with no wakeup condition.

In AlertWatch, there is only the main thread. The main thread runs
an event loop. The qtcurl library adapts libcurl to the Qt event loop
so that curl requests will be non-blocking. The event loop also handles
timers using QTimer.

This is an easy case because nothing in AlertWatch requires significant
CPU time, and there are no hard deadlines for getting work done.

The event loop will put the main thread to sleep and wake it up for 
any of these events:

- A 2-second timer has expired, we need to send a heartbeat if possible
- A 30-second timer has expired, we need to report to the config server
- We got a response back from curl and need to handle it.
- One of our subprocesses (VirtuAlert, the updater script, etc.) exited 
or timed out and we need to check on them.

AlertWatch uses subprocesses instead of threads for tasks such as updating,
because they may take a lot of CPU time and they don't need to share memory
with AlertWatch. If the updater process crashes, it doesn't bring AlertWatch
down with it. Because it's a separate process, the updater could be written
in a different language. Right now it's Bash. But it would be possible to 
do updates inside the AlertWatch process, in a worker thread.

`static` has many meanings, some of them are useful but some are bad:

	// A compile-time constant. This is good, and it should
	// be used to replace #define macros.
	
	static const uint32_t BITS_PER_BYTE = 8;
	static const string CONFIG_FILE ("config.json");
	
	// Avoid #define macros
	
	// #define BITS_PER_BYTE 8
	// #define CONFIG_FILE "config.json"
	
	// A mutable global variable. These are dangerous for a variety of 
	// reasons and should be avoided.
	
	// static uint32_t KERNEL_UPTIME = 0;
	
	struct SomeStruct {
		// Static member functions are just free functions that exist
		// inside a struct or class's namespace. These are good, too.
		
		static uint32_t add (uint32_t a, uint32_t b);
		
		// Static member variables are global mutable state and
		// should be avoided.
		
		// static uint32_t some_struct_uptime;
	};
	
	uint32_t SomeStruct::add (uint32_t a, uint32_t b) {
		// Static variable inside functions are global mutable
		// state and should be avoided.
		
		// static uint32_t num_function_calls = 0;
		
		return a + b;
	}

Global mutable state is bad because it violates 'Mutable XOR aliasing':
A variable that can be written from two places, or written in one place
and read from another at the same time, can cause issues with multi-threading
or just make code difficult to read.

Initializing complex structures as statics can make the code difficult to 
work with, even if it's const:

	struct SomethingComplex {
		SomethingComplex ();
	};
	
	static const SomethingComplex sc;
	
	...
	
	SomethingComplex::SomethingComplex () {
		// Because 'sc' is static, this code has to run before
		// the main () function starts. We can't access any command-line
		// arguments, or take input from anything. If we need to 
		// add a parameter to this constructor, it would have to be
		// rewritten. This static initializations can happen in unpredictable
		// orders, too.
		
		...
	}
	


## Organizing code into files

Prefer small files over large ones. Large files make incremental builds
slower, and they don't benefit amalgamation builds.

Large headers that included by many files are especially bad. Adding an unused
function to a header will recompile all the .cpp files that include that header,
possibly the entire project, even though the function is not called.

It's better to split files apart in almost every case. The amalgamation build
will put them back together without any loss of runtime performance.

If a function or structure is only used in a single .cpp file, you can declare it
in that file instead of a header. Smaller headers will compile faster. However,
if the function or structure needs to be shared in other .cpp files, it should
get its own header and .cpp files, and should not be copy-pasted.


