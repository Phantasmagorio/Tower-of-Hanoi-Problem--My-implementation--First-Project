#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdint.h>
/*Project 1 for TP Algo
the Students here are:
*/
//Attempt Number 1...

//Attempt Number 7...
//I realised that Printf is Slowing everything down, so i need to optimise it

#define OUTBUF_SIZE (8 * 1024 *1024)
static alignas(64) char outbuf[OUTBUF_SIZE];
static size_t outpos = 0;
static bool display_flag;
//What i wrote here is basically Free Optimisation Time, as long i manage to use these properly, the CPU would have a good time

//This is the Printf Equivalent, its not Perfect nor General, in fact its extremely Specialised but for this Task its several Times faster than Printf
static inline void save_move(uint16_t disk, uint16_t from, uint16_t to){
    // find out where p should start pointing
    char *p = outbuf + outpos;
    char *text = "Move disk ";
    size_t txlen = strlen(text);
    //write Pure Binary into the Memory buffer
    memcpy(p, text, txlen);  p += txlen; //make sure the pointer is jumping correctly
    // Verifying for double digits
    if (disk >= 10)
    {
        
        *p++ = '0' + disk /10;
    }
    // everytime We write something into this Memory Output Buffer we increment so it doesnt Crash or delete random Words we need
    *p++ = '0' + disk % 10;
    text = " from ";
    txlen = strlen(text);
    memcpy(p, text, txlen ); p += txlen;
    *p++ = (char)('A' + from);
    text = " -> ";
    txlen = strlen(text);
    memcpy(p, text, txlen); p += txlen;
    *p++ = (char)('A' + to);
    *p++ = '\n';
    outpos = (size_t)(p - outbuf);
    // Gotta make sure the position variable knows which position we are in.
    // to Simplify, this is a lesson from ARCHI_1, outbuf < p always in memory, getting the difference yields how many positions they are
    // since this is Char(1 Byte) we dont need to make any extra Conversion
}
//Attempt 10

static void out_reset(void){outpos = 0;}
static void out_flush(void){
    fwrite(outbuf, 1, outpos, stdout);
    outpos = 0;
}//Basically the actual Printf is this

static inline void Print_move(uint32_t n, const uint8_t memray[]) {
    if (!memray || n == 0) {
        return;
    }

    // Flush before the Buffer gets too big and crashes
    size_t est = (size_t)n * 8 + 128;
    if (est >= OUTBUF_SIZE || outpos + est >= OUTBUF_SIZE) {
        out_flush();
    }

    char *p = outbuf + outpos;
    static const char *const headers[3] = {
        "Rod[A]: ",
        "Rod[B]: ",
        "Rod[C]: "
    };

    for (uint8_t rod = 0; rod < 3; rod++) {
        memcpy(p, headers[rod], 8);
        p += 8;

        bool first = true;
        for (uint32_t i = 0; i < n; i++) {
            if (memray[i] != rod) {
                continue;
            }
            if (!first) {
                *p++ = ',';
                *p++ = ' ';
            }
            first = false;

            uint32_t disk = i + 1;
            *p++ = 'D';
            if (disk >= 100) {
                *p++ = (char)('0' + (disk / 100) % 10);
            }
            if (disk >= 10) {
                *p++ = (char)('0' + (disk / 10) % 10);
            }
            *p++ = (char)('0' + (disk % 10));
        }

        *p++ = '\n';
    }

    outpos = (size_t)(p - outbuf);
}

//Attempt 4... Attempt 3 was found dead in a ditch, it didn't work
void recursive_hanoi(uint32_t n, uint8_t Source, uint8_t Destination, uint8_t other){
    if (n == 0){
        return;
    }
    recursive_hanoi(n-1, Source, other, Destination);
    save_move(n, Source, Destination); //replcated Printf with the new Function
    recursive_hanoi(n-1, other, Destination, Source);
    }

