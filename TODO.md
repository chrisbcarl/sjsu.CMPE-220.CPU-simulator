# TODO

## Bugs

## Optional

- `[ ]` Move definitions and implementation to own files?

## Features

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

## Grading Rubrics

### CPU Design

This is a team assignment. Only one submission per team, please!

You will be simulating a CPU of your own design and run programs written both in your own assembly language and in C. Of course C programs you write will need to be translated into the assembly language you have designed.

To show how your CPU functions, you will need to show the contents of a small block of memory (RAM) that contains your instructions and data. As you execute each instruction, you will need to show the contents of this memory block again so we can discern how contents change.

Use very simple programs for this exercise - good examples would be calculating an exponential (82) or a factorial (8!) and such. Use one example to directly implement in your assembly language and one example to write in C and then translate into your assembly language before execution.

Create a diagram of your CPU design (please do not write elaborate prose explaining things - that would fetch you a zero for the assignment!). Create a table showing instruction encoding.

Format printing (memory contents etc) neatly. This must be easily understandable. If I don't understand (without a long prosaic explanation) your work, you will be graded low!

Submission should be in the form of a neatly formatted pdf. A title page should show your team members' names clearly. Pages must be numbered using a ##/## format. Don't forget to caption tables and figures. Annotate diagrams cleanly.

Add a page describing (tersely, in two to three sentences each) each team member's contribution to the project. Team members may be randomly called up to explain how the project works. Questions may cover any part of the code.

All programming must be in C. Create a zip file of your code and submit it. Create a ReadMe file explaining how to compile and run your program and include it in the zip file.

| Criteria                                                                                                                                                                                                                                                                                                                                                 | Ratings                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                       | Pts                                                            |
| -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------------------------------- |
| This criterion is linked to a Learning Outcome It works \_2676 Code submitted in a zip file is easy to compile and run. It clearly shows how memory changed through program execution at every step. Code and example are easy to understand. ReadMe file shows how to compile and run the program. threshold: pts Range [Edit criterion description](#) | 50 to >25.0 pts Excellent It runs smoothly and shows memory content in binary and ASCII. blank 25 to >0.0 pts Average Not great! Code had to be tweaked to get it to running. Instructions to run it were not clear. \_9558 0 to >0 pts Poor/Late It simply didn't run. It was submitted late. Poor work! blank\_2 This area will be used by the assessor to leave comments related to this criterion.                                                                                                                                                        | pts / 50 pts -- [Additional Comments](# "Additional Comments") |
| This criterion is linked to a Learning Outcome Organization & Presentation \_3750 Files, code, comments, documents are neatly formatted, organized and presented. Team member contributions are clearly stated. threshold: pts Range [Edit criterion description](#)                                                                                     | 50 to >25.0 pts Excellent Files, code, comments, documents are neatly formatted, organized and presented. Team member contributions are clearly stated \_3617 25 to >0.0 pts Average File, code and document organization is a bit difficult ot figure out. Team member contributions are vaguely stated (for ex: "organized code," "wrote design,") and not specific \_1061 0 to >0 pts Poor/Late Organization and presentations are poor. Sloppy work. Poor/Late \_4129 This area will be used by the assessor to leave comments related to this criterion. | pts / 50 pts -- [Additional Comments](# "Additional Comments") |
| This criterion is linked to a Learning Outcome Description of criterion threshold: 5 pts Range [Edit criterion description](#) [Delete criterion row](#)                                                                                                                                                                                                 | 5 to >0 pts Full Marks blank 0 to >0 pts No Marks blank\_2 This area will be used by the assessor to leave comments related to this criterion.                                                                                                                                                                                                                                                                                                                                                                                                                | pts / 5 pts -- [Additional Comments](# "Additional Comments")  |

### Program Layout & Execution

This is a team assignment. Only one submission per team, please!

You will create a recursive function (Ex: Fibonacci, factorial, exponential, Tower of Hanoi) in C. Your program must consist of a main function and a call to this recursive function.

You will first show how executable code is loaded into memory. This executable must be in the assembly language you designed - coded in binary, of course! You will show the contents of the four segments of a program layout.

Then, you will show the memory contents (four segments) for each recursive call and at the end of the program. You can leave out the input/output (print) parts when you show memory contents.

DO NOT write long prosaic descriptions of anything. Use diagrams to make things understandable.

Format printing (memory contents etc) neatly. This must be easily understandable. Understandability is the most important aspect of any program.

Submission should be in the form of a neatly formatted pdf. A title page should show your team members' names clearly. Pages must be numbered using a ##/## format. Don't forget to caption tables and figures. Annotate diagrams cleanly.

Add a separate page describing (tersely in two to three sentences each) each team member's contribution to the project. Team members may be randomly selected to explain how all or parts of the code work.

All programming must be in C. Put together all of your code in a zip file and submit it. Include a ReadMe file explaining how to compile and run the program.

| Criteria                                                                                                                                                                                                                                                             | Ratings                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                       | Pts                                                            |
| -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------------------------------- |
| This criterion is linked to a Learning Outcome It works \_2676 Code works as submitted. ReadMe file explains clearly how to compile and run the program. Output is easy to read and understand. threshold: pts Range [Edit criterion description](#)                 | 50 to >25.0 pts Excellent Code runs the very first time it is compiled and executed. Output is easy to read and understand. \_9558 25 to >0.0 pts Average Code needs to be tweaked before it runs. Output not easy to understand. 1795640797973 0 to >0 pts Poor/Late Codes doesn't run. Late submission. Poor work. 1795640832076 This area will be used by the assessor to leave comments related to this criterion.                                                                                                                                        | pts / 50 pts -- [Additional Comments](# "Additional Comments") |
| This criterion is linked to a Learning Outcome Organization & Presentation \_3750 Files, code, comments, documents are neatly formatted, organized and presented. Team member contributions are clearly stated. threshold: pts Range [Edit criterion description](#) | 50 to >25.0 pts Excellent Files, code, comments, documents are neatly formatted, organized and presented. Team member contributions are clearly stated \_1061 25 to >0.0 pts Average File, code and document organization is a bit difficult ot figure out. Team member contributions are vaguely stated (for ex: "organized code," "wrote design,") and not specific \_3617 0 to >0 pts Poor/Late Organization and presentations are poor. Sloppy work. Poor/Late \_4129 This area will be used by the assessor to leave comments related to this criterion. | pts / 50 pts -- [Additional Comments](# "Additional Comments") |
| This criterion is linked to a Learning Outcome Description of criterion threshold: 5 pts Range [Edit criterion description](#) [Delete criterion row](#)                                                                                                             | 5 to >0 pts Full Marks blank 0 to >0 pts No Marks blank\_2 This area will be used by the assessor to leave comments related to this criterion.                                                                                                                                                                                                                                                                                                                                                                                                                | pts / 5 pts -- [Additional Comments](# "Additional Comments")  |
