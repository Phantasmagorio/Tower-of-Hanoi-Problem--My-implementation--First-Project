#define _CRT_SECURE_NO_WARNINGS //MSVC Problem i have to make sure it doesn't happen
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <time.h>
#include <stdint.h>

// Firstly i don't know what the Instructor has for a Compiler, so i'll try to fit them all.
#if defined(_MSC_VER) && !defined(__clang__) //if you might ask why i added !defined(__clang__) when clearly defined(_MSC_VER) is enough, i geuinely don't know but my Code analysis(Clang tidy) freaks out if i don't add it
    #include <intrin.h>
    #define ALIGNAS(x) __declspec(align(x))
    #elif defined(__GNUC__) || defined(__clang__)
    #define ALIGNAS(X) __attribute__((aligned(X)))
#else
    #include <stdalign.h>
    #define ALIGNAS(X) _Alignas(X)
#endif


#define OUTBUF_SIZE (1 * 512 *1024) //1024 = 1KB, this is a 512KB Buffer
static ALIGNAS(64) char outbuf[OUTBUF_SIZE]; //aligning the outbuf with the Operating system so there are no Performance Bottlenecks due to Allignment
static size_t outpos = 0; //this is the final occupid position +1 or you can take it as the first available position in the Output buffer
static bool display_flag; 
static volatile int move = 0;
static volatile bool timeout;
clock_t start, start1;      //i put them here as global variables instead since i need to use them inside the functions.
//Attempt 10

static void out_flush(void){
    fwrite(outbuf, 1, outpos, stdout); //Arg 1: the memory block you want to write from, arg2: how big is that memory unit, Arg 3: how many are there, arg 4: the file to be written
    outpos = 0;
}//Basically the actual Printf is this

//This is the Printf Equivalent, its not Perfect nor General, in fact its extremely Specialised but for this Task its better than Printf
static inline void save_move(uint16_t disk, uint8_t from, uint8_t to){
    if (outpos + 31 >= OUTBUF_SIZE) out_flush();
    
    // find out where p should start pointing
    char *p = outbuf + outpos;
    //write Pure Binary into the Memory buffer
    memcpy(p, "Move disk ", sizeof("Move disk ")-1);  p += sizeof("Move disk ")-1; //make sure the pointer is jumping correctly
    // Verifying for double digits and triple Digits(not that they are needed)
    if (disk >= 100) {
        *p++ = '0' + (disk /100) % 100;
    }
    
    if (disk >= 10) {
        *p++ = '0' + (disk /10) % 10;
    }

    // everytime We write something into this Memory Output Buffer we increment so it doesnt Crash or delete random Words we need
    *p++ = '0' + disk % 10;
    memcpy(p, " from ", sizeof(" from ") -1); p += sizeof(" from ")-1;
    *p++ = (char)('A' + from);
    memcpy(p, " -> ", sizeof(" -> ")-1); p += sizeof(" -> ")-1;
    *p++ = (char)('A' + to);
    *p++ = '\n';
    outpos = (size_t)(p - outbuf);
    // Gotta make sure the position variable knows which position we are in.
    // to Simplify, this is a lesson from ARCHI_1, outbuf < p always in memory, getting the difference yields how many positions they are
    // since this is Char(1 Byte) we dont need to make any extra Conversion
}