void recursive_hanoi_state(uint32_t n, uint8_t Source, uint8_t Destination, uint8_t other, uint8_t memory[], uint32_t total_n){
    if (n == 0)
    {
        return;
    }
    recursive_hanoi_state(n-1, Source, other, Destination, memory, total_n);
    save_move(n, Source, Destination);
    memory[n-1] = Destination;
    Print_move(total_n, memory);
    recursive_hanoi_state(n-1, other, Destination, Source, memory, total_n);
}

// Calculating this, from example n = 1,2,3 we find that the Minimum number of turns it takes to stack all disks on the target Peg is 2^n -1.
// We can use this knowledge to build our next Optimised Function in the iterative way
// finally i can use a for-loop now that we have a limit, Good news is, this would genuinely be the fastest Logical Solution, Bad News is....
//ANY other Solution would not work. but im already committed to optimising this.
void iterative_hanoi(uint32_t n, uint16_t Source, uint16_t Destination, uint16_t other){
    uint8_t peg_map[3] = { Source, other, Destination }; //Don't touch this.
    uint8_t pos[64];                            /* the explicit state, on stack   */
    for (int i = 0; i < n; i++) pos[i] = 0;

    uint64_t total = (1ULL << n) - 1; //its either Perfect or not now.
    for (uint64_t m = 1; m <= total; m++) {
        unsigned long long disk = __builtin_ctzll(m);
        //__builtin_ctzll is a dedicated optimised function to find how many zeroes comes before the last one.
        //with this, we find exactly which disk is meant to move next.
        // it gives me the 2^n Position to know which disk to move next.
        /*the Previous Implementation of int disk was disk = DiskIdentifier(m);
        where DiskIdentifier(now deleted) was a function that for example does this
        the smallest disk, moves every 2 moves, returns disk 0, 
        second smallest disk, moves every 4 moves, returns disk 1
        third smallest disk, moves every 8 moves, returns disk 2.
        and So on, __builtin_ctzll() gives me the same value but in a much more optimised manner
        */

        int dir  = (((n - 1) - disk) & 1) ? 1 : -1;       /* its direction, dont get scared by & 1, its just an optimised form of % 2 == 1  */
        uint8_t f    = pos[disk];                           // again, don't get Confused guys, what this does is save where each Disk is
        uint8_t t    = (f + dir + 3) % 3;
        save_move(disk + 1, peg_map[f], peg_map[t]);
        pos[disk] = t;
        if (display_flag)
        {
            Print_move(n, pos);
        }

        //dir = Direction, f = From/Source, t = Target/Destination
    }

}
// this toke me 12 hours to make, its simple once i explain it.
/* to Understand this, you have to understand what the math is
the most optimised Moveset is always O(1), this simply means that unlike the recursive algorithm of Recursive_hanoi
which makes jumps like A -> B then B -> C due to its recursive Nature, this just makes the jump A -> C, this is what the (dir) variable handles
(f) handles the Current Position, keep in mind, i went with a Relative Approach from the POV of the Source disk to the destination
and t handles finding where the disk jumped to. */







 //attempt 2, okay, Attempt 1 went horribly...

int main(int args, char* argv[]){
    //at first i was getting results with time 0.00000 seconds, so i went to see why, apparently the previous Clock method isn't very reliable at handling Nanosecond
    //levels of time, so i searched the C libraries for anything more reliable, and i found clock_gettime(CLOCK_MONOTONIC, &x).
   struct timespec beg, end, beg2, end2;
   double time_spent, time_spent2;
   display_flag = false;
   uint32_t n = 11;
    
   if (n != 0)
   {
        for (size_t i = 0; i < args; i++)
   {
    if (strcmp(argv[i],  "--display") == 0)
    {
        display_flag = true;
    }
    }
   }
   
   
   
clock_gettime(CLOCK_MONOTONIC, &beg);

if (display_flag)
{
    uint8_t state[n];
    for (size_t i = 0; i < n; i++)
    {
        state[i] = 0;
    }

    recursive_hanoi_state(n,0,2,1,state, n);

}else{
    recursive_hanoi(n,0,2,1);
}
out_flush();

clock_gettime(CLOCK_MONOTONIC, &end);

time_spent = (end.tv_sec - beg.tv_sec) + (end.tv_nsec - beg.tv_nsec) / 1e9;



clock_gettime(CLOCK_MONOTONIC, &beg2);

iterative_hanoi(11, 0, 2, 1);
out_flush();

clock_gettime(CLOCK_MONOTONIC, &end2);



time_spent2 = (end2.tv_sec - beg2.tv_sec) + (end2.tv_nsec - beg2.tv_nsec) / 1e9;
printf("Time spent on the Recursive Hanoi: %.12f seconds\n", time_spent);
printf("Time spent on the Iterative Hanoi: %.12f seconds\n", time_spent2);
    
    return 0;
}



