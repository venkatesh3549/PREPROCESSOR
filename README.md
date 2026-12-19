# PREPROCESSOR

## Project Description

This project implements a simple C Preprocessor using the C programming language. It processes C source files and generates a preprocessed output file (`.i`).

The program supports comment removal, file inclusion, and macro expansion using modular programming.

## Features

- **Comment Removal:** Removes single-line (`//`) and multi-line (`/* */`) comments.
- **File Inclusion:** Handles header file inclusion using `#include`.
- **Object-like Macros:** Supports macros such as `#define PI 3.14`.
- **Function-like Macros:** Supports macros such as `#define SQUARE(x) ((x) * (x))`.
- **Macro Expansion:** Replaces macro names with their defined values.
- **Modular Programming:** Uses separate C source and header files.
- **Makefile:** Compiles the project easily using the `make` command.

## Project Structure

```text
C-Preprocessor/
│
├── comment_removal.c
├── file_inclusion.c
├── macro_handler.c
├── preprocessor.h
├── inputfile.c
├── Makefile
└── README.md
```

## Requirements

- GCC Compiler
- Linux Operating System
- Make utility

## Compilation

Open the terminal in the project directory and run:

```bash
make
```

This compiles the source files and generates the executable:

```text
mypreprocessor
```

## Execution

Run the program by providing the input C file:

```bash
./mypreprocessor inputfile.c
```

The program generates a preprocessed output file with the `.i` extension.

For example:

```text
inputfile.c → inputfile.i
```

## Example Input

```c
#include <stdio.h>

#define PI 3.14
#define SQUARE(x) ((x) * (x))

// Main function
int main()
{
    float area = PI * SQUARE(5);

    printf("Area = %f\n", area);

    return 0;
}
```

## Example Output

```c
#include <stdio.h>

int main()
{
    float area = 3.14 * ((5) * (5));

    printf("Area = %f\n", area);

    return 0;
}
```

*Note: The exact output formatting may vary.*

## Clean Build Files

To remove object files, the executable, and generated `.i` files, run:

```bash
make clean
```

## Learning Outcomes

- Understanding the working of a C preprocessor.
- Learning file handling in C.
- Understanding string manipulation.
- Implementing macro definitions and expansions.
- Practising modular programming.
- Using Makefiles to compile C projects.

## Limitations

This is an educational implementation of a C preprocessor. It supports the features listed above but does not implement every feature of the standard C preprocessor.

## Author

Developed as a C programming project to understand the basic working of a C preprocessor.

