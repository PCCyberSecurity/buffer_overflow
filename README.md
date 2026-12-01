# Buffer Overflow - Smashing the Stack

This is a demonstration to explain what a buffer overflow is, how it can be triggerd, and why it is such a big deal when it does happen. This will include context and code samples to give you first hand experience. 

We will use the C programming language for these examples. Note that C and C++ are both suseptible to these attacks. To save typing, I will generally just say C, but I do mean both C and C++ throuout this lesson. C++ does have alternate string objects, so it is entirely possibly to write code in C++ that is safe from buffer overflows and many people do!

C is modeled after how the computer actually works - hence it being generally closer to the hardware and more performant, but also potentially more dangerous.

We 

## What is a buffer overflow?
<img align="right" hspace="10" vspace="8" src="images/milk_overflow.svg" alt="A milk jug labeled input pours Christopher into a cup labeled name[8]. Christop fits; the overflow spills into the next cup, role[8], turning user into her. A memory band above shows both variables side by side." width="300">

When you pour too much data into a small cup. The milk jug being too big for a dixie cup is a perfect example. We also end up with the memory next to the cup being the next cup (e.g. we put 2 cups next to each other - too much milk spils into the next cup).

Strings in C are a common culprit of buffer overflows. It is entirely possible to write secure C code, but it is also easy to write insecure code on accident.

<br clear="right">

## What is the cause of a buffer overflow? Improper Validation and Sanitization!

Many people blame C for being the cause of buffer overflows. There is a large group of people who are calling for abandoning C/C++ in favor of other "safer" languages. Rust and its group of developers have been quite loud about this recently.

I do agree - we need to train sofware developers better. We make youth take drivers ed and wear seatbelts in an attempt to make a dangerous thing safer. We need more of this in the C world. That has been happening - NASA has safe coding rules and many mission critical systems are written properly and safely in C and C++. More recent versions of C and C++ have adjusted training materials and added warnings/errors if you use bad practices to try and add seatbelts to the language.

I would say that our issue isn't "buffer overflows". Our issue is not validating and santizing input before we use it. Almost ALL security issues trace back to this. Pair that with a buffer overflow, and we make a bad thing worse - but the root of the problem is - look at the cup size before you overfill it. That would fix "buffer overflows".  Rust "fixes" this by changing how the strings are made, but it doesn't fix the issue of not validate/sanitizing data first! NOTE - Ubuntu replace C written coreutils for Rust written coreutils - with (as of now google "ubuntu rust coreutils security issues") 113 security and logic issues. Our real solution is to do better at not assuming that data that comes in is clean as you can see with the rust version - it still had logic and validation/sanitation errors.

## What is a string?
A string is the name we give to a list of characters. Comptuers don't think in words, they think in individual values. So ALL "words" are just a list of characters that we  chain together to make a list or array. We pick a spot in memory, and reserve the needed number of spots (we refer to these as bytes - 8 bits).

<img align="left" hspace="10" vspace="8" src="images/string_types.svg" alt="Memory diagram comparing two ways to store Super. Length first: byte 1000 holds the length 5, followed by S u p e r. Null-terminated: S u p e r followed by a \0 end marker. The remaining bytes are unused in both." width="480">

We record the starting point of the string (the address in memory where it is located) and we record the size of the chunk of memory (how many bytes), and we may also want to record the size of the string itself (e.g. you can fill a dixie cup half way).


When you make a string variable in any language, the compilier figures out the actual address in memory for you (the variable points to the start of the string).  Some languages record the length of the string first, then the string (e.g. 5:Super - the length is just before the string).  Some languages (like c/c++) use a NULL terminated string - where we put a true zero after it (not the 0 on your keyboard, a \0 or NULL character that is different).

In some languages, it ONLY makes the memory the size of the string (e.g. no extra space at the end). This seems more efficient, but if you add a character at the end, you have to find a whole new chunk of memory for the new sized string, then copy things over, then clean up the old memory (release it). This is how Python works, and it makes it safer (always have the right sized memory) but slower (you are always copying memory every time you change a string). Just note - there are advantages and disadvantages to each method.

## What is NULL?
<img align="left" hspace="10" vspace="8" src="images/null_vs_zero.svg" alt="Two copies of I am a string in byte boxes with addresses. The first ends with the character 0 (decimal 48), crossed out with a no symbol, so reading continues into garbage bytes. The second ends with NULL \0 (decimal 0), marked with a green check: reading stops there." width="480">

When you type the number 0 on your keyboard, it is actually not Zero - it is the value "48". Google ascii tables and click one of them to see the whole table. A(Capital) is 65 while a(lower) is 97. 

We use the concept of NULL to mean Nothing (not Zero - that is a real value). It is usefull to have a special character that isn't a normal symbol, number, or letter.

Notice in the image, that the ASCII value is below each character - space is actually 32.

If we tried use the zero key (value 48) - then this string would confuse the computer: "The answer is 3000". It would think we were done after the "3". We need the \0: "The answer is 3000\0".


<br clear="left">

## International Computers - Unicode vs ASCII
<img align="right" hspace="10" vspace="8" src="images/ascii_slice.svg" alt="A small slice of the ASCII table showing character, decimal, hex and binary: \0 is 0, space is 32, ! is 33, $ is 36, digits 0 1 9 are 48 49 57, @ is 64, A B Z are 65 66 90, and a b z are 97 98 122." width="220">

