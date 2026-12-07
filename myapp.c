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

// All C/C++ apps start in the main function (or winmain in windows gui apps)
int main(int argc, char **argv) {
    if (argc > 1) {
        // If the user passed in a parameter (e.b. myapp param1) then call the function and copy it into the first name
        vulnerable_function(argv[1]);
    }
    // App is finished, return 0 to show we finished without error (that we know of).
    printf("Done!\n\n");
    return 0;
}
