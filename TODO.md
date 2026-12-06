# TOC

- project overview
- architecture
  - diagram
  - instruction encoding
- setup
- programs
  - simple
  - factorial8
  - recursive
- project
  - authors
  - statement of work, contribution of work
  - existing features
  - missing features

# Bugs

- `[ ]` ISA_TABLE not filled (confirm ALL INSTRUCTIONS IMPLEMENTED after merging everyone)

# Optional

- `[ ]` Move definitions and implementation to own files?

# Features

- `[ ]` call it cpu-sim instead of main
- `[ ]` explicit memory regions dump
- `[ ]` segmented programs
- `[ ]` logic gate-based emulation
- `[ ]` forwarding
- `[ ]` functional units, superscaling
- `[ ]` multi-level caching (RAM)
- `[ ]` virtual memory
- `[ ]` TLB
- `[ ]` C compiler

Contributors

- chrisbcarl, chriscarl-sjsu
- harshakrishna15
- ReverseBack2
- jehuzepeda-silva-rgb
- Bageldorf
- sriharsha8000

```bash
make && ./bin/main -c -b test/simple/simple.bin
```

# CPU Design

This is a team assignment. Only one submission per team, please!

You will be simulating a CPU of your own design and run programs written both in your own assembly language and in C. Of course C programs you write will need to be translated into the assembly language you have designed.

To show how your CPU functions, you will need to show the contents of a small block of memory (RAM) that contains your instructions and data. As you execute each instruction, you will need to show the contents of this memory block again so we can discern how contents change.

Use very simple programs for this exercise - good examples would be calculating an exponential (82) or a factorial (8!) and such. Use one example to directly implement in your assembly language and one example to write in C and then translate into your assembly language before execution.

Create a diagram of your CPU design (please do not write elaborate prose explaining things - that would fetch you a zero for the assignment!). Create a table showing instruction encoding.

Format printing (memory contents etc) neatly. This must be easily understandable. If I don't understand (without a long prosaic explanation) your work, you will be graded low!

Submission should be in the form of a neatly formatted pdf. A title page should show your team members' names clearly. Pages must be numbered using a ##/## format. Don't forget to caption tables and figures. Annotate diagrams cleanly.

Add a page describing (tersely, in two to three sentences each) each team member's contribution to the project. Team members may be randomly called up to explain how the project works. Questions may cover any part of the code.

All programming must be in C. Create a zip file of your code and submit it. Create a ReadMe file explaining how to compile and run your program and include it in the zip file.

# Program Layout & Execution

This is a team assignment. Only one submission per team, please!

You will create a recursive function (Ex: Fibonacci, factorial, exponential, Tower of Hanoi) in C. Your program must consist of a main function and a call to this recursive function.

You will first show how executable code is loaded into memory. This executable must be in the assembly language you designed - coded in binary, of course! You will show the contents of the four segments of a program layout.

Then, you will show the memory contents (four segments) for each recursive call and at the end of the program. You can leave out the input/output (print) parts when you show memory contents.

DO NOT write long prosaic descriptions of anything. Use diagrams to make things understandable.

Format printing (memory contents etc) neatly. This must be easily understandable. Understandability is the most important aspect of any program.

Submission should be in the form of a neatly formatted pdf. A title page should show your team members' names clearly. Pages must be numbered using a ##/## format. Don't forget to caption tables and figures. Annotate diagrams cleanly.

Add a separate page describing (tersely in two to three sentences each) each team member's contribution to the project. Team members may be randomly selected to explain how all or parts of the code work.

All programming must be in C. Put together all of your code in a zip file and submit it. Include a ReadMe file explaining how to compile and run the program.