In america, we have a small alphabet. We started with Ascii Strings (1 Byte per character - at one point it was 7 bits per character, 8 bits is extended ASCII). A byte allows up to 255 different values (0-255). This is plenty for our alphabet and numbers and basic symbols with room left over. This is NOT enough room for all the Chinese symbols which number in the 10s of thousands.

Unicode is what we call it when we start allowing muti-byte characters (e.g. 16 bits per character). A 16 bit value can hold up to 65535 (0-65535) values per character.  It still works the same, just bigger. All modern operating systems (Windows, OSx, Linux, etc...) support unicode and have for decades. We will intentionally use just 8 Bit characters for our demonstration to make it easier.

Cell phone texting uses emojis - The standars committee included emojis as actual font values so that when Android users sent a smiley to an Apple user, the "font" item would render properly. Unicode has lots of fun images/emojis that you can use.

> When computers had 8K of ram, it was important to save space anywhere possible - hence using the smallest unit (byte) that you could to store our text. It wasn't a racist choice, it was a practical choice. Old teleprinters used as little as 5 bits per character for this reason.

<br clear="right">


## Strings in C
<img align="left" hspace="10" vspace="8" src="images/string_name.svg" alt="A 20-byte char array name holding Christopher in bytes 0 to 10, the null terminator \0 in byte 11, and bytes 12 to 19 left unused." width="400">

One of the most common places we end up with buffer overflows is when we create a string. When making a new string (cup for our name), we give it a size - which tells the computer how big the buffer (memory chunk) should be (not how big the actual string is).

A string is any list of characters that isn't used for math (e.g. Name, Zip, Phone Number, Dates, Descriptions.....).  C likes to represent these as a list of characters in memory. We need to grab a chunk of memory and put the characters in.

We also use a NULL (true zero - \0) character which is represented with \0 to end the string. This lets us know how long it really is, not just the chunk of memory reserved for it. We may need to add an extra character to the buffer (e.g. if we want to store 20 characters for the name, we need a buffer of 21 characters to fit the 20 character name AND the NULL at the end).

We often make the chunk of memory a bit bigger since we don't always know what needs to fit in there later. If we make it too big - we waste memory. If we make it too small, we can't fit what we need in it. If we try to make the memory size an exact fit (like Python) we have to constantly find free chunks of memory and release them which causes more copying.

We spend a bit of time trying to figure out a good size (buffer) for our variables (the cup that holds our values).

```c
char *first_name[40];  // This would allow a first name of up to 39 characters (last charcter is the \0 to say we are done)
```

In this scenario - if the users first name is longer, we would need to make a bigger buffer, or truncate the value (cut off the end that is too big). Failing to do either these could have us trying to pour too much milk into too small a cup (again - validation is the important part!).

## The Stack
<img align="right" hspace="10" vspace="8" src="images/stack_frame.svg" alt="Stack frame for combine_names(Grace, Hopper) on x86-64. From high to low address: caller's frame, return address 0x0000555555551189 stored little endian as 89 11 55 55 55 55 00 00, saved rbp, first_name[8] holding Grace\0, last_name[8] holding Hopper\0. The stack grows down; strcpy writes upward, so an overflow runs into saved rbp and the return address." width="720">

The next concept we need to understand is the Stack. When your code jumps to a new function, the system needs to keep track of where things are at so we can jump back later. We also need to keep track of our current work area (often referred to as local variables). Someone came up with the idea of the stack - each function call adds its stuff to the stack, and removes it when it is done.

In memory - it is really just one long line. The addres for Slot 0 would be 0x000000000 on the far left (beginning), and it goes as far as we have memory. If we have 8 billion bytes (8 Gig of ram), the last slot would be 0x1FFFFFFFF. It makes sense to visualize the stack as vertical thing that grows downward. Most programming languages set aside a specific ammount of stack space when the app runs - so if you hear the tearm stack overflow (the site is named after that), that is where you run out of that space. Standard stack size on 64 bit linux is 8 Meg, though this can be tuned if needed (see ulimit command).

Once we realize that we can flow out of our varaible, we start to see that we can overwrite the memory of the variable next to it. We can also write over important values in the stack such as the return address (where we go when we are done with this function).

## Little Endian

It is important to note that bytes can be placed in order in memor. Intel X86 (amd, intel) chips AND ARM chips (mac, android, ios, tablets) generally use little endian layout. This means that you end up writing values backwards. Mostly the compiler and language hide this from you, but when we write bad data on purpose, we will end up swapping the order around for the return address. You can see this in the graphic above. 

CPUs process the smallest byte first when doing math, and early chips read 1 bit at a time and started at the lower end - hence it would read bytes in reverse order. That is still there to preserve compatibility. Again - most language features hide this from you, but when we start monkeying around under the hood, we strat seeing what is actually happening when your code runs.

> **Reference:** Intel, "[The 8008](https://www.intel.com/content/www/us/en/history/virtual-vault/articles/the-8008.html)," *Intel Virtual Vault*: the history of Intel's early 8-bit processor, from which today's x86 chips descend.


