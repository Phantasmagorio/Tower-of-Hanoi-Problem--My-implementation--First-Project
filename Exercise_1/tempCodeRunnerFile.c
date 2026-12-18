    clock_t beg, end;
    double  time_spent;
    beg = clock();

    recursive_hanoi(10, 0, 2, 1);
    out_flush();

    end = clock();

    time_spent = (double)(end - beg) / CLOCKS_PER_SEC;

    printf("Clock ticks: %ld\n", (long)(end - beg));
    printf("Time spent: %.12f Seconds\n", time_spent);
    