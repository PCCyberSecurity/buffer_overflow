# Buffer Overflow - Smashing the Stack

> © 2026 Ray Pulsipher. Licensed under the [MIT License](LICENSE).
>
> _This document was written by the author with AI assistance (text editing and diagram generation). All content has been reviewed by the author._

> [!TIP]
> **Watch the live demo:** [Buffer Overflow - Smashing the Stack (YouTube)](https://youtu.be/AfkKiJfjPP8)

> [!WARNING]
> **For education and authorized use only.** These techniques are meant to teach you how buffer overflows work so you can write safer code and defend against them. Only run these exercises on a machine you own or have explicit, written permission to test. Using them against systems you do not own is illegal and unethical. Do this on a throwaway install or virtual machine, not a production system.

> [!NOTE]
> **Who this is for and what you need.** This lesson is aimed at anyone comfortable with the basics of C (variables, functions, arrays) and a Linux terminal. No prior security experience is required. You'll need a Linux machine (we use Linux Mint) with administrative (`sudo`) access, plus `gcc` and the tools we install along the way. A virtual machine is strongly recommended.

## Contents

- [What is a buffer overflow?](#what-is-a-buffer-overflow)
- [What is the cause of a buffer overflow?](#what-is-the-cause-of-a-buffer-overflow-improper-validation-and-sanitization)
- [What is a string?](#what-is-a-string)
- [What is NULL?](#what-is-null)
- [International Computers - Unicode vs ASCII](#international-computers---unicode-vs-ascii)
- [Strings in C](#strings-in-c)
- [The Stack](#the-stack)
- [Little Endian](#little-endian)
- [Prepping The Computer](#prepping-the-computer)
- [Compiling The Code](#compiling-the-code)
- [Taking Over...](#taking-over)
- [What Now?](#what-now)
- [Conclusion](#conclusion)
- [Further Reading and Watching](#further-reading-and-watching)

This is a demonstration to explain what a buffer overflow is, how it can be triggered, and why it is such a big deal when it does happen. This will include context and code samples to give you first hand experience. 

We will use the C programming language for these examples. Note that C and C++ are both susceptible to these attacks. To save typing, I will generally just say C, but I do mean both C and C++ throughout this lesson. C++ does have alternate string objects, so it is entirely possible to write code in C++ that is safe from buffer overflows and many people do!

C is modeled after how the computer actually works - hence it being generally closer to the hardware and more performant, but also potentially more dangerous.

Our goal is not to discourage C/C++ usage, but to train to use it properly. Security issues abound in every language and switching languages can help with certain classes of bugs, but you are just as susceptible to other bugs.

## What is a buffer overflow?
<img align="right" hspace="10" vspace="8" src="images/milk_overflow.svg" alt="A milk jug labeled input pours Christopher into a cup labeled first_name[7]. Christo fits; the overflow spills into the next cup, last_name[7], turning Smith into pher. A memory band above shows both 7-byte buffers side by side." width="300">

A buffer is just a chunk of memory. Think a "cup" of memory that is sized to hold something. When you pour too much data into a small cup it overflows. The milk jug being too big for a dixie cup is a perfect example. We also end up with the memory next to the cup being the next cup (e.g. we put 2 cups next to each other - too much milk spills into the next cup).

Strings in C are a common culprit of buffer overflows. It is entirely possible to write secure C code, but it is also easy to write insecure code by accident.

When a buffer overflow happens, it might not be visible (it overflowed but didn't hurt anything), or it might crash your app (annoying, now I have to start over), or if someone is clever, they can feed it their own code and run an RCE (Remote Code Execution exploit!). Often a hacker will look to see if the app crashes to give them a clue that they could feed it their own code.

<br clear="right">

## What is the cause of a buffer overflow? Improper Validation and Sanitization!

Many people blame C for being the cause of buffer overflows. There is a group of people who are calling for abandoning C/C++ in favor of other "safer" languages. Rust and its group of developers have been quite loud about this recently.

I do agree - we need to train sofware developers better. We make youth take drivers ed and wear seatbelts in an attempt to make a dangerous thing safer. We need more of this in the C world. That has been happening - NASA has safe coding rules and many mission critical systems are written properly and safely in C and C++. More recent versions of C and C++ have adjusted training materials and added warnings/errors if you use bad practices to try and add seatbelts to the language.

I would say that our issue isn't "buffer overflows". Our issue is not validating and santizing input before we use it. Almost ALL security issues trace back to this. Pair that with a buffer overflow, and we make a bad thing worse - but the root of the problem is - look at the cup size before you overfill it. That would fix "buffer overflows".  Rust "fixes" this by changing how the strings are made (and adds automatic validation there), but it doesn't fix the issue of not validating/sanitizing data first!

> Ubuntu replaced C-written coreutils with Rust-written coreutils - with (as of now google "ubuntu rust coreutils security issues") 113 security and logic issues. Our real solution is to do better at not assuming that data that comes in is clean. You can see this with the rust version - it still had logic and validation/sanitation errors and I would bet that most of the issues are improper validation/sanitation of the data.

## What is a string?
A string is the name we give to a list of characters. Computers don't think in words, they think in individual values. So ALL "words" are just a list of characters that we chain together to make a list or array. We pick a spot in memory, and reserve the needed number of spots (we refer to these as bytes - 8 bits).

<img align="left" hspace="10" vspace="8" src="images/string_types.svg" alt="Memory diagram comparing two ways to store Ray in a 7-byte buffer. Length first: byte 1000 holds the length 3, followed by R a y. Null-terminated: R a y followed by a \0 end marker. The remaining bytes are unused in both." width="480">

We record the starting point of the string (the address in memory where it is located) and we record the size of the chunk of memory (how many bytes), and we may also want to record the size of the string itself (e.g. you can fill a dixie cup half way).


When you make a string variable in any language, the compiler figures out the actual address in memory for you (the variable points to the start of the string).  Some languages record the length of the string first, then the string (e.g. 5:Super - the length is just before the string).  Some languages (like C/C++) use a NULL terminated string - where we put a true zero after it (not the 0 on your keyboard, a \0 or NULL character that is different).

In some languages, it ONLY makes the memory the size of the string (e.g. no extra space at the end). This seems more efficient, but if you add a character at the end, you have to find a whole new chunk of memory for the new sized string, then copy things over, then clean up the old memory (release it). This is how Python works, and it makes it safer (always have the right sized memory) but slower (you are always copying memory every time you change a string).

> There are advantages and disadvantages to each method. One of the performance advantages of C/C++ is not needing to find a new empty chunk of memory every time you change a string, but you have to make extra sure you are checking and validating things yourself.

## What is NULL?
<img align="left" hspace="10" vspace="8" src="images/null_vs_zero.svg" alt="Two copies of the name Ray in 7-byte buffers shown as byte boxes with addresses. The first ends with the character 0 (decimal 48), crossed out with a no symbol, so reading continues into garbage bytes. The second ends with NULL \0 (decimal 0), marked with a green check: reading stops there." width="480">

When you type the number 0 on your keyboard, it is actually not Zero - it is the value "48". Google ASCII tables and click one of them to see the whole table. A(Capital) is 65 while a(lower) is 97. 

We use the concept of NULL to mean Nothing (not Zero - that is a real value). It is useful to have a special character that isn't a normal symbol, number, or letter.

Notice in the image, that the ASCII value is below each character - Capital "R" is actually 82.

If we tried to use the zero key (value 48) - then this string would confuse the computer: "The answer is 3000". It would think we were done after the "3". We need the \0: "The answer is 3000\0". It is important that we don't forget to add the \0 NULL character at the end - yet another way we can mess up!

> C++ has had a string class forever that deals with all of this for you (e.g. it mostly eliminates the basic buffer overflow issues). For most basic string operations, I use this and have even converted unsafe old C code to use these and fixed buffer overflow problems. Ultimately I had to also fix the validation/sanitation part too in either case.

<br clear="left">

## International Computers - Unicode vs ASCII
<img align="right" hspace="10" vspace="8" src="images/ascii_slice.svg" alt="A small slice of the ASCII table showing character, decimal, hex and binary: \0 is 0, space is 32, ! is 33, $ is 36, digits 0 1 9 are 48 49 57, @ is 64, A B Z are 65 66 90, and a b z are 97 98 122." width="220">

In America, we have a small alphabet. We started with ASCII Strings (1 byte per character - at one point it was 7 bits per character, 8 bits is extended ASCII). A byte allows up to 256 different values (0-255). This is plenty for our alphabet and numbers and basic symbols with room left over. This is NOT enough room for all the Chinese symbols which number in the 10s of thousands.

Unicode is what we call it when we start allowing multi-byte characters (e.g. 16 bits per character). A 16 bit value can hold up to 65536 (0-65535) values per character.  It still works the same, just bigger. All modern operating systems (Windows, macOS, Linux, etc...) support Unicode and have for decades.

> We will intentionally use just 8 bit characters for our demonstration to make it easier.

Cell phone texting uses emojis - The standards committee included emojis as actual font values so that when Android users sent a smiley to an Apple user, the "font" item would render properly. Unicode has lots of fun images/emojis that you can use.

> When computers had 8K of RAM, it was important to save space anywhere possible - hence using the smallest unit (byte) that you could to store our text. It wasn't a racist choice, it was a practical choice. Old teleprinters used as little as 5 bits per character for this reason. To give you an idea of how little 8K of RAM is, a modern app that just says "Hello World" on the screen is close to 16K in size - so it wouldn't even fit in the whole RAM of an old computer.

> Modern Unicode can even be 32 bits per character. UTF-8 is Unicode stored one byte (8 bits) at a time, but a single character can use up to 4 bytes (32 bits) as needed, using clever encoding.

<br clear="right">


## Strings in C
<img align="left" hspace="10" vspace="8" src="images/string_name.svg" alt="A 7-byte char array first_name holding Ray in bytes 0 to 2, the null terminator \0 in byte 3, and bytes 4 to 6 left unused." width="400">

One of the most common places we end up with buffer overflows is when we create a string. When making a new string (cup for our name), we give it a size - which tells the computer how big the buffer (memory chunk) should be (not how big the actual string is).

> This is a BIG speedup - we can set how much RAM we need at compile time, not try to find a free chunk of RAM later (dynamic memory allocation - or find a free chunk of RAM while the app is running is pretty slow).

A string is any list of characters that isn't used for math (e.g. Name, Zip, Phone Number, Dates, Descriptions.....).  C likes to represent these as a list of characters in memory. We need to grab a chunk of memory and put the characters in.

We also use a NULL (true zero - \0) character which is represented with \0 to end the string. This lets us know how long it really is, not just the chunk of memory reserved for it. We may need to add an extra character to the buffer (e.g. if we want to store 6 characters for the name, we need a buffer of 7 characters to fit the 6 character name AND the NULL at the end).

We often make the chunk of memory a bit bigger since we don't always know what needs to fit in there later. If we make it too big - we waste memory. If we make it too small, we can't fit what we need in it. If we try to make the memory size an exact fit (like Python) we have to constantly find free chunks of memory and release them which causes more copying and slow ["find a free chunk" algorithms](https://johnnysswlab.com/the-price-of-dynamic-memory-allocation/).

We spend a bit of time trying to figure out a good size (buffer) for our variables (the cup that holds our values).

```c
char first_name[7];  // This would allow a first name of up to 6 characters (last character is the \0 to say we are done).
                     // On a 32-bit build the compiler pads this to a 4-byte (word) boundary, so it actually takes up 8 bytes on the stack.
```

In this scenario - if the user's first name is longer, we would need to make a bigger buffer, or truncate the value (cut off the end that is too big). Failing to do either of these could have us trying to pour too much milk into too small a cup (again - validation is the important part!).

## The Stack
<img align="right" hspace="10" vspace="8" src="images/stack_frame.svg" alt="The 32-bit stack frame of vulnerable_function on gcc -m32. From high to low address: caller's frame, the 4-byte return address, the 4-byte saved ebp, last_name[7] holding Smith, and first_name[7] (the strcpy target) at the bottom. The stack grows down and strcpy writes upward, so overflowing first_name runs up into last_name, then saved ebp, then the return address. A note shows the nevercall address 0x08049186 written little endian as 86 91 04 08, and that the 7-byte buffers are padded to 4-byte alignment." width="720">

The next concept we need to understand is the Stack. When your code jumps to a new function, the system needs to keep track of where things are at so we can jump back later. We also need to keep track of our current work area (often referred to as local variables). Someone came up with the idea of the stack - each function call adds its stuff to the stack, and removes it when it is done.

In memory - it is really just one long line. The address for Slot 0 would be 0x000000000 on the far left (beginning), and it goes as far as we have memory. If we have 8 billion bytes (8 Gig of RAM), the last slot would be 0x1FFFFFFFF. It makes sense to visualize the stack as a vertical thing that grows downward. Most programming languages set aside a specific amount of stack space when the app runs - so if you hear the term stack overflow ([the site](https://stackoverflow.com) is named after that), that is where you run out of that space. Standard stack size on 64 bit Linux is 8 Meg, though this can be tuned if needed (see ulimit command).

Once we realize that we can flow out of our variable, we start to see that we can overwrite the memory of the variable next to it. We can also write over important values in the stack such as the return address (where we go when we are done with this function). This is literally the address of the next line of code to jump to when we are done here.

> Thinking about that.... what if we wrote too much data to a variable and it flowed into this value... could we make the code jump somewhere else on purpose?

## Little Endian

It is important to note that bytes can be placed in different orders in memory. Intel X86 (amd, intel) chips AND ARM chips (mac, android, ios, tablets) generally use little endian layout. This means that you end up writing values backwards. Mostly the compiler and language hide this from you, but when we write bad data on purpose, we will end up swapping the order around for the return address. You can see this in the graphic above. 

CPUs process the smallest byte first when doing math, and early chips read 1 bit at a time and started at the lower end - hence it would read bytes in reverse order. That is still there to preserve compatibility. Again - most language features hide this from you, but when we start monkeying around under the hood, we start seeing what is actually happening when your code runs.

> **Reference:** Intel, "[The 8008](https://www.intel.com/content/www/us/en/history/virtual-vault/articles/the-8008.html)," *Intel Virtual Vault*: the history of Intel's early 8-bit processor, from which today's x86 chips descend.

## Prepping The Computer

We will be using a current Linux Mint computer (22.3 at this time). This should work on any modern Linux, but you may need to adjust some things on your own (e.g. package names that we install might be different). You will need administrative access on this machine to complete these steps (e.g. sudo or su or root account).

### Disable ASLR - Address Space Layout Randomization

To help prevent exactly these kinds of attacks, operating systems can randomize where things get put in memory. We will need to disable this to make it easy for our demonstration

> NOTE - This is a GOOD thing to keep on - don't leave this off forever! I advise you to do this on a separate install in a virtual machine and not your main desktop.

```
sudo sysctl -w kernel.randomize_va_space=0
```

To turn this BACK on when done - reboot or set it back to 2 like so:
```
sudo sysctl -w kernel.randomize_va_space=2
```

### Install 32 bit libraries

We will use 32 bit address space. We can tell the compiler we want a 32 bit app instead of a 64 bit app. We will need to install the 32 bit versions of stuff so that we can make the app. As stated before with strings - we use 8 bit characters to make this easier. We will also use 32 bit memory space to make things easier.

> Install the needed packages - This will install the compiler and all the 32 bit versions (e.g. i386 means 32 bit, x64 means 64 bit)

```
sudo apt update
sudo apt install build-essential gcc-multilib g++-multilib libc6-dev-i386 libc6:i386 gdb binutils
```

## Compiling The Code

Save this code as myapp.c somewhere you can find it (Your desktop?).

```c
// To compile this - look at compile.sh
// or manually: gcc -m32 -g -O0  -no-pie  -fno-stack-protector -z execstack -o myapp myapp.c

// Need to pull in other peoples code so we don't have to write everything.

// Standard I/O (Input/Output) - gives us things like print to screen and read keys
#include <stdio.h>
// String functions - lets us copy strings (strcpy)
#include <string.h>


// A function that should NEVER get called. We add the __attribute__((used)) so that the
// compiler won't notice it isn't used and remove it.
__attribute__((used)) void nevercall() {
    printf("You should NEVER see this! - It isn't called from anywhere!\n");
}


// This function doesn't check to see if the cup is big enough for the jug of milk
void vulnerable_function(char *new_first_name) {
    // Some variables (cups) where we can store stuff. These get put on the stack.
    char last_name[7] = "Smith";
    char first_name[7];

    // Copy the first name passed in (the milk jug) into the first_name variable (the dixie cup)
    strcpy(first_name, new_first_name);

    // Show some cheat information - this helps us see what we just did.
    printf("First Name: %s\n", first_name);
    printf("Last Name: %s\n", last_name);

    // The return address (jump back to where we came from)
    void *ret_address = __builtin_return_address(0);
    printf("Return Address: %p\n", ret_address);

    // At this point we are all done - the system will auto jump back to the return address
}

// All C/C++ apps start in the main function (or WinMain in Windows GUI apps)
int main(int argc, char **argv) {
    if (argc > 1) {
        // If the user passed in a parameter (e.g. myapp param1) then call the function and copy it into the first name
        vulnerable_function(argv[1]);
    }
    // App is finished, return 0 to show we finished without error (that we know of).
    printf("Done!\n\n");
    return 0;
}
```

From the terminal, you should be able to see this code there (e.g. if on your desktop: cd ~/Desktop )

```
ls     (looking for myapp.c)
# Compiling Code with GCC
gcc -m32 -g -O0  -no-pie  -fno-stack-protector -z execstack -o myapp myapp.c
ls     (looking for myapp.c and myapp)
```

> [!NOTE]
> **What those compile flags do.** Modern compilers add several "seatbelts" that would normally stop this exact attack. We turn them off so we can see the raw mechanism:
> - `-m32` - build a 32 bit app (so we get 4-byte addresses, matching the diagrams).
> - `-g` - include debug info (helps tools like gdb/objdump).
> - `-O0` - no optimization, so the stack layout is simple and predictable.
> - `-no-pie` - load the app at a fixed address, so `nevercall` is always at the same spot (easier to target).
> - `-fno-stack-protector` - disable the "stack canary," a guard value the compiler normally places before the return address to detect overflows and abort. With it on, this demo would just crash instead of jumping.
> - `-z execstack` - allow code to run from the stack (needed only for the more advanced "inject your own code" idea near the end).
>
> In real code you want these protections **on**. They don't fix the root cause (unvalidated input), but they make a bug much harder to exploit.

At this point, you should have the app (myapp) and should be able to run it:
```
./myapp   (should show "Done!")
./myapp Ray  (should show Ray Smith, Return Address ???? Done!)
```

<p align="center">
  <img src="images/myapp_ray.png" alt="Shows normal output for myapp" width="720">
  <br>
  <sub><i>Normal Output - no buffer overflow - what you type as the parameter (Ray) is what shows under First Name</i></sub>
</p>

The code has one variable for the first name, and we pour the new first name (what we get from the command line) into the first name cup. We don't check how big it is.

Next, we want to send too much info. We will use a long run of the letter `A` on purpose. `A` is a printable, easy-to-type character with a known value (`0x41`), so when we look at memory it stands out as an obvious, repeating pattern (`41 41 41 ...`) - we can instantly tell "that's my data, and it reached this far." Feeding one character at a time also lets us count: by adding one `A` at a time and watching when the Return Address changes, we learn *exactly* how many bytes it takes to walk from `first_name` up to the return address. (For finding large offsets, people often use a non-repeating pattern like `0123456789...` so each position is unique, but for this small buffer a growing line of `A`s is simplest.)

Note that in the C code, we only reserved 7 bytes for first name and 7 bytes for last name. This means we can store 6 characters and the \0 (NULL) character. Any more than this and we flow out of the "cup" and into the next thing in memory.

```
./myapp RayAAAAAA  (This should overwrite the "Smith" value - we overflowed into the next variable)
./myapp RayAAAAAAA  (Adding another A - notice we overwrite more of the last name)
```
<p align="center">
  <img src="images/myapp_ray_overflow_last_name.png" alt="Adding enough A's at the end you can see it flows into the next variable" width="720">
  <br>
  <sub><i>Overflow - The first name is too long (longer than 7 bytes) so it flows into the last name variable. Notice that the length is 9 bytes, but only flows 2 characters into the last name.</i></sub>
</p>

How many values do we need to write before we run over the top of the next variable after last_name? In this case, you will know when the "return address" changes. The compiler knows we are a 32 bit CPU (we told it we were) so it tries to align things to 32 bit boundaries. CPUs access memory faster when we align with those boundaries (it's 64 bit boundaries on a 64 bit CPU). That means you may end up with some extra padding between variables - hence why you might need more data than should fit in the 2 cups - there may be extra space between them.

> The point of this exercise is to keep sending more info and observing how it reacts. Notice at some point the Return Address starts to change...

## Taking Over...

The first part shows a buffer overflow happening. It is relatively harmless in this case as long as it doesn't flow into something important (it isn't harmless, it just doesn't crash our app.... yet....). The second example, we add more "A"s to fill up the next item on purpose. If we are clever, we can write over the jump address and make the code go somewhere it isn't supposed to.

Let's figure out a new place to jump to and run code that isn't supposed to run at all.

### Objdump - Assembly Code

We can look at the actual assembly code (computer code) produced. From this, we can grab any address we want and put it in the "return" address to get our code to jump there instead.

```
# Show the whole listing (All code)
objdump -d myapp
# Just show the address of nevercall by filtering everything out that doesn't match with grep
objdump -d myapp | grep nevercall
```
<p align="center">
  <img src="images/objdump_nevercall.png" alt="Use objdump to find the address of the nevercall function" width="720">
  <br>
  <sub><i>Use objdump to show the machine code (assembly) and the addresses for everything. The pipe to grep filters out anything that doesn't match. Try it both ways.</i></sub>
</p>

My "nevercall" function ended up at 08049186 - This is the "Hexadecimal" address of that function. You will need to run objdump yourself and get YOUR address. Remember it!

### Little Endian Again

Remember little endian? We will need to put our new return address in backwards because of little endian. If we do it right, it will print properly forward when we run our app, but we need to put it in backwards.

> My address for the nevercall function is 08049186, so I will write it as: 86910408
> Notice how the 2 digit pairs stay together, but you reverse the order of the pairs.

<p align="center">
  <img vspace="8" src="images/little_endian.svg" alt="The address 0x08049186 split into byte pairs 08 04 91 86, then reversed to 86 91 04 08 as stored in memory. Each 2-digit pair stays together; only the order of the pairs flips." width="520">
</p>

### Bash terminal encoding...

We need a way to write these values in the terminal so that they go in properly as the values we want, not as the "font" character. We can use the \x to indicate that we are passing hex values (which we are), but we need to add a `$''` around the values so that they are translated correctly (each language has its version of this). Without the `$''` in bash, the \x?? characters get passed in without translating them.

This will print "Encode This!"  - The hex value 20 is the space character, so \x20 will show a space.
```
# Doesn't translate the hex values (space - still shows as "\x20")
echo Encode\x20This!
# Does translate the hex values (space - now shows a " ")
echo $'Encode\x20This!'
```

<p align="center">
  <img src="images/bash_encoding.png" alt="Terminal output: echo Encode\x20This! prints Encodex20This!, while echo $'Encode\x20This!' prints Encode This!" width="720">
  <br>
  <sub><i>Without <code>$''</code> the hex isn't translated; with it, <code>\x20</code> becomes a space.</i></sub>
</p>

We want to print our return address to the screen properly.
```
echo $'\x86\x91\x04\x08'
```
This should show a couple "?" characters. This is good in this case (there are no font images for these values).
<p align="center">
  <img src="images/bash_encoding_return_address.png" alt="Terminal running echo with the return address bytes \x86\x91\x04\x08, which print as unprintable ?? characters." width="720">
  <br>
  <sub><i>Without <code>$''</code> the hex isn't translated; with it, you see the ?? characters (these are characters without a proper font image)</i></sub>
</p>


### Sending The Return Address

Now that we can send our return address (substitute yours here if objdump gave you a different address for your nevercall function), we need to combine it with our other information. We will just wrap the whole thing with the $'' to make bash convert our \x?? values into the real numbers.

```
./myapp $'RayAAAA\x86\x91\x04\x08'
```


This should show the first name with Ray - followed by a few A's then the ?? values. We now just add an A (push the up arrow key to re-type the previous command) each time and run the same command again. Once we have added enough A's to overflow the first name, last name, then into the return address (you should start seeing the return address change), then we will end up with the message being printed "You should NEVER see this!......".  When you see that, you know that you properly overflowed the buffers and put the proper address of that function into the return address.

<p align="center">
  <img src="images/myapp_success.png" alt="Terminal myapp with enough A's and the return address bytes \x86\x91\x04\x08, runs the nevercall function" width="720">
  <br>
  <sub><i>Success - If you see this, you ran the function that was never called - you made the app jump to code you wanted to run.</i></sub>
</p>

> [!NOTE]
> **The "Segmentation fault (core dumped)" message is expected - that's not you doing something wrong.** We smashed the stack to redirect execution into `nevercall`. Once `nevercall` finishes, the program tries to "return" using the garbage we left behind on the broken stack, so it jumps somewhere invalid and the operating system kills it. A segmentation fault (or "segfault") is the OS stopping a program that tried to touch memory it isn't allowed to. Seeing the "You should NEVER see this!" line *before* the crash is the proof that your overflow worked.

## What Now?

At this point, you were able to trick the app into running code it should never have run. Had this code been the "login" code, you may have been able to login without typing a username and password. Tricking the app into doing what you want instead of what it was made to do is where it can get scary.

### The simple solution

To fix this, we could add code to check the 2 buffers (e.g. look at the milk jug) and only copy what would fit. There is even another string function that does this (strncpy) that we encourage you to use instead (some compilers will give you a warning if you use strcpy). Essentially - we need to check our incoming data for length and for dangerous characters. Knowing this should be a name, we might disallow characters that can't be rendered in a font (e.g. printable characters only).

If you look at the Rust coreutils - you will find that they don't have a buffer overflow problem, but they still have a validation/sanitation problem (e.g. they don't double check everything and end up making assumptions).

### RCE - Remote Code Execution

If you are super clever - you can put your own code into the buffer and get it to jump to your own location where it runs your own code. The strcpy function stops when it hits a NULL (\0 or \x00) value since that is what we use to say we have hit the end of the current string. There are other functions like memcpy that don't stop at a NULL. If you happen to use that function in your code, you could potentially include real code in your input and trick it into running your supplied code. This is an RCE exploit. This would be more common in something like a web server where the input comes in from the network.

> We use strcpy so sending code would be limited - any \0 value would stop the copy, so you may be able to be clever enough to figure it out, but it would be harder to do a full RCE with this app.

## Conclusion

You just took a buffer overflow from start to finish: you saw how C stores a string, how a single `strcpy` with no size check lets your input spill out of `first_name`, across `last_name` and the saved frame pointer, and right over the return address - and how, with the compiler and OS seatbelts turned off, that let you redirect the program into a function that was never supposed to run.

Step back and notice what *actually* went wrong. The bug was never really "a buffer overflow" - that was just the consequence. The bug was that we trusted input we never measured or cleaned. That is why the fix is boring and universal: **check the size and sanitize the contents of anything that comes from outside your program before you use it.** Safe string functions, bounds checks, and keeping protections like ASLR and stack canaries turned on all make a bug like this far harder to exploit - but none of them remove your responsibility to validate input. Switching languages removes some whole classes of these bugs, which is a real win, but (as the Rust coreutils show) it does not remove the need to validate and sanitize.

If you write C or C++, you can absolutely write it safely. Now you know what the danger actually looks like under the hood - go write code that checks the cup before it pours.

> [!WARNING]
> Keep practicing these skills only on systems you own or are explicitly authorized to test.

## Further Reading and Watching

**Go deeper:**
- **Aleph One, "Smashing the Stack for Fun and Profit," _Phrack_ #49 (1996)** - the classic paper this lesson's subtitle nods to. <http://phrack.org/issues/49/14.html>
- **Computerphile - "Running a Buffer Overflow Attack"** (YouTube) - a short, friendly walkthrough by Dr. Mike Pound.
- **LiveOverflow - Binary Exploitation series** (YouTube) - a modern, hands-on video course: <https://www.youtube.com/@LiveOverflow>

**Practice safely (intentionally vulnerable targets):**
- **exploit.education** (Protostar / Phoenix VMs) - <https://exploit.education/>
- **pwn.college** - a free, structured binary-exploitation course: <https://pwn.college/>

**Write safer C/C++:**
- **OWASP - Buffer Overflow** - <https://owasp.org/www-community/vulnerabilities/Buffer_Overflow>
- **MITRE CWE-121: Stack-based Buffer Overflow** (and CWE-787: Out-of-bounds Write) - <https://cwe.mitre.org/data/definitions/121.html>
- **SEI CERT C Coding Standard** - rules for writing secure C - <https://wiki.sei.cmu.edu/confluence/display/c/SEI+CERT+C+Coding+Standard>
- **Gerard J. Holzmann (NASA/JPL), "The Power of Ten - Rules for Developing Safety-Critical Code," _IEEE Computer_, June 2006** - the safe-C guidelines referenced earlier in this lesson. Rules on the author's site: <http://spinroot.com/p10/>  ·  overview: <https://en.wikipedia.org/wiki/The_Power_of_10:_Rules_for_Developing_Safety-Critical_Code>