//Note to self, remember to document your failures...

/*
 TLDR of My attempts History, trust me it will help

Attempt 1 (Deleted): Recursion, didn't work, it keeps looping randomly, Ifs dont work

Attempt 2 (Deleted): Nevermind, writing the code in main is not a good idea, everything is scuffed

Attempt 3 (Deleted): i tried to be "special" and write in header Files, its cleaner, but now im confused, i don't even have a working code yet

Attempt 4 (Deleted): i genuinely don't understand the task, every code i wrote so far has been looping around, but i understand the problem im making. but i don't know how to fix it
the Problem i am Making: Treating every single valid jump as the only Jump
Example: at the finish line, you make the jump to where all the disks are stacked at the destination, you don't jump to the other One

Attempt 5 (Deleted): the Tower of Hanoi Problem has only 3 pegs, i only need one jump to jump from either the other one, or the destination one aside from the source
the Relative Direction idea was Born, find a Mathematical way to make it so that the variable that comes out of this equation is the most optimised jump possible at O(1)
something that links Source, and Disk and Destination.

Attempt 6: Recusion Function Completed, Keep in mind theres a Mathematical Way to solve this, thats the key to the most optimised Logical Solution.
Important Thing to remember:
the last disk must always be placed on the destination, then the next disk would come at Auxiliary, then 2n would come on destination again....
there is a pattern among us

Attempt 7 (Deleted): Iterative Hanoi is several Times difficult, unlike Recursive, it can't remember, so you have to MAKE IT REMEMBER.
-Array, Source, Other, Destination, thats direction +1, Source, Destination, Other, thats -1.
-Printf is extremely Slow, make your own bootleg optimised Solution, everytime we run the script the output buffer gets angrier at you
-Relativity is the only way, also 2^n is the Time Complexity of this, you can't make it any more optimised than that, you are not John C, just stop.
Attempt 8: apparently __builtin__ctzll no-diffed my entire Function in performance by just existing, remember to implement it when you are done
-every Disk moves at an interval, Disk 1 every other Move(2^1), Disk 2 every other other Move (2^2), Disk 3 every 3x *other Move (2^3), theres math behind this
-Every Disk follows a Recursive Pattern regardless
-BREAKTHROUGH: find the partity, link it with the pattern of Cycles, and depending on that pattern go either left or Right, Finally we GOT IT.
Attempt 9: im just about done, i need to find a way to optimise this now.
-PERFORMANCE BREAKTHROUGH: the Tower of Hanoi problem is actually really simple, its a pure piece from mathematics, its like a (-1)^n series
the smallest Disk always goes to the left on its turn ALWAYS
the second smallest goes to the right on its turn  ALWAYS
the third smallest Disk goes ALWAYS to the Left ALWAYS and so on...

Attempt 10 - THE END: the Optional Visuel Module Left.

i found the most optimised Logical Solution + backed it up with an Optimised Hardware Solution, the Tower of Hanoi is Finally Completed...
-the Recursive Function is now in its most Optimised Form, so is the iterative Function.
-Duration: 3 days and 2 Nights
-Learned a lot about more about C from this exercise, i got to test some theories i had in ARCHI_1 and they worked, many failed.

*/
