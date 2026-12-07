#!/bin/bash

# -m32 - Compile for 32 bit
# Turn off things that help us be secure
# -no-pie -fno-stack-protector -z execstack

# -o Output the app with this name

# Other possible flags -fno-pie -fno-omit-frame-pointer

# Compile code - convert C to binary linux app
gcc -m32 -g -O0  -no-pie  -fno-stack-protector -z execstack -o myapp myapp.c