static void display_rods(uint8_t n, const uint8_t state[]) {
    if (!display_flag) return;
    if (n >= 25) {
        return;
    }
    //Currently state Goes like this state[Disk] = Peg its on, i need it as State[Peg] = Disk. i need the bottom to be 0
    //Good thing is, this is at each snapshot
    uint8_t peg[3][32];      //3 for how many pegs that are, n for how many rows(disks) there are.
    uint8_t top[3] = {0};   //top of each peg.
    for (int i = (int)n -1; i >= 0; i--)
    {
        uint8_t PTSD = state[i];     //PTSD = Peg This Said Disk is in
        peg[PTSD][top[PTSD]++] = (int)(i+1);
    }
    /*
    Now the Matrix Peg has all disks in all their rows properly where peg[x][0] = Biggest Disk in that x peg, only drawing is left
    */

    //Everything beneath this is dedicated to drawing.

    //First make sure the buffer is enough
    int full_width = 2 *(int)n -1;
    size_t needed = (size_t)(n + 2) * (size_t)(full_width * 3 + 8);     //why + 8?, an engineer's measurement, i threw it in there for safety reasons
    if ((outpos + needed) >= OUTBUF_SIZE) out_flush();

    char *p = outbuf + outpos;
   for (int disk = (int)(n-1); disk >= 0; disk--)
   {
        for (int Peg = 0; Peg < 3; Peg++)
        {
            if (disk < top[Peg])
            {   
                int d = peg[Peg][disk];
                int pad = (int)(n + 1 - d);
                int dw = (2 * d) -1;            //disk width
                memset(p, ' ', pad); p += pad;
                memset(p, '=', dw); p += dw;
                memset(p, ' ', pad); p += pad;
            }else{
                int pad = (int)(n);
                memset(p, ' ', pad); p += pad;
                *p++ = '|';
                memset(p, ' ', pad); p += pad;
            }
            *p++ = ' ';
        }
        *p++ = '\n';
   }    //this draws from left to right, top to bottom.
   
   //Finally unto the floor
   char name[3] = {'A', 'B', 'C'};
   for (int i = 0; i < 3; i++)
   {
    int pad = (int)(n);
    memset(p, '-', pad); p+= pad;
    *p++ = name[i];
    memset(p, '-', pad); p+= pad;
    *p++ = ' ';
   }
   *p++ = '\n';
    
    outpos = (size_t)(p - outbuf);
}


//i didn't want to delete this since i spent so much time on it, so its commented here.
/* static inline void Print_move(uint32_t n, const uint8_t memray[]) {
    if (!memray || n == 0) {
        return;
    }

    // Flush using an estimate before the Buffer gets too big and crashes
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

            uint8_t disk = i + 1;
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
*/
//Attempt 4... Attempt 3 was found dead in a ditch, it didn't work
/* void recursive_hanoi(uint32_t n, uint8_t Source, uint8_t Destination, uint8_t other){
    if (n == 0) {
        return;
    }
    recursive_hanoi(n-1, Source, other, Destination);
    save_move(n, Source, Destination); //replcated Printf with the new Function
    recursive_hanoi(n-1, other, Destination, Source);
    }

*/


//the original is Recursive_hanoi, this was meant to be for the print_Move, but then i realised the display function needed to actually be drawn visually.
void recursive_hanoi_state(uint8_t n, uint_fast8_t Source, uint_fast8_t Destination, uint_fast8_t other, uint8_t memory[], uint16_t total_n){
    if (timeout) {
        return;}
    if (n == 0) return;
    
    //the way this works is its sets the disks apart jumping from Destination to other/Auxiliary, it unwraps them in a way
    recursive_hanoi_state(n-1, Source, other, Destination, memory, total_n);
    if (timeout) return;
    
    save_move(n, Source, Destination); //Printf used to be here
    memory[n-1] = Destination; //this array is responsible for keeping track of all changes during every move
    move++;
    if (display_flag)
    {
        display_rods(total_n, memory);
    }
    
    if ((move & ((1ULL << 14) - 1)) == 0) {
        if (((double)(clock() - start) /(double)CLOCKS_PER_SEC) > 600) timeout = true;
    } //so Performance doesn't get tanked, theres a concept known as CPU Prediction in modern CPUs, they wouldn't actually check this if Statement until Move gets relatively close to 2^14
    //and this is the one that rewraps the disks back to reach the destination.
    recursive_hanoi_state(n-1, other, Destination, Source, memory, total_n);
}



