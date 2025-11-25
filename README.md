# System Programming Lab 11 Multiprocessing

## Implementation
The mandel.c file was changed so as to make 50 images instead of only one with the option to split the workload into numerous child processes and/or multiple threads. When implementing multiple processes, the program will fork a number of times equal to the number inputted as an argument so long as it does not exceed 50 with one process being the default. Multithreading was implemented by setting up a function that will spawn a number of threads equal to the number imputted as an argument so long as it does not exceed 20 with one thread being the default.

## Table and Interpretation
|   # of Threads |   # of Child Processes |   Time in Seconds |
|---------------:|-----------------------:|------------------:|
|             20 |                     50 |             5.8   |
|             20 |                     20 |             7.306 |
|             10 |                     50 |             7.442 |
|             20 |                     10 |             7.786 |
|             20 |                      0 |             8.868 |
|             10 |                     20 |            10.097 |
|             10 |                     10 |            11.01  |
|             10 |                      0 |            12.609 |
|              5 |                     50 |            13.028 |
|              0 |                     50 |            15.639 |
|              5 |                     20 |            18.126 |
|              5 |                     10 |            18.519 |
|              5 |                      0 |            21.609 |
|              0 |                     20 |            21.995 |
|              0 |                     10 |            24.511 |

The table shows that using the maximum number of threads and child processes will lead to the fastest time.
The table also showsthat multithreading will impact the time taken more than multiprocessing because multithreading is less resource intensive and allows for better data sharing.