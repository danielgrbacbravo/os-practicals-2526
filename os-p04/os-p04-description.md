# Operating Systems -- Practical IV

## Memory Management: Page Replacement

**University of Groningen (2025--2026)**

*Source: Practical description provided by the course materials.*

## Introduction

Modern operating systems use **virtual memory** to give each process the
illusion of a large, contiguous address space.

Physical RAM is divided into fixed-size **page frames**, and the pages
of a process are loaded into these frames on demand.

When the CPU requests a page that is not currently in any frame, a
**page fault** occurs. The OS must then find a free frame or **evict an
existing page** to make room for the requested one.

The algorithm that decides which page to evict is called a **page
replacement algorithm**.

A good algorithm minimizes the total number of **page faults**.

In this practical you will implement the **FIFO (First-In, First-Out)**
page replacement algorithm:

> Evict the page that has been in memory the longest.

You will also investigate **Belady's anomaly**, a counter‑intuitive
phenomenon where increasing the number of page frames can increase the
number of page faults under FIFO.

Exercises **2** and **3** are programming exercises written in C.

Compile using:

``` bash
gcc -Wall -Wextra -o prog prog.c
```

Programs read input from **stdin** and errors should go to **stderr**.

------------------------------------------------------------------------

# Reference: Page Replacement Algorithms

## 1. Page Faults

A **page fault** occurs when a process references a page not currently
loaded in any physical frame.

The operating system must:

1.  Find a free frame or choose a victim page.
2.  Load the requested page into the frame.
3.  Update the page table and resume execution.

The **number of page faults** is a key metric for evaluating page
replacement algorithms because each fault may require a costly disk
access.

------------------------------------------------------------------------

## 2. FIFO Page Replacement

The **FIFO algorithm** replaces the page that was loaded into memory
**first** (the oldest page).

It can be implemented with a **circular buffer (ring buffer)** of size
`F` where:

-   `F` = number of frames
-   `next` = index of the next frame to replace

### Algorithm

1.  For each page request check whether the page is already loaded
    (**hit**).
2.  If not (**fault**):
    -   Place the new page in `frames[next]`
    -   Advance pointer:

``` c
next = (next + 1) % F;
```

-   Increment the page fault counter

### Example

Frames = 3\
Reference string:

    1 2 3 4 1 2

Result:

    Page 1: FAULT 1
    Page 2: FAULT 1, 2
    Page 3: FAULT 1, 2, 3
    Page 4: FAULT 4, 2, 3 (replaced page 1)
    Page 1: FAULT 4, 1, 3 (replaced page 2)
    Page 2: FAULT 4, 1, 2 (replaced page 3)

Total page faults:

    6

When frames are not yet full, pages are simply placed in the **first
available empty slot**.

------------------------------------------------------------------------

## 3. Belady's Anomaly

For most page replacement algorithms:

> More frames → fewer page faults

However **FIFO does not always satisfy this property**.

**Belady's anomaly** occurs when increasing the number of frames
**increases the number of page faults**.

Classic example reference string:

    1 2 3 4 1 2 5 1 2 3 4 5

Results:

  Frames   Page Faults
  -------- -------------
  3        9
  4        10

Increasing frames **caused more faults**, which is Belady's anomaly.

------------------------------------------------------------------------

# Exercises

------------------------------------------------------------------------

# Exercise 1 --- FIFO on Paper

Solve this during the lab and show your work.

### 1. Trace FIFO with 3 frames

Reference string:

    4 7 6 1 7 6 1 2 7 2

Tasks:

-   Draw the FIFO replacement table
-   Show contents of all **3 frames**
-   Mark **HIT** or **FAULT**
-   Indicate which page was evicted

Question:

    How many page faults occurred?

------------------------------------------------------------------------

### 2. Trace FIFO with 4 frames

Use the **same reference string**:

    4 7 6 1 7 6 1 2 7 2

Repeat the FIFO trace with **4 frames**.

Question:

    Are there fewer, equal, or more faults compared to 3 frames?

------------------------------------------------------------------------

# Exercise 2 --- FIFO Page Replacement

Create the file:

``` c
fifo_replace.c
```

The program simulates FIFO page replacement with configurable frame
count.

------------------------------------------------------------------------

## Input Format

    Line 1: F  (number of page frames)
    Line 2: N  (number of page requests)
    Line 3: N space-separated integers (reference string)

Example:

    3
    6
    1 2 3 1 2 3

------------------------------------------------------------------------

## Output Format

1.  Print:

```{=html}
<!-- -->
```
    === FIFO PAGE REPLACEMENT ===

2.  Print number of frames:

```{=html}
<!-- -->
```
    Frames: F

3.  For each page request print:

```{=html}
<!-- -->
```
    Page X: FAULT f0, f1, ...

or

    Page X: HIT f0, f1, ...

Only show **currently loaded pages**.

4.  Print total faults:

```{=html}
<!-- -->
```
    Total page faults: Y

------------------------------------------------------------------------

## Example Output

    === FIFO PAGE REPLACEMENT ===
    Frames: 3
    Page 1: FAULT 1
    Page 2: FAULT 1, 2
    Page 3: FAULT 1, 2, 3
    Page 1: HIT 1, 2, 3
    Page 2: HIT 1, 2, 3
    Page 3: HIT 1, 2, 3
    Total page faults: 3

------------------------------------------------------------------------

Second example:

    Input

    4
    12
    1 2 3 4 1 2 5 1 2 3 4 5

Output:

    === FIFO PAGE REPLACEMENT ===
    Frames: 4
    Page 1: FAULT 1
    Page 2: FAULT 1, 2
    Page 3: FAULT 1, 2, 3
    Page 4: FAULT 1, 2, 3, 4
    Page 1: HIT 1, 2, 3, 4
    Page 2: HIT 1, 2, 3, 4
    Page 5: FAULT 5, 2, 3, 4
    Page 1: FAULT 5, 1, 3, 4
    Page 2: FAULT 5, 1, 2, 4
    Page 3: FAULT 5, 1, 2, 3
    Page 4: FAULT 4, 1, 2, 3
    Page 5: FAULT 4, 5, 2, 3
    Total page faults: 10

------------------------------------------------------------------------

# Exercise 3 --- Belady's Anomaly Detector

Create:

``` c
belady_detector.c
```

The program runs FIFO for frame counts **1 → max_frames** and detects
whether Belady's anomaly occurs.

------------------------------------------------------------------------

## Input Format

    Line 1: max_frames
    Line 2: N
    Line 3: N space-separated page requests

Example:

    5
    12
    1 2 3 4 1 2 5 1 2 3 4 5

------------------------------------------------------------------------

## Output Format

1.  Print:

```{=html}
<!-- -->
```
    === BELADY’S ANOMALY DETECTOR ===

2.  For each frame count:

```{=html}
<!-- -->
```
    Frames f: X fault(s)

3.  If anomaly occurs:

```{=html}
<!-- -->
```
    Belady’s anomaly DETECTED (frames A -> B: faults X -> Y)

4.  Otherwise:

```{=html}
<!-- -->
```
    No Belady’s anomaly detected.

------------------------------------------------------------------------

## Example Output
```
    === BELADY’S ANOMALY DETECTOR ===
    Frames 1: 12 fault(s)
    Frames 2: 12 fault(s)
    Frames 3: 9 fault(s)
    Frames 4: 10 fault(s)
    Frames 5: 5 fault(s)
    Belady’s anomaly DETECTED (frames 3 -> 4: faults 9 -> 10)
```
------------------------------------------------------------------------