// Calculating this, from example n = 1,2,3 we find that the Minimum number of turns it takes to stack all disks on the target Peg is 2^n - 1.
// We can use this knowledge to build our next Optimised Function in the iterative way
// finally i can use a for-loop now that we have a limit, Good news is, this would genuinely be the fastest Logical Solution, Bad News is....
// ANY other Solution would not work. but im already committed to optimising this.
void iterative_hanoi(uint8_t n, uint_fast8_t Source, uint_fast8_t Destination, uint_fast8_t other){
    uint_fast8_t peg_map[3] = { Source, other, Destination }; //Don't touch this.
    uint8_t pos[64];                            /* the explicit state, on stack, for speed...and memorisation too  */
    for (uint32_t i = 0; i < n; i++) pos[i] = 0;

    uint64_t total = (1ULL << n) - 1; //its either Perfect moves or not now.
    for (uint64_t m = 1; m <= total; m++) {
        if (timeout) break;
        //Okay, so here when i discovered __builtin_ctzll, i also discovered that different compilers don't run the same bitwise operators
        //i tested the code with my Group Members and realised that different Compilers have different specialised Functions that do practically the same role
        //__builtin_ctzll is for GNUC and clang, i found from microsoft MSVC website documentary _BitScanForward64
        #if defined(__GNUC__) || defined(__clang__)
        int disk = __builtin_ctzll(m);
        #elif defined(_MSC_VER)
        unsigned long idx = 0;
        _BitScanForward64(&idx,m);
        int disk = (int)idx;
        #else
        int disk =0; uint64_t temp = m;
        while ((temp & 1ULL) ==0)
        {
            temp = temp >> 1;
            disk++;
        }
        #endif

        int dir  = (((n - 1) - disk) & 1) ? 1 : -1;         /* its direction, dont get scared by & 1, its just an optimised form of % 2 == 1  */
        uint8_t f    = pos[disk];                           // again, don't get Confused guys, what this does is take the disks position(current)
        uint8_t t    = (f + dir + 3) % 3;                   //using Direction and the current place of the disk it makes a target variable, i wanted to make a T array as [2, 1, 0, 1 , 2] for performance but this is much simplier and its been 4 days working on this algorithm
        save_move(disk + 1, peg_map[f], peg_map[t]);
        pos[disk] = t;  //updates the new disk's position
        move++;
        if ((move & ((1ULL << 14) - 1)) == 0) {
        if (((double)(clock() - start1) /(double)CLOCKS_PER_SEC) > 600) timeout = true;
    }

        if (display_flag) {
            display_rods(n, pos);
        }

        //dir = Direction, f = From/Source, t = Target/Destination
    };

}
// this toke me 18 hours to make, its simple once i explain it.
/* to Understand this, you have to understand what the math is
the most optimised Moveset is always O(1), this simply means that unlike the recursive algorithm of Recursive_hanoi
which makes jumps like A -> B then B -> C due to its recursive Nature, this just makes the jump A -> C, this is what the (dir) variable handles
(f) handles the Current Position, keep in mind, i went with a Relative Approach from the POV of the Source disk to the destination
and t handles finding where the disk jumped to. */
/*
its also helpful to understand that they have parity
disks that are even always move Opposite to disks that are odd
*/






 //attempt 2, okay, Attempt 1 went horribly...

int main(int argc, char* argv[]){
    clock_t end, end1;
    double time_spent, time_spent2;
    display_flag = false;
    uint8_t n;
    char reply;

        for (int i = 1; i < argc; i++) {
            if (strcmp(argv[i],  "--display") == 0) {
                display_flag = true;
            }
        }



    //first failsafe
    do {
        int test;
        printf("Give the Value of Disks N (1 - 63): ");
        
        // Failsafe for Characters
        if (scanf("%d", &test) != 1) {
            printf("Invalid Input.\n");
            test = -1;
        }
        
        //Clearing the stdin buffer
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF); //this will continue to get chars until it reaches the end of the terminal, which is both EOF and \n

        // Failsafe number Domain [it must be between 1-63]
        if (test < 1 || test > 63) {
            printf("%d Disks is not a realistic number for the Tower of Hanoi Problem.\n", test); //in fact anything above 30-40 disks is unrealistic for the tower of Hanoi problem.
            printf("Do you want to try again? (Y/n): ");
            
            scanf(" %c", &reply); // Leading space skips any leftover whitespace
            while ((ch = getchar()) != '\n' && ch != EOF); // Clear it again

            if (reply == 'N' || reply == 'n') {
                return 1;
            }
        } else {
            n = (uint8_t)test;
            break;
        }
    } while (true);
    //with this im guaranteed to get a Value between 1-63

        //apparently its a MSCV Compiler thing, you can't make VLAs in MSCV C
    #if defined(_MSC_VER)
        uint8_t state[64] = {0};
    #else
        uint8_t state[n];
    #endif

    //Everything below this is self explanatory now ------------------

    start = clock();
        for (size_t i = 0; i < n; i++) state[i] = 0;
        recursive_hanoi_state(n,0,2,1,state, n);
        out_flush();
    end = clock();
    if (timeout) {
        puts("Process Terminated");
    }

    time_spent = (double)(end - start) /CLOCKS_PER_SEC;

    move =0; timeout = false;
    start1 = clock();
        iterative_hanoi(n, 0, 2, 1);
        out_flush();
        if (timeout)
        {
            printf("Process [Iterative Hanoi] took too long, Terminated\n");
        }
        
    end1 = clock();
    time_spent2 = (double)(end1 - start1)/ CLOCKS_PER_SEC;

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
